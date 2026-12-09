import { BadRequestException, ConflictException, Inject, Injectable, Logger, NotFoundException, OnModuleInit } from "@nestjs/common";
import { ConfigService } from "@nestjs/config";
import type { BiometricConsent, Device, DeviceEnrollment, FaceTemplate, Prisma } from "@prisma/client";
import pg from "pg";

import type { EnrollPayload } from "../../common/generated/enroll_payload.js";
import { ScopeService } from "../../common/scope/scope.service.js";
import type { Viewer } from "../../common/scope/viewer.js";
import type { Env } from "../../config/env.schema.js";
import { PrismaService } from "../../database/prisma.service.js";
import { QUEUE_TOKEN, type Queues } from "../../queue/queue.module.js";
import { JOB, QUEUE } from "../../queue/queues.js";
import { AUDIT_ACTIONS, AUDIT_SUBJECTS, type AuditAction } from "../audit/audit-actions.js";
import { AuditService } from "../audit/audit.service.js";
import { MqttService } from "../mqtt/mqtt.service.js";
import { FEED, RealtimeGateway } from "../realtime/realtime.gateway.js";
import { VoicesService } from "../voices/voices.service.js";
import { ConsentService } from "./consent.service.js";
import { recaptureDue } from "./recapture.js";
import { openTemplate, sealTemplate } from "./template-crypto.js";

const NO_EMPLOYEE = 0;
const FIRST_TEMPLATE = 0;
// First key of pg_advisory_xact_lock, so one person's captures are taken one at a time.
const CAPTURE_LOCK = 75;
const SCRUB_LOCK_WAIT_MS = 5000;
// Ten to three in the morning in APP_TIMEZONE, after the notice cleanup at 02:40.
const kUnusedSetsCron = "50 2 * * *";

type Named = { fullName: string; code: string; embeddingVersion: string | null };
type Holder = { employeeId: number; employee: Named };
type Build = (version: number, deviceId: string) => EnrollPayload | Promise<EnrollPayload>;
type Door = { id: string; rosterVersion: number };
type Told<T> = { builds: Build[]; value: T };
// A door the person gains while the locks are taken widens the set, and the erase starts again.
type Erased<T> = { widen: string[] } | { widen: null; value: T; doors: Door[] };
// A kiosk's newest resync: its first number, when its last message left, the number heard since.
type Run = { from: number; endedAt: number; heard?: number };

// The set a door is sent: its own model's, or the last capture's when it never named one (KEHOACH 7.5).
function setFor(door: string | null, lastCapture: string | null): string | null {
  return door ?? lastCapture;
}

// A door new to a person is handed their face only when it names its model (KEHOACH 7.5).
function heldOn(model: string, employeeIds: readonly number[]): Prisma.FaceTemplateWhereInput {
  return { employeeId: { in: [...employeeIds] }, embeddingVersion: model };
}

// The kiosk fonts hold precomposed Vietnamese letters only, so a name typed decomposed loses its marks.
function onGlass(fullName: string): string {
  return fullName.normalize("NFC");
}

export interface AssignableDevice {
  id: string;
  name: string | null;
  location: string | null;
}

/** Where one person stands on one kiosk. */
export interface KioskStanding extends AssignableDevice {
  state: DeviceEnrollment["state"];
}

@Injectable()
export class EnrollmentService implements OnModuleInit {
  private readonly log = new Logger(EnrollmentService.name);
  // One sender per kiosk (KEHOACH 9.23). Held in this process: one api holds the broker session.
  // Lock order: kiosks in id order, then a person's CAPTURE_LOCK, then their Employee row.
  private readonly doors = new Map<string, Promise<void>>();
  private readonly resyncing = new Map<string, number>();
  private readonly runs = new Map<string, Run>();

  constructor(
    private readonly db: PrismaService,
    private readonly mqtt: MqttService,
    private readonly consent: ConsentService,
    private readonly audit: AuditService,
    private readonly config: ConfigService<Env, true>,
    private readonly feed: RealtimeGateway,
    private readonly scope: ScopeService,
    @Inject(QUEUE_TOKEN) private readonly queues: Queues,
    private readonly voices: VoicesService,
  ) {}

  // Upserting by scheduler id: a restart re-states it, never adds a second.
  async onModuleInit(): Promise<void> {
    await this.queues[QUEUE.people].upsertJobScheduler(
      "faces-unused-nightly",
      { pattern: kUnusedSetsCron, tz: this.config.get("APP_TIMEZONE", { infer: true }) },
      { name: JOB.facesUnused, data: { type: JOB.facesUnused } },
    );
  }

  /** The kiosks a person can be put on, by name (KEHOACH 7.5). */
  assignable(): Promise<AssignableDevice[]> {
    return this.db.device.findMany({
      where: { status: "APPROVED" },
      select: { id: true, name: true, location: true },
      orderBy: [{ name: "asc" }, { id: "asc" }],
    });
  }

  /** Where a person stands on every kiosk still holding or awaiting them (KEHOACH 7.5). */
  async standing(viewer: Viewer, employeeId: number): Promise<KioskStanding[]> {
    if (!(await this.reaches(viewer, employeeId))) {
      throw new NotFoundException("EMPLOYEE_NOT_FOUND");
    }
    const rows = await this.db.deviceEnrollment.findMany({
      where: { employeeId, state: { not: "REVOKED" } },
      include: { device: { select: { name: true, location: true } } },
      orderBy: { deviceId: "asc" },
    });
    return rows.map((row) => ({
      id: row.deviceId,
      name: row.device.name,
      location: row.device.location,
      state: row.state,
    }));
  }

