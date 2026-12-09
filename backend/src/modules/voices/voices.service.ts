import { createHash, randomUUID } from "node:crypto";

import { BadRequestException, ConflictException, Injectable, Logger, NotFoundException } from "@nestjs/common";
import { Prisma } from "@prisma/client";

import { PrismaService } from "../../database/prisma.service.js";
import { CommandsService } from "../devices/commands.service.js";
import { playableClip } from "./wav.js";

// A claim this old is taken to be a worker that died with it (KEHOACH 7.8).
const VOICE_CLAIM_LEASE_MS = 10 * 60 * 1000;
// Failures one name may take; past them it waits for the name to change.
const VOICE_ATTEMPTS = 3;
// First key of pg_advisory_xact_lock, so two claims never hand out one person.
const VOICE_LOCK = 78;
const ISSUER = "voices";

export interface VoiceJob {
  employeeId: number;
  text: string;
  claimId: string;
}

export interface VoiceEntry {
  employeeId: number;
  sha256: string;
  bytes: number;
}

// A person counts while one approved kiosk holds or awaits them (KEHOACH 7.8).
const ON_A_KIOSK = Prisma.sql`EXISTS (
  SELECT 1 FROM "DeviceEnrollment" d JOIN "Device" k ON k."id" = d."deviceId"
  WHERE d."employeeId" = e."id" AND d."state" <> 'REVOKED' AND k."status" = 'APPROVED')`;

/** The spoken names of KEHOACH 7.8: the work list read off the data, clips in, clips out to kiosks. */
@Injectable()
export class VoicesService {
  private readonly log = new Logger(VoicesService.name);

  constructor(
    private readonly db: PrismaService,
    private readonly commands: CommandsService,
  ) {}

  /** The next person on a kiosk with no clip of their current name, or null when there is none. */
  async claim(): Promise<VoiceJob | null> {
    const lease = new Date(Date.now() - VOICE_CLAIM_LEASE_MS);
    return this.db.$transaction(async (tx) => {
      await tx.$executeRaw`SELECT pg_advisory_xact_lock(${VOICE_LOCK}::int, 0)`;
      const [next] = await tx.$queryRaw<{ id: number; name: string; same: boolean }[]>`
        SELECT e."id", normalize(e."fullName", NFC) AS "name", v."text" = normalize(e."fullName", NFC) AS "same"
        FROM "Employee" e LEFT JOIN "EmployeeVoice" v ON v."employeeId" = e."id"
        WHERE ${ON_A_KIOSK}
          AND (v."employeeId" IS NULL
            OR v."text" <> normalize(e."fullName", NFC)
            OR (v."state" = 'PENDING' AND (v."claimedAt" IS NULL OR v."claimedAt" < ${lease})))
        ORDER BY e."id"
        LIMIT 1`;
      if (!next) {
        return null;
      }
      const claimId = randomUUID();
      // A new name starts over: its clip, its failures and its count belong to the old one.
      const fresh = next.same !== true;
      await tx.employeeVoice.upsert({
        where: { employeeId: next.id },
        create: { employeeId: next.id, text: next.name, claimId, claimedAt: new Date() },
        update: {
          text: next.name,
          state: "PENDING",
          claimId,
          claimedAt: new Date(),
          ...(fresh ? { clip: null, sha256: null, bytes: null, attempts: 0, error: null } : {}),
        },
      });
      return { employeeId: next.id, text: next.name, claimId };
    });
  }

  /** Keep the clip a claim answers while the name is still the person's own, then ask their kiosks to fetch it. */
  async deliver(employeeId: number, claimId: string, file: Buffer): Promise<void> {
    if (!playableClip(file)) {
      throw new BadRequestException("VOICE_CLIP_INVALID");
    }
    const sha256 = createHash("sha256").update(file).digest("hex");
    const kept = await this.db.$executeRaw`
      UPDATE "EmployeeVoice" v SET "state" = 'READY', "clip" = ${file}, "sha256" = ${sha256}, "bytes" = ${file.length},
        "claimId" = NULL, "error" = NULL, "updatedAt" = now()
      FROM "Employee" e
      WHERE v."employeeId" = ${employeeId} AND e."id" = v."employeeId" AND v."claimId" = ${claimId}::uuid
        AND v."state" = 'PENDING' AND v."text" = normalize(e."fullName", NFC)`;
    if (kept === 0) {
      throw new ConflictException("VOICE_CLAIM_STALE");
    }
    this.log.log(`voice of employee ${employeeId} kept, ${file.length} bytes`);
    await this.nudge(employeeId);
  }

  /** Count a failed claim; the name waits for a change once it has failed VOICE_ATTEMPTS times. */
  async fail(employeeId: number, claimId: string, reason: string): Promise<void> {
    const counted = await this.db.$executeRaw`
      UPDATE "EmployeeVoice" SET "attempts" = "attempts" + 1,
        "state" = CASE WHEN "attempts" + 1 >= ${VOICE_ATTEMPTS} THEN 'FAILED'::"VoiceState" ELSE 'PENDING'::"VoiceState" END,
        "claimId" = NULL, "claimedAt" = NULL, "error" = ${reason}, "updatedAt" = now()
      WHERE "employeeId" = ${employeeId} AND "claimId" = ${claimId}::uuid AND "state" = 'PENDING'`;
    if (counted === 0) {
      throw new ConflictException("VOICE_CLAIM_STALE");
    }
    this.log.warn(`voice of employee ${employeeId} failed: ${reason}`);
  }

  /** Every clip a kiosk should hold: the people it holds or awaits whose current name has one. */
  manifest(deviceId: string): Promise<VoiceEntry[]> {
    return this.db.$queryRaw<VoiceEntry[]>`
      SELECT v."employeeId", v."sha256", v."bytes"
      FROM "EmployeeVoice" v JOIN "Employee" e ON e."id" = v."employeeId"
      JOIN "DeviceEnrollment" d ON d."employeeId" = v."employeeId" AND d."deviceId" = ${deviceId} AND d."state" <> 'REVOKED'
      WHERE v."state" = 'READY' AND v."text" = normalize(e."fullName", NFC)
      ORDER BY v."employeeId"`;
  }

  /** One clip of the manifest; any other person is out of the kiosk's reach (KEHOACH 9.4). */
  async clip(deviceId: string, employeeId: number): Promise<Buffer> {
    const [row] = await this.db.$queryRaw<{ clip: Buffer }[]>`
      SELECT v."clip" FROM "EmployeeVoice" v JOIN "Employee" e ON e."id" = v."employeeId"
      JOIN "DeviceEnrollment" d ON d."employeeId" = v."employeeId" AND d."deviceId" = ${deviceId} AND d."state" <> 'REVOKED'
      WHERE v."employeeId" = ${employeeId} AND v."state" = 'READY' AND v."text" = normalize(e."fullName", NFC)`;
    if (!row) {
      throw new NotFoundException("VOICE_NOT_FOUND");
    }
    return Buffer.from(row.clip);
  }

  // A kiosk that misses this still converges on its next pass (KEHOACH 7.8), so a failure only logs.
  private async nudge(employeeId: number): Promise<void> {
    const doors = await this.db.deviceEnrollment.findMany({
      where: { employeeId, state: { not: "REVOKED" }, device: { status: "APPROVED", online: true } },
      select: { deviceId: true },
    });
    for (const { deviceId } of doors) {
      await this.commands
        .issue(deviceId, { action: "SYNC_VOICES" }, ISSUER)
        .catch((error: Error) => this.log.warn(`${deviceId} not asked to sync voices: ${error.message}`));
    }
  }
}
