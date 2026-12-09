import { createHash, randomUUID } from "node:crypto";
import type { Readable } from "node:stream";

import { BadRequestException, ConflictException, Injectable, Logger, NotFoundException } from "@nestjs/common";
import { Prisma } from "@prisma/client";

import { ScopeService } from "../../common/scope/scope.service.js";
import type { Viewer } from "../../common/scope/viewer.js";
import { BUCKET, ObjectStore } from "../../common/storage/object-store.js";
import { PrismaService } from "../../database/prisma.service.js";
import { AUDIT_ACTIONS, AUDIT_SUBJECTS } from "../audit/audit-actions.js";
import { AuditService } from "../audit/audit.service.js";
import { CommandsService } from "../devices/commands.service.js";
import { playableClip, WAV } from "./wav.js";

// A claim this old is taken to be a worker that died with it (KEHOACH 7.8).
const VOICE_CLAIM_LEASE_MS = 10 * 60 * 1000;
// Failures one name may take; past them it waits for the name to change.
const VOICE_ATTEMPTS = 3;
// First key of pg_advisory_xact_lock, so two claims never hand out one person.
const VOICE_LOCK = 78;
const ISSUER = "voices";
// The worker asks every 10 s; three missed asks and the desk is told it is off.
const WORKER_SEEN_MS = 30 * 1000;
const CLIP_BYTES_PER_S = 32000;
const WAV_HEADER_BYTES = 44;

export interface VoiceJob {
  employeeId: number;
  text: string;
  claimId: string;
}

export type VoiceStanding = {
  state: "NONE" | "QUEUED" | "MAKING" | "READY" | "FAILED";
  seconds: number | null;
  workerOn: boolean;
};

export interface VoiceEntry {
  employeeId: number;
  sha256: string;
  bytes: number;
}

// A person counts while one approved kiosk holds or awaits them (KEHOACH 7.8).
function onAKiosk(employeeId: Prisma.Sql): Prisma.Sql {
  return Prisma.sql`EXISTS (
    SELECT 1 FROM "DeviceEnrollment" d JOIN "Device" k ON k."id" = d."deviceId"
    WHERE d."employeeId" = ${employeeId} AND d."state" <> 'REVOKED' AND k."status" = 'APPROVED')`;
}

function keyOf(employeeId: number, sha256: string): string {
  return `${employeeId}/${sha256}.wav`;
}

/** The spoken names of KEHOACH 7.8: the work list read off the data, clips in MinIO, out to kiosks. */
@Injectable()
export class VoicesService {
  private readonly log = new Logger(VoicesService.name);
  // One api process holds this; a restart only shows the worker off until its next ask.
  private workerSeenAt = 0;

  constructor(
    private readonly db: PrismaService,
    private readonly commands: CommandsService,
    private readonly store: ObjectStore,
    private readonly scope: ScopeService,
    private readonly audit: AuditService,
  ) {}

  /** Where a person's spoken name stands, and whether the worker is asking for work (KEHOACH 7.8). */
  async standing(viewer: Viewer, employeeId: number): Promise<VoiceStanding> {
    if (!this.scope.reaches(viewer, await this.scope.visibleEmployeeIds(viewer), employeeId)) {
      throw new NotFoundException("EMPLOYEE_NOT_FOUND");
    }
    const lease = new Date(Date.now() - VOICE_CLAIM_LEASE_MS);
    const [row] = await this.db.$queryRaw<
      { onKiosk: boolean; state: "PENDING" | "READY" | "FAILED" | null; current: boolean | null; making: boolean; bytes: number | null }[]
    >`
      SELECT ${onAKiosk(Prisma.sql`e."id"`)} AS "onKiosk", v."state", v."text" = normalize(e."fullName", NFC) AS "current",
             (v."claimId" IS NOT NULL AND v."claimedAt" >= ${lease}) AS "making", v."bytes"
      FROM "Employee" e LEFT JOIN "EmployeeVoice" v ON v."employeeId" = e."id"
      WHERE e."id" = ${employeeId}`;
    const workerOn = Date.now() - this.workerSeenAt < WORKER_SEEN_MS;
    if (!row?.onKiosk) {
      return { state: "NONE", seconds: null, workerOn };
    }
    // A row of the old spelling is in the worker's line again, as is no row at all.
    if (row.state === null || !row.current) {
      return { state: row.making ? "MAKING" : "QUEUED", seconds: null, workerOn };
    }
    if (row.state === "READY") {
      const seconds = row.bytes === null ? null : Math.round(((row.bytes - WAV_HEADER_BYTES) / CLIP_BYTES_PER_S) * 100) / 100;
      return { state: "READY", seconds, workerOn };
    }
    if (row.state === "FAILED") {
      return { state: "FAILED", seconds: null, workerOn };
    }
    return { state: row.making ? "MAKING" : "QUEUED", seconds: null, workerOn };
  }