  /** `assign` on a viewer's word, written down under the person; one outside their reach answers EMPLOYEE_NOT_FOUND (KEHOACH 9.4). */
  async assignAs(viewer: Viewer, deviceId: string, employeeId: number): Promise<DeviceEnrollment> {
    if (!(await this.reaches(viewer, employeeId))) {
      throw new NotFoundException("EMPLOYEE_NOT_FOUND");
    }
    const pair = await this.assign(deviceId, employeeId);
    await this.notePair(viewer, AUDIT_ACTIONS.ENROLLMENT_ASSIGN, pair);
    return pair;
  }

  /**
   * Put a person on a kiosk, so nobody types a UID. A door new to them is sent
   * the face the server holds when it runs that face's model, and asked for a
   * capture otherwise; a pair that already holds a face goes to RETAKE and
   * keeps matching until the new capture lands (KEHOACH 7.5).
   */
  async assign(deviceId: string, employeeId: number): Promise<DeviceEnrollment> {
    await this.consent.require(employeeId);
    const [, employee] = await Promise.all([this.inFleet(deviceId), this.employee(employeeId)]);
    const ask: Build = (version, to) => this.expect(employeeId, employee, version, to);
    return this.tell(deviceId, async (tx) => {
      const where = { deviceId_employeeId: { deviceId, employeeId } };
      const pair = await tx.deviceEnrollment.findUnique({ where });
      if (pair?.state === "ENROLLED" || pair?.state === "RETAKE") {
        return { value: await tx.deviceEnrollment.update({ where, data: { state: "RETAKE" } }), builds: [ask] };
      }
      const { model, faces } = await this.handOut(tx, deviceId, [employeeId]);
      const held = faces.get(employeeId);
      const data = held
        ? { state: "ENROLLED" as const, templateIdx: held[held.length - 1].templateIdx }
        : { state: "ASSIGNED" as const };
      const row = await tx.deviceEnrollment.upsert({ where, update: data, create: { deviceId, employeeId, ...data } });
      const holder = { employeeId, employee: { ...employee, embeddingVersion: model } };
      return { value: row, builds: held ? this.buildsFor(holder, held) : [ask] };
    });
  }

  /** Put many people on one kiosk. Only a pair that is absent or REVOKED is written: ENROLLED and sent the
   *  held face when the kiosk runs its model, else ASSIGNED and asked for; the counter moves once (KEHOACH 7.5).
   *  @ctx task | sends after the commit; a send that fails is left to the next heartbeat's resync
   *  @ret the version each person's last message carries, who got a held face, and the counter after the run
   */
  async assignMany(
    deviceId: string,
    people: readonly { id: number; code: string; fullName: string }[],
  ): Promise<{ versions: Map<number, number>; handed: Set<number>; rosterVersion: number }> {
    const ids = people.map((one) => one.id);
    return this.atDoors([deviceId], async () => {
      const written = await this.db.$transaction(async (tx) => {
        const { model, faces } = await this.handOut(tx, deviceId, ids);
        const last = (id: number) => faces.get(id)?.at(-1)?.templateIdx ?? null;
        const put = await tx.$queryRaw<{ employeeId: number }[]>`
          INSERT INTO "DeviceEnrollment" ("deviceId", "employeeId", "state", "templateIdx", "updatedAt")
          SELECT ${deviceId}, v."id", v."state"::"EnrollmentState", v."templateIdx", now()
            FROM unnest(
                   ${ids}::int[],
                   ${ids.map((id) => (faces.has(id) ? "ENROLLED" : "ASSIGNED"))}::text[],
                   ${ids.map(last)}::int[]
                 ) AS v("id", "state", "templateIdx")
          ON CONFLICT ("deviceId", "employeeId") DO UPDATE SET
            "state" = EXCLUDED."state",
            "templateIdx" = COALESCE(EXCLUDED."templateIdx", "DeviceEnrollment"."templateIdx"),
            "updatedAt" = now()
           WHERE "DeviceEnrollment"."state" = 'REVOKED'::"EnrollmentState"
          RETURNING "employeeId"
        `;
        const kept = new Set(put.map((one) => one.employeeId));
        const order = people.filter((one) => kept.has(one.id));
        const runs = order.map((one) => {
          const held = faces.get(one.id);
          return held
            ? this.buildsFor({ employeeId: one.id, employee: { ...one, embeddingVersion: model } }, held)
            : [(version: number, to: string) => this.expect(one.id, one, version, to)];
        });
        const handed = new Set(order.filter((one) => faces.has(one.id)).map((one) => one.id));
        const count = runs.reduce((sum, run) => sum + run.length, 0);
        return { order, runs, handed, top: await this.reserve(tx, deviceId, count) };
      });
      const { order, runs, handed, top } = written;
      const builds = runs.flat();
      await this.deliver(deviceId, builds, top).catch((error: Error) =>
        this.log.warn(`${deviceId} did not hear its assignments yet: ${error.message}`),
      );
      let reached = top - builds.length;
      const versions = new Map(order.map((one, at) => [one.id, (reached += runs[at].length)]));
      return { versions, handed, rosterVersion: top };
    });
  }

  /** Who among these people a kiosk would be sent a held face for, rather than asked to capture (KEHOACH 7.5).
   *  @ctx task | reads only; a capture landing after it can make assign or assignMany answer otherwise
   */
  async handsOver(deviceId: string, employeeIds: readonly number[]): Promise<Set<number>> {
    const door =
      employeeIds.length === 0
        ? null
        : await this.db.device.findUnique({ where: { id: deviceId }, select: { embeddingVersion: true } });
    if (!door?.embeddingVersion) {
      return new Set();
    }
    const held = await this.db.faceTemplate.findMany({
      where: heldOn(door.embeddingVersion, employeeIds),
      select: { employeeId: true },
      distinct: ["employeeId"],
    });
    return new Set(held.map((one) => one.employeeId));
  }

  // Rows held FOR SHARE, so no capture or erase (holdFace) lands between this read and the commit.
  private async handOut(
    tx: Prisma.TransactionClient,
    deviceId: string,
    employeeIds: readonly number[],
  ): Promise<{ model: string | null; faces: Map<number, FaceTemplate[]> }> {
    const door = await tx.device.findUniqueOrThrow({ where: { id: deviceId }, select: { embeddingVersion: true } });
    await tx.$executeRaw`SELECT 1 FROM "Employee" WHERE "id" = ANY(${[...employeeIds]}::int[]) ORDER BY "id" FOR SHARE`;
    const faces = new Map<number, FaceTemplate[]>();
    if (!door.embeddingVersion) {
      return { model: null, faces };
    }
    const held = await tx.faceTemplate.findMany({
      where: heldOn(door.embeddingVersion, employeeIds),
      orderBy: [{ employeeId: "asc" }, { templateIdx: "asc" }],
    });
    for (const sample of held) {
      faces.set(sample.employeeId, [...(faces.get(sample.employeeId) ?? []), sample]);
    }
    return { model: door.embeddingVersion, faces };
  }

  // The row lock is what handOut waits on; a bulk run cannot take one advisory lock per person.
  private async holdFace(tx: Prisma.TransactionClient, employeeId: number): Promise<void> {
    await tx.$executeRaw`SELECT pg_advisory_xact_lock(${CAPTURE_LOCK}::int, ${employeeId}::int)`;
    await tx.$executeRaw`SELECT 1 FROM "Employee" WHERE "id" = ${employeeId} FOR NO KEY UPDATE`;
  }

  /** Withdraw a person from a kiosk; the kiosk drops any template it holds. */
  async revoke(viewer: Viewer, deviceId: string, employeeId: number): Promise<DeviceEnrollment> {
    await this.device(deviceId);
    if (!(await this.reaches(viewer, employeeId))) {
      throw new NotFoundException("ENROLLMENT_NOT_FOUND");
    }
    const pair = await this.tell(deviceId, async (tx) => {
      // A pair already revoked keeps its time: punches its door took up to then still count (KEHOACH 9.8).
      await tx.deviceEnrollment.updateMany({
        where: { deviceId, employeeId, state: { not: "REVOKED" } },
        data: { state: "REVOKED", revokedAt: new Date() },
      });
      const pair = await tx.deviceEnrollment.findUnique({ where: { deviceId_employeeId: { deviceId, employeeId } } });
      if (!pair) {
        throw new NotFoundException("ENROLLMENT_NOT_FOUND");
      }
      return { value: pair, builds: [(version, to) => this.dropAll(employeeId, version, to)] };
    });
    await this.notePair(viewer, AUDIT_ACTIONS.ENROLLMENT_REMOVE, pair);
    await this.dropVoices();
    return pair;
  }

  private notePair(viewer: Viewer, action: AuditAction, pair: DeviceEnrollment): Promise<void> {
    return this.audit.record({
      actorId: viewer.userId,
      action,
      subject: AUDIT_SUBJECTS.EMPLOYEE,
      subjectId: String(pair.employeeId),
      meta: { deviceId: pair.deviceId, state: pair.state },
    });
  }

  /**
   * Erase a person's face on every kiosk holding it. The personnel record
   * stays; the biometric does not (Nghi dinh 13/2023, KEHOACH 9.19).
   */
  async erase(employeeId: number, actorId: string | undefined, why: string): Promise<{ devices: number }> {
    const { doors } = await this.eraseWith(employeeId, async () => undefined);
    await this.noteErased(employeeId, doors, actorId, why);
    return { devices: doors.length };
  }

  /**
   * Withdraw consent and erase the face in one transaction, so neither half
   * stands without the other. Asking again after a withdrawal erases again,
   * which is how a delete that never reached a kiosk gets another go.
   */
  async withdrawConsent(viewer: Viewer, employeeId: number): Promise<{ consent: BiometricConsent; devices: number }> {
    this.consent.mayRecordFor(viewer, employeeId);
    const { value, doors } = await this.eraseWith(employeeId, async (tx) => {
      const live = await tx.biometricConsent.findFirst({
        where: { employeeId, state: "GRANTED" },
        orderBy: { grantedAt: "desc" },
      });
      const held =
        live ??
        (await tx.biometricConsent.findFirst({ where: { employeeId }, orderBy: { grantedAt: "desc" } }));
      if (!held) {
        throw new BadRequestException("CONSENT_NOT_GRANTED");
      }
      if (live) {
        await tx.biometricConsent.updateMany({
          where: { employeeId, state: "GRANTED" },
          data: { state: "WITHDRAWN", withdrawnAt: new Date() },
        });
      }
      return { heldId: held.id, fresh: live !== null };
    });
    const consent = await this.db.biometricConsent.findUniqueOrThrow({ where: { id: value.heldId } });
    if (value.fresh) {
      await this.audit.record({
        actorId: viewer.userId,
        action: AUDIT_ACTIONS.BIOMETRIC_CONSENT_WITHDRAW,
        subject: AUDIT_SUBJECTS.EMPLOYEE,
        subjectId: String(employeeId),
      });
    }
    await this.noteErased(employeeId, doors, viewer.userId, "consent withdrawn");
    return { consent, devices: doors.length };
  }