  /** The next person on a kiosk with no clip of their current name, or null when there is none. */
  async claim(): Promise<VoiceJob | null> {
    this.workerSeenAt = Date.now();
    await this.sweep();
    const lease = new Date(Date.now() - VOICE_CLAIM_LEASE_MS);
    const taken = await this.db.$transaction(async (tx) => {
      await tx.$executeRaw`SELECT pg_advisory_xact_lock(${VOICE_LOCK}::int, 0)`;
      const [next] = await tx.$queryRaw<{ id: number; name: string; same: boolean; old: string | null }[]>`
        SELECT e."id", normalize(e."fullName", NFC) AS "name", v."text" = normalize(e."fullName", NFC) AS "same",
               v."sha256" AS "old"
        FROM "Employee" e LEFT JOIN "EmployeeVoice" v ON v."employeeId" = e."id"
        WHERE ${onAKiosk(Prisma.sql`e."id"`)}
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
          ...(fresh ? { sha256: null, bytes: null, attempts: 0, error: null } : {}),
        },
      });
      return { job: { employeeId: next.id, text: next.name, claimId }, stale: fresh ? next.old : null };
    });
    if (!taken) {
      return null;
    }
    if (taken.stale) {
      await this.drop([keyOf(taken.job.employeeId, taken.stale)]);
    }
    return taken.job;
  }

  /** Keep the clip a claim answers while the name is still the person's own, then ask their kiosks to fetch it. */
  async deliver(employeeId: number, claimId: string, file: Buffer): Promise<void> {
    if (!playableClip(file)) {
      throw new BadRequestException("VOICE_CLIP_INVALID");
    }
    const sha256 = createHash("sha256").update(file).digest("hex");
    const key = keyOf(employeeId, sha256);
    await this.store.put(BUCKET.voices, key, file, WAV);
    const kept = await this.db.$executeRaw`
      UPDATE "EmployeeVoice" v SET "state" = 'READY', "sha256" = ${sha256}, "bytes" = ${file.length},
        "claimId" = NULL, "error" = NULL, "updatedAt" = now()
      FROM "Employee" e
      WHERE v."employeeId" = ${employeeId} AND e."id" = v."employeeId" AND v."claimId" = ${claimId}::uuid
        AND v."state" = 'PENDING' AND v."text" = normalize(e."fullName", NFC)`;
    if (kept === 0) {
      await this.drop([key]);
      throw new ConflictException("VOICE_CLAIM_STALE");
    }
    this.log.log(`voice of employee ${employeeId} kept, ${file.length} bytes`);
    // The worker is a token, not a person: the entry has no actor, and it traces what the token wrote.
    await this.audit.record({
      action: AUDIT_ACTIONS.VOICE_KEEP,
      subject: AUDIT_SUBJECTS.EMPLOYEE,
      subjectId: String(employeeId),
      meta: { sha256, bytes: file.length },
    });
    await this.tellKiosks([employeeId]);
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
  async clip(deviceId: string, employeeId: number): Promise<{ body: Readable; bytes: number }> {
    const [row] = await this.db.$queryRaw<{ sha256: string }[]>`
      SELECT v."sha256" FROM "EmployeeVoice" v JOIN "Employee" e ON e."id" = v."employeeId"
      JOIN "DeviceEnrollment" d ON d."employeeId" = v."employeeId" AND d."deviceId" = ${deviceId} AND d."state" <> 'REVOKED'
      WHERE v."employeeId" = ${employeeId} AND v."state" = 'READY' AND v."text" = normalize(e."fullName", NFC)`;
    if (!row) {
      throw new NotFoundException("VOICE_NOT_FOUND");
    }
    const held = await this.store.get(BUCKET.voices, keyOf(employeeId, row.sha256));
    if (!held) {
      // MinIO is not backed up, so a lost clip goes back to the worker (KEHOACH 7.8).
      await this.db.employeeVoice.updateMany({
        where: { employeeId, sha256: row.sha256, state: "READY" },
        data: { state: "PENDING", sha256: null, bytes: null, claimId: null, claimedAt: null, attempts: 0 },
      });
      this.log.warn(`voice of employee ${employeeId} missing from MinIO, sent back to the worker`);
      throw new NotFoundException("VOICE_NOT_FOUND");
    }
    return held;
  }

  /** Drop the row and clip of everyone no approved kiosk holds or awaits any more (KEHOACH 7.8). */
  async sweep(): Promise<number> {
    const gone = await this.db.$queryRaw<{ employeeId: number; sha256: string | null }[]>`
      DELETE FROM "EmployeeVoice" v WHERE NOT ${onAKiosk(Prisma.sql`v."employeeId"`)}
      RETURNING v."employeeId", v."sha256"`;
    await this.drop(gone.flatMap((one) => (one.sha256 ? [keyOf(one.employeeId, one.sha256)] : [])));
    if (gone.length > 0) {
      this.log.log(`voices of ${gone.length} people on no kiosk dropped`);
    }
    return gone.length;
  }

  /** Ask the kiosks holding these people to sync, so a clip of an old name leaves them at once. */
  renamed(employeeIds: readonly number[]): Promise<void> {
    return this.tellKiosks(employeeIds);
  }

  // A kiosk that misses this still converges on its next pass (KEHOACH 7.8), so a failure only logs.
  private async tellKiosks(employeeIds: readonly number[]): Promise<void> {
    if (employeeIds.length === 0) {
      return;
    }
    const doors = await this.db.deviceEnrollment.findMany({
      where: { employeeId: { in: [...employeeIds] }, state: { not: "REVOKED" }, device: { status: "APPROVED", online: true } },
      select: { deviceId: true },
      distinct: ["deviceId"],
    });
    for (const { deviceId } of doors) {
      await this.commands
        .issue(deviceId, { action: "SYNC_VOICES" }, ISSUER)
        .catch((error: Error) => this.log.warn(`${deviceId} not asked to sync voices: ${error.message}`));
    }
  }

  // An object left behind is unreachable, as no row names it, so a failure only logs.
  private async drop(keys: readonly string[]): Promise<void> {
    await this.store
      .remove(BUCKET.voices, keys)
      .catch((error: Error) => this.log.warn(`${keys.length} voice objects left in MinIO: ${error.message}`));
  }
}