  /** Run `first`, erase the person and tell every door holding them, under all those doors' locks. */
  private async eraseWith<T>(
    employeeId: number,
    first: (tx: Prisma.TransactionClient) => Promise<T>,
  ): Promise<{ value: T; doors: Door[] }> {
    let doors = await this.doorsOf(this.db, employeeId);
    for (;;) {
      const locked = doors;
      const ran = await this.atDoors(locked, async () => {
        const done = await this.db.$transaction(async (tx): Promise<Erased<T>> => {
          await this.holdFace(tx, employeeId);
          const now = await this.doorsOf(tx, employeeId);
          if (now.some((id) => !locked.includes(id))) {
            return { widen: now };
          }
          const value = await first(tx);
          return { widen: null, value, doors: await this.eraseIn(tx, employeeId, now) };
        });
        if (done.widen !== null) {
          return done;
        }
        // A door that misses the delete still reports the old counter, and its next heartbeat resyncs it.
        for (const door of done.doors) {
          await this.deliver(door.id, [(version, to) => this.dropAll(employeeId, version, to)], door.rosterVersion).catch(
            (error: Error) => this.log.warn(`${door.id} did not hear the erase of ${employeeId} yet: ${error.message}`),
          );
        }
        return done;
      });
      if (ran.widen === null) {
        return ran;
      }
      doors = [...new Set([...locked, ...ran.widen])];
    }
  }

  private async doorsOf(db: Prisma.TransactionClient, employeeId: number): Promise<string[]> {
    const rows = await db.deviceEnrollment.findMany({ where: { employeeId }, select: { deviceId: true } });
    return rows.map((row) => row.deviceId);
  }

  /** The database half of an erase; the counter of every door moves with it. */
  private async eraseIn(tx: Prisma.TransactionClient, employeeId: number, doorIds: string[]): Promise<Door[]> {
    await tx.faceTemplate.deleteMany({ where: { employeeId } });
    await tx.employee.update({ where: { id: employeeId }, data: { embeddingVersion: null } });
    // A pair revoked earlier keeps its own time: punches its door took up to then still count (KEHOACH 9.8).
    await tx.deviceEnrollment.updateMany({
      where: { employeeId, state: { not: "REVOKED" } },
      data: { state: "REVOKED", revokedAt: new Date() },
    });
    if (doorIds.length === 0) {
      return [];
    }
    return tx.$queryRaw<Door[]>`
      UPDATE "Device" SET "rosterVersion" = "rosterVersion" + 1, "updatedAt" = now()
       WHERE "id" = ANY(${doorIds}::text[])
      RETURNING "id", "rosterVersion"
    `;
  }

  /** Erase every set of a recognition model no approved kiosk runs, or none while one has not named its model (KEHOACH 7.5, 9.19).
   *  @ctx job | nightly; one audit row per person whose set went
   */
  async dropUnusedSets(): Promise<{ people: number; templates: number }> {
    const fleet = await this.db.device.findMany({ where: { status: "APPROVED" }, select: { id: true, embeddingVersion: true } });
    const unnamed = fleet.filter((one) => one.embeddingVersion === null).map((one) => one.id);
    if (unnamed.length > 0) {
      this.log.warn(`no face set erased: ${unnamed.join(", ")} never named its recognition model`);
      return { people: 0, templates: 0 };
    }
    const runs = [...new Set(fleet.map((one) => one.embeddingVersion as string))];
    const gone = await this.db.$queryRaw<{ employeeId: number; embeddingVersion: string | null }[]>`
      DELETE FROM "FaceTemplate"
       WHERE "embeddingVersion" IS NULL OR NOT ("embeddingVersion" = ANY(${runs}::text[]))
      RETURNING "employeeId", "embeddingVersion"
    `;
    const models = new Map<number, Set<string>>();
    for (const one of gone) {
      models.set(one.employeeId, (models.get(one.employeeId) ?? new Set()).add(one.embeddingVersion ?? "unknown"));
    }
    if (gone.length > 0) {
      await this.scrubTemplates();
    }
    for (const [employeeId, sets] of models) {
      await this.audit.record({
        action: AUDIT_ACTIONS.BIOMETRIC_ERASE,
        subject: AUDIT_SUBJECTS.EMPLOYEE,
        subjectId: String(employeeId),
        meta: { models: [...sets], why: "no approved kiosk runs the model" },
      });
    }
    this.log.log(`erased ${gone.length} template(s) of ${models.size} person(s) on models no kiosk runs`);
    return { people: models.size, templates: gone.length };
  }

  /** The kiosks a person must capture at again, for a recognition model newer than every face they hold (KEHOACH 9.21.4). */
  async recaptureAt(employeeId: number): Promise<AssignableDevice[]> {
    const due = await recaptureDue(this.db, [employeeId]);
    if (due.length === 0) {
      return [];
    }
    return this.db.device.findMany({
      where: { id: { in: due.map((one) => one.deviceId) } },
      select: { id: true, name: true, location: true },
      orderBy: [{ name: "asc" }, { id: "asc" }],
    });
  }

  private async noteErased(employeeId: number, doors: Door[], actorId: string | undefined, why: string): Promise<void> {
    await this.scrubTemplates();
    await this.audit.record({
      actorId,
      action: AUDIT_ACTIONS.BIOMETRIC_ERASE,
      subject: AUDIT_SUBJECTS.EMPLOYEE,
      subjectId: String(employeeId),
      meta: { devices: doors.length, why },
    });
    this.log.warn(`erased biometrics for ${employeeId} on ${doors.length} kiosk(s): ${why}`);
    await this.dropVoices();
  }

  // A spoken name lives only while its person is on a kiosk (KEHOACH 7.8); the next claim sweeps again.
  private async dropVoices(): Promise<void> {
    await this.voices.sweep().catch((error: Error) => this.log.warn(`voices not swept: ${error.message}`));
  }

  /** Send a renamed person's kiosks the new name: the samples they hold again, or the ask (KEHOACH 7.5, 7.8).
   *  @ctx task | sends after each kiosk's commit; a kiosk that misses it shows the old name until its resync
   */
  async renamed(employeeId: number): Promise<void> {
    const rows = await this.db.deviceEnrollment.findMany({
      where: { employeeId, state: { not: "REVOKED" }, device: { status: "APPROVED" } },
      include: {
        employee: { select: { fullName: true, code: true, embeddingVersion: true } },
        device: { select: { embeddingVersion: true } },
      },
    });
    for (const row of rows) {
      await this.tell(row.deviceId, async (tx) => {
        const builds: Build[] =
          row.state === "ASSIGNED"
            ? [(version, to) => this.expect(employeeId, row.employee, version, to)]
            : await this.samplesFor(tx, row, row.device.embeddingVersion);
        return { value: undefined, builds };
      }).catch((error: Error) => this.log.warn(`${row.deviceId} did not hear the new name of ${employeeId}: ${error.message}`));
    }
  }

  /** What a kiosk reported. A captured sample is weighed; a retake or a removal asked at the kiosk
   *  changes no pair, and the door is told what the server holds (KEHOACH 7.5).
   */
  async takeReport(deviceId: string, report: EnrollPayload): Promise<void> {
    switch (report.op) {
      case "UPSERT":
        await this.takeSample(deviceId, report);
        // No request carried the kiosk's report, so the change interceptor never announced it.
        this.feed.publish(FEED.change, { resources: ["enrollments"] }, report.employeeId);
        return;
      case "RETAKE":
        this.log.warn(`${deviceId} asked to retake ${report.employeeId}, which only the dashboard does`);
        return this.unasked(deviceId, report.employeeId);
      case "DELETE_EMPLOYEE":
        this.log.warn(`${deviceId} asked to remove ${report.employeeId}, which only the dashboard does`);
        return this.refuse(deviceId, report.employeeId);
      default:
        this.log.warn(`${deviceId} sent ${report.op} up, which only the server sends`);
    }
  }

  /**
   * A door given the person opens a new session and it replaces every old
   * sample; a door already enrolled adds only samples of the session held.
   * Anything else is refused and the door is sent what the server holds.
   */
  private async takeSample(deviceId: string, report: EnrollPayload): Promise<void> {
    if (!report.embedding || report.scale === undefined) {
      this.log.warn(`${deviceId} reported a sample of ${report.employeeId} with no template`);
      return;
    }
    const employeeId = report.employeeId;
    const door = await this.db.device.findUnique({ where: { id: deviceId }, select: { embeddingVersion: true } });
    const model = report.embeddingVersion ?? door?.embeddingVersion ?? null;
    const setOf = model ? { employeeId, embeddingVersion: model } : null;
    const session = new Date(report.updatedAt);
    const sealed = sealTemplate(Buffer.from(report.embedding, "base64"), this.key());
    let overwrote = false;
    const verdict = await this.db.$transaction(async (tx) => {
      await this.holdFace(tx, employeeId);
      const pair = await tx.deviceEnrollment.findUnique({
        where: { deviceId_employeeId: { deviceId, employeeId } },
      });
      if (!pair) {
        return "stranger" as const;
      }
      // Consent can go while a kiosk is mid-capture; a face taken after that is not kept (KEHOACH 9.19).
      if ((await tx.biometricConsent.count({ where: { employeeId, state: "GRANTED" } })) === 0) {
        return "unconsented" as const;
      }
      if (!setOf) {
        return "unplaced" as const;
      }
      const held = await tx.faceTemplate.findFirst({ where: setOf, select: { capturedAt: true } });
      const current = held?.capturedAt.getTime() === session.getTime();
      const waiting = pair.state === "ASSIGNED" || pair.state === "RETAKE";
      if (waiting && current) {
        return "repeat" as const;
      }
      if (!(waiting || (pair.state === "ENROLLED" && current && this.opened(pair, session)))) {
        return "refused" as const;
      }
      if (waiting && held) {
        await tx.faceTemplate.deleteMany({ where: setOf });
      } else {
        overwrote = (await tx.faceTemplate.count({ where: { ...setOf, templateIdx: report.templateIdx } })) > 0;
      }
      const sample = {
        embedding: sealed,
        scale: report.scale ?? 0,
        quality: report.quality ?? null,
        capturedAt: session,
      };
      await tx.faceTemplate.upsert({
        where: { employeeId_embeddingVersion_templateIdx: { ...setOf, templateIdx: report.templateIdx } },
        update: sample,
        create: { ...setOf, templateIdx: report.templateIdx, ...sample },
      });
      await tx.deviceEnrollment.update({
        where: { deviceId_employeeId: { deviceId, employeeId } },
        data: {
          state: "ENROLLED",
          templateIdx: report.templateIdx,
          ...(waiting ? { sessionAt: session, sessionOpenedAt: new Date() } : {}),
        },
      });
      await tx.employee.update({ where: { id: employeeId }, data: { embeddingVersion: model } });
      return waiting && held ? ("replaced" as const) : ("added" as const);
    });
    switch (verdict) {
      case "stranger":
        this.log.warn(`${deviceId} reported a face for ${employeeId}, which it was never given`);
        return;
      case "unconsented":
        this.log.warn(`${deviceId} captured ${employeeId}, who has no consent in force; told to drop it`);
        return this.say(deviceId, (version, to) => this.dropAll(employeeId, version, to));
      case "repeat":
        return;
      case "refused":
        this.log.warn(`${deviceId} captured ${employeeId} outside its turn, sending it the held samples`);
        return this.refuse(deviceId, employeeId);
      case "unplaced":
        this.log.warn(`${deviceId} captured ${employeeId} without naming its model, sending it the held samples`);
        return this.refuse(deviceId, employeeId);
      default:
        if (verdict === "replaced" || overwrote) {
          await this.scrubTemplates();
        }
        await this.spread(deviceId, { employeeId, embeddingVersion: model as string, templateIdx: report.templateIdx }, verdict === "replaced");
        this.log.log(`${deviceId} enrolled employee ${employeeId} sample ${report.templateIdx}`);
    }
  }

  // A deleted row lives on as a dead tuple, and a physical base copies pages whole (KEHOACH 9.22.7).
  // Its own connection carries the lock timeout, so a held lock never queues every reader behind it.
  private async scrubTemplates(): Promise<void> {
    const client = new pg.Client({
      connectionString: this.config.get("DATABASE_URL", { infer: true }),
      options: `-c lock_timeout=${SCRUB_LOCK_WAIT_MS}`,
    });
    const filenode = async () =>
      String((await client.query(`SELECT pg_relation_filenode('"FaceTemplate"') AS node`)).rows[0].node);
    try {
      await client.connect();
      const held = await filenode();
      await client.query('VACUUM (FULL) "FaceTemplate"');
      if ((await filenode()) === held) {
        this.log.error("FaceTemplate kept its file, so this role cannot rewrite it; the nightly backup does");
      }
    } catch (error) {
      this.log.error(`FaceTemplate not rewritten, the nightly backup rewrites it: ${(error as Error).message}`);
    } finally {
      await client.end().catch(() => undefined);
    }
  }

  // The session start reaches every kiosk with its samples, so matching it proves nothing on its own (KEHOACH 7.5).
  private opened(pair: DeviceEnrollment, session: Date): boolean {
    const windowMs = this.config.get("ENROLL_SESSION_MINUTES", { infer: true }) * 60_000;
    return (
      pair.sessionAt?.getTime() === session.getTime() &&
      pair.sessionOpenedAt !== null &&
      Date.now() - pair.sessionOpenedAt.getTime() <= windowMs
    );
  }

  // A retake opens only from the dashboard: a pair still waiting is asked for again, any other row the kiosk drops.
  private async unasked(deviceId: string, employeeId: number): Promise<void> {
    await this.tell(deviceId, async (tx) => {
      const pair = await tx.deviceEnrollment.findUnique({
        where: { deviceId_employeeId: { deviceId, employeeId } },
        include: { employee: { select: { fullName: true, code: true } } },
      });
      const waiting = pair?.state === "ASSIGNED" || pair?.state === "RETAKE";
      const build: Build =
        pair && waiting && (await this.consent.live(employeeId))
          ? (version, to) => this.expect(employeeId, pair.employee, version, to)
          : (version, to) => this.withdraw(employeeId, version, to);
      return { value: undefined, builds: [build] };
    });
  }

  /** Bring one door back to what the server holds for one person (KEHOACH 7.5). */
  private async refuse(deviceId: string, employeeId: number): Promise<void> {
    await this.tell(deviceId, async (tx) => {
      const pair = await tx.deviceEnrollment.findUnique({
        where: { deviceId_employeeId: { deviceId, employeeId } },
        include: {
          employee: { select: { fullName: true, code: true, embeddingVersion: true } },
          device: { select: { embeddingVersion: true } },
        },
      });
      const builds: Build[] = [(version, to) => this.dropAll(employeeId, version, to)];
      if (pair && pair.state !== "REVOKED") {
        builds.push(...(await this.samplesFor(tx, pair, pair.device.embeddingVersion)));
        // A drop and an upsert both take a person off the pending list, so the ask goes last.
        if (pair.state !== "ENROLLED") {
          builds.push((version, to) => this.expect(employeeId, pair.employee, version, to));
        }
      }
      return { value: undefined, builds };
    });
  }

  /** Send a kiosk the whole roster it should hold, numbered above `floor` (KEHOACH 7.5).
   *  @ctx task | blocking | takes the kiosk's lock
   */
  async resync(deviceId: string, floor = 0): Promise<number> {
    await this.inFleet(deviceId);
    this.resyncing.set(deviceId, (this.resyncing.get(deviceId) ?? 0) + 1);
    try {
      return await this.atDoors([deviceId], () => this.replay(deviceId, floor));
    } finally {
      const left = (this.resyncing.get(deviceId) ?? 1) - 1;
      if (left > 0) {
        this.resyncing.set(deviceId, left);
      } else {
        this.resyncing.delete(deviceId);
      }
    }
  }

  // Read the roster under the kiosk's lock, so nothing sent to it can fall between the read and the run.
  private async replay(deviceId: string, floor: number): Promise<number> {
    const device = await this.device(deviceId);
    const rows = await this.db.deviceEnrollment.findMany({
      where: { deviceId, state: { in: ["ASSIGNED", "ENROLLED", "RETAKE"] } },
      include: { employee: { select: { fullName: true, code: true, embeddingVersion: true } } },
      orderBy: { employeeId: "asc" },
    });
    // A person with no set on the kiosk's model is asked for again.
    const held = await this.db.faceTemplate.findMany({
      where: { employeeId: { in: rows.map((row) => row.employeeId) }, embeddingVersion: { not: null } },
      orderBy: [{ employeeId: "asc" }, { templateIdx: "asc" }],
    });
    const builds: Build[] = [];
    const waiting: number[] = [];
    for (const row of rows) {
      const model = setFor(device.embeddingVersion, row.employee.embeddingVersion);
      const samples = this.buildsFor(
        row,
        held.filter((sample) => sample.employeeId === row.employeeId && sample.embeddingVersion === model),
      );
      builds.push(...samples);
      // An upsert takes a person off the pending list, so the ask goes after it.
      if (row.state !== "ENROLLED" || samples.length === 0) {
        builds.push((version, to) => this.expect(row.employeeId, row.employee, version, to));
      }
      if (row.state !== "ASSIGNED" && samples.length === 0) {
        waiting.push(row.employeeId);
      }
    }
    const top = await this.db.$transaction(async (tx) => {
      await tx.deviceEnrollment.updateMany({
        where: { deviceId, employeeId: { in: waiting }, state: { in: ["ENROLLED", "RETAKE"] } },
        data: { state: "ASSIGNED" },
      });
      return this.reserve(tx, deviceId, builds.length + 1, floor);
    });
    // Every message carries the number the kiosk reaches by applying it, so a dropped one leaves it short.
    const base = top - builds.length;
    await this.mqtt.publishDown("enroll", deviceId, {
      op: "REPLACE_ALL",
      employeeId: NO_EMPLOYEE,
      templateIdx: FIRST_TEMPLATE,
      updatedAt: Date.now(),
      rosterVersion: base,
      deviceId,
    } satisfies EnrollPayload);
    await this.deliver(deviceId, builds, top);
    this.runs.set(deviceId, { from: base, endedAt: Date.now() });
    if (waiting.length > 0) {
      this.feed.publish(FEED.change, { resources: ["enrollments"] }, waiting);
    }
    this.log.log(`${deviceId} resynced to roster ${top}, ${rows.length} entries, ${waiting.length} to capture again`);
    return top;
  }

  /** Bring a kiosk level when its heartbeat names another roster number, lower or higher (KEHOACH 9.23).
   *  @ctx task | blocking | takes the kiosk's lock when it resyncs
   */
  async converge(deviceId: string, reported: number | undefined, heardAt = new Date()): Promise<void> {
    if (reported === undefined || this.resyncing.has(deviceId)) {
      return;
    }
    const device = await this.db.device.findUnique({ where: { id: deviceId }, select: { rosterVersion: true, status: true } });
    if (device?.status !== "APPROVED") {
      return;
    }
    const last = this.runs.get(deviceId);
    if (reported === device.rosterVersion) {
      this.runs.delete(deviceId);
      return;
    }
    if (last && heardAt.getTime() <= last.endedAt) {
      return;
    }
    // Still climbing through the last run: one resync per kiosk at a time, and a stalled one is resent.
    if (last && reported >= last.from && reported < device.rosterVersion && reported !== last.heard) {
      last.heard = reported;
      return;
    }
    this.log.warn(`${deviceId} is at roster ${reported}, server holds ${device.rosterVersion}`);
    await this.resync(deviceId, reported);
  }

  /** One builder per sample of the set the server holds for this person on the door's model, each an audited read (KEHOACH 9.19). */
  private async samplesFor(db: Prisma.TransactionClient, row: Holder, door: string | null): Promise<Build[]> {
    const model = setFor(door, row.employee.embeddingVersion);
    if (!model) {
      return [];
    }
    const held = await db.faceTemplate.findMany({
      where: { employeeId: row.employeeId, embeddingVersion: model },
      orderBy: { templateIdx: "asc" },
    });
    return this.buildsFor(row, held);
  }

  // A sample whose model is unknown is one no kiosk can be told to compare against.
  private buildsFor(row: Holder, held: FaceTemplate[]): Build[] {
    return held
      .filter((sample) => sample.embeddingVersion !== null)
      .map((sample) => (version: number, to: string) => this.upsertOf(row, sample, version, to));
  }

  private async upsertOf(
    row: Holder,
    held: FaceTemplate,
    version: number,
    deviceId: string,
  ): Promise<EnrollPayload> {
    await this.audit.record({
      action: AUDIT_ACTIONS.BIOMETRIC_READ,
      subject: AUDIT_SUBJECTS.EMPLOYEE,
      subjectId: String(row.employeeId),
      meta: { deviceId, templateIdx: held.templateIdx },
    });
    return {
      op: "UPSERT",
      employeeId: row.employeeId,
      templateIdx: held.templateIdx,
      updatedAt: held.capturedAt.getTime(),
      embedding: openTemplate(held.embedding, this.key()).toString("base64"),
      scale: held.scale,
      embeddingVersion: held.embeddingVersion ?? undefined,
      fullName: onGlass(row.employee.fullName),
      rosterVersion: version,
      deviceId,
    };
  }

  private expect(employeeId: number, employee: Omit<Named, "embeddingVersion">, version: number, deviceId: string): EnrollPayload {
    return {
      op: "ASSIGN",
      employeeId,
      templateIdx: FIRST_TEMPLATE,
      updatedAt: Date.now(),
      fullName: onGlass(employee.fullName),
      employeeCode: employee.code,
      rosterVersion: version,
      deviceId,
    };
  }

  private withdraw(employeeId: number, version: number, deviceId: string): EnrollPayload {
    return { op: "REVOKE", employeeId, templateIdx: FIRST_TEMPLATE, updatedAt: Date.now(), rosterVersion: version, deviceId };
  }

  private dropAll(employeeId: number, version: number, deviceId: string): EnrollPayload {
    return {
      op: "DELETE_EMPLOYEE",
      employeeId,
      templateIdx: FIRST_TEMPLATE,
      updatedAt: Date.now(),
      rosterVersion: version,
      deviceId,
    };
  }

  /** Each door on the sample's model would otherwise hold only what it captured itself, and no
   *  heartbeat reports that difference; a door on another model keeps its own set (KEHOACH 9.23 rule 7, 7.5).
   */
  private async spread(
    fromDeviceId: string,
    at: { employeeId: number; embeddingVersion: string; templateIdx: number },
    replaced: boolean,
  ): Promise<void> {
    const { employeeId, templateIdx } = at;
    const others = await this.db.deviceEnrollment.findMany({
      where: { employeeId, deviceId: { not: fromDeviceId }, state: { not: "REVOKED" }, device: { status: "APPROVED" } },
      include: {
        employee: { select: { fullName: true, code: true, embeddingVersion: true } },
        device: { select: { embeddingVersion: true } },
      },
    });
    const sample = await this.db.faceTemplate.findUnique({ where: { employeeId_embeddingVersion_templateIdx: at } });
    if (!sample) {
      return;
    }
    for (const row of others) {
      if (setFor(row.device.embeddingVersion, at.embeddingVersion) !== at.embeddingVersion) {
        continue;
      }
      await this.tell(row.deviceId, async (tx) => {
        // Left ASSIGNED, this door would ask for a face it now holds.
        const moved = await tx.deviceEnrollment.updateMany({
          where: { deviceId: row.deviceId, employeeId, state: { not: "REVOKED" } },
          data: { state: "ENROLLED", templateIdx },
        });
        const builds: Build[] = [];
        if (moved.count > 0) {
          // A new session replaces the old samples on every door, not only the capturing one.
          if (replaced) {
            builds.push((version, to) => this.dropAll(employeeId, version, to));
          }
          builds.push((version, to) => this.upsertOf(row, sample, version, to));
        }
        return { value: undefined, builds };
      });
    }
  }

  /** Write and reserve one number per message in one transaction, then publish them in order (KEHOACH 9.23). */
  private tell<T>(deviceId: string, write: (tx: Prisma.TransactionClient) => Promise<Told<T>>): Promise<T> {
    return this.atDoors([deviceId], async () => {
      const told = await this.db.$transaction(async (tx) => {
        const said = await write(tx);
        return { ...said, top: await this.reserve(tx, deviceId, said.builds.length) };
      });
      await this.deliver(deviceId, told.builds, told.top);
      return told.value;
    });
  }

  private say(deviceId: string, ...builds: Build[]): Promise<void> {
    return this.tell(deviceId, async () => ({ value: undefined, builds }));
  }

  /** Move the counter past `floor` by `count` inside the statement (KEHOACH 9.23 rule 2); answers the last number. */
  private async reserve(db: Prisma.TransactionClient, deviceId: string, count: number, floor = 0): Promise<number> {
    const [moved] = await db.$queryRaw<{ rosterVersion: number }[]>`
      UPDATE "Device" SET "rosterVersion" = GREATEST("rosterVersion", ${floor}::int) + ${count}::int, "updatedAt" = now()
       WHERE "id" = ${deviceId}
      RETURNING "rosterVersion"
    `;
    if (!moved) {
      throw new NotFoundException("DEVICE_NOT_FOUND");
    }
    return moved.rosterVersion;
  }

  // The caller holds the kiosk's lock; the run ends at top, one number per message.
  private async deliver(deviceId: string, builds: readonly Build[], top: number): Promise<void> {
    let version = top - builds.length;
    for (const build of builds) {
      version += 1;
      await this.mqtt.publishDown("enroll", deviceId, await build(version, deviceId));
    }
  }

  private async atDoors<T>(deviceIds: readonly string[], work: () => Promise<T>): Promise<T> {
    const held: (() => void)[] = [];
    try {
      for (const id of [...new Set(deviceIds)].sort()) {
        held.push(await this.lock(id));
      }
      return await work();
    } finally {
      held.reverse().forEach((release) => release());
    }
  }

  private async lock(deviceId: string): Promise<() => void> {
    const ahead = this.doors.get(deviceId) ?? Promise.resolve();
    let release = (): void => undefined;
    const mine = new Promise<void>((done) => {
      release = done;
    });
    const tail = ahead.then(() => mine);
    this.doors.set(deviceId, tail);
    await ahead;
    return () => {
      release();
      if (this.doors.get(deviceId) === tail) {
        this.doors.delete(deviceId);
      }
    };
  }

  private key(): string {
    return this.config.get("TEMPLATE_ENCRYPTION_KEY", { infer: true });
  }

  private async device(id: string): Promise<Device> {
    const found = await this.db.device.findUnique({ where: { id } });
    if (!found) {
      throw new NotFoundException("DEVICE_NOT_FOUND");
    }
    return found;
  }

  // Nothing goes down to a kiosk outside the fleet, whatever its broker session still holds (KEHOACH 7.3 step 6).
  private async inFleet(id: string): Promise<Device> {
    const found = await this.device(id);
    if (found.status !== "APPROVED") {
      throw new ConflictException("DEVICE_NOT_APPROVED");
    }
    return found;
  }

  private async employee(id: number) {
    const found = await this.db.employee.findUnique({ where: { id } });
    if (!found) {
      throw new NotFoundException("EMPLOYEE_NOT_FOUND");
    }
    return found;
  }

  private async reaches(viewer: Viewer, employeeId: number): Promise<boolean> {
    return this.scope.reaches(viewer, await this.scope.visibleEmployeeIds(viewer), employeeId);
  }
}
