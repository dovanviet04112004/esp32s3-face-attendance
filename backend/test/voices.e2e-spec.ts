import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { after, before, describe, it } from "node:test";

import type { INestApplication } from "@nestjs/common";
import { Test } from "@nestjs/testing";
import request from "supertest";

// The config module validates at import, so the worker's door is opened ahead of loading the app.
const WORKER = "e2e-voice-worker-token-0123456789abcdef0123";
process.env.VOICE_WORKER_TOKEN = WORKER;
const { AppModule } = await import("../src/app.module.js");
const { configure } = await import("../src/bootstrap.js");
const { PrismaService } = await import("../src/database/prisma.service.js");
const { AuthService, deviceFingerprint } = await import("../src/modules/auth/auth.service.js");
const { seedEntityId, tokensOf } = await import("./fixtures.js");
const { BUCKET, ObjectStore } = await import("../src/common/storage/object-store.js");

const DOOR = "e2e-voice-door";
const AWAY = "e2e-voice-away";
const HELD = "E2E-VOICE-HELD";
const LOOSE = "E2E-VOICE-LOOSE";
const CLIP_HZ = 16000;

/** A clip as gen_voice.py writes it: RIFF WAVE, PCM, 16 kHz, mono, 16-bit. */
function wav(samples: number, hz = CLIP_HZ, channels = 1): Buffer {
  const data = Buffer.alloc(samples * 2 * channels, 0x11);
  const head = Buffer.alloc(44);
  head.write("RIFF", 0, "ascii");
  head.writeUInt32LE(36 + data.length, 4);
  head.write("WAVE", 8, "ascii");
  head.write("fmt ", 12, "ascii");
  head.writeUInt32LE(16, 16);
  head.writeUInt16LE(1, 20);
  head.writeUInt16LE(channels, 22);
  head.writeUInt32LE(hz, 24);
  head.writeUInt32LE(hz * 2 * channels, 28);
  head.writeUInt16LE(2 * channels, 32);
  head.writeUInt16LE(16, 34);
  head.write("data", 36, "ascii");
  head.writeUInt32LE(data.length, 40);
  return Buffer.concat([head, data]);
}

describe("spoken names (e2e)", () => {
  let app: INestApplication;
  let http: ReturnType<INestApplication["getHttpServer"]>;
  let db: InstanceType<typeof PrismaService>;
  let door = "";
  let away = "";
  let held = 0;
  let loose = 0;

  function claim(token = WORKER): request.Test {
    return request(http).post("/voices/claim").set("Authorization", `Bearer ${token}`);
  }

  function deliver(employeeId: number, claimId: string, file: Buffer): request.Test {
    return request(http)
      .put(`/voices/${employeeId}?claimId=${claimId}`)
      .set("Authorization", `Bearer ${WORKER}`)
      .set("Content-Type", "audio/wav")
      .send(file);
  }

  function asKiosk(token: string, path: string): request.Test {
    return request(http).get(path).set("Authorization", `Bearer ${token}`);
  }

  function asAdmin(): Promise<string> {
    return app
      .get(AuthService)
      .signIn("admin@kiosk.local", process.env.SEED_ADMIN_PASSWORD ?? "", {})
      .then((signed) => tokensOf(signed).accessToken);
  }

  async function issued(id: string): Promise<string> {
    const token = app.get(AuthService).signDevice({ deviceId: id });
    await db.device.create({ data: { id, status: "APPROVED", tokenHash: deviceFingerprint(token), approvedAt: new Date() } });
    return token;
  }

  async function sweep(): Promise<void> {
    await db.device.deleteMany({ where: { id: { in: [DOOR, AWAY] } } });
    await db.employee.deleteMany({ where: { code: { in: [HELD, LOOSE] } } });
  }

  // Every other person on a kiosk is given a clip first, so the claims below can only name ours.
  async function settleOthers(): Promise<void> {
    const others = await db.employee.findMany({
      where: { code: { notIn: [HELD, LOOSE] }, enrollments: { some: { state: { not: "REVOKED" } } } },
      select: { id: true, fullName: true },
    });
    const file = wav(800);
    const sha256 = createHash("sha256").update(file).digest("hex");
    for (const other of others) {
      const ready = { text: other.fullName.normalize("NFC"), state: "READY" as const, sha256, bytes: file.length };
      await db.employeeVoice.upsert({ where: { employeeId: other.id }, create: { employeeId: other.id, ...ready }, update: ready });
    }
  }

  before(async () => {
    const moduleRef = await Test.createTestingModule({ imports: [AppModule] }).compile();
    app = moduleRef.createNestApplication();
    configure(app);
    await app.init();
    http = app.getHttpServer();
    db = app.get(PrismaService);
    await sweep();
    const legalEntityId = await seedEntityId(db);
    held = (await db.employee.create({ data: { code: HELD, fullName: "Đỗ Văn Việt", legalEntityId } })).id;
    loose = (await db.employee.create({ data: { code: LOOSE, fullName: "Lê Hùng", legalEntityId } })).id;
    door = await issued(DOOR);
    away = await issued(AWAY);
    await db.deviceEnrollment.create({ data: { deviceId: DOOR, employeeId: held, state: "ASSIGNED" } });
    await settleOthers();
  });

  after(async () => {
    await sweep();
    await app.close();
  });

  it("refuses a worker without the token", async () => {
    assert.equal((await claim("wrong-token-wrong-token-wrong-token-00")).status, 401);
    assert.equal((await request(http).post("/voices/claim")).status, 401);
  });

  it("hands out only a person who is on a kiosk, then nobody while the claim stands", async () => {
    const first = await claim();
    assert.equal(first.status, 200, JSON.stringify(first.body));
    assert.equal(first.body.employeeId, held);
    assert.equal(first.body.text, "Đỗ Văn Việt");
    assert.equal((await claim()).status, 204);
    const admin = await asAdmin();
    const making = await request(http).get(`/voices/employees/${held}`).set("Authorization", `Bearer ${admin}`);
    assert.deepEqual(making.body, { state: "MAKING", seconds: null, workerOn: true }, "the desk does not see the worker at it");
    await db.employeeVoice.update({ where: { employeeId: held }, data: { claimedAt: null, claimId: null } });
    const queued = await request(http).get(`/voices/employees/${held}`).set("Authorization", `Bearer ${admin}`);
    assert.equal(queued.body.state, "QUEUED");
  });

  it("refuses a file that is not a clip the kiosk plays", async () => {
    const job = (await claim()).body;
    assert.equal((await deliver(held, job.claimId, Buffer.from("not a wav"))).status, 400);
    assert.equal((await deliver(held, job.claimId, wav(800, 22050))).status, 400);
    assert.equal((await deliver(held, job.claimId, wav(800, CLIP_HZ, 2))).status, 400);
    assert.equal((await deliver(held, job.claimId, wav(70000))).status, 400);
  });

  it("keeps the clip, lists it for the kiosk that holds the person, and serves it to that kiosk alone", async () => {
    await db.employeeVoice.update({ where: { employeeId: held }, data: { claimedAt: null } });
    const job = (await claim()).body;
    const clip = wav(12000);
    assert.equal((await deliver(held, job.claimId, clip)).status, 204);
    const listed = await asKiosk(door, "/devices/me/voices");
    assert.equal(listed.status, 200);
    const mine = listed.body.find((entry: { employeeId: number }) => entry.employeeId === held);
    assert.deepEqual(mine, { employeeId: held, sha256: createHash("sha256").update(clip).digest("hex"), bytes: clip.length });
    const fetched = await asKiosk(door, `/devices/me/voices/${held}`).buffer(true).parse((res, done) => {
      const parts: Buffer[] = [];
      res.on("data", (part: Buffer) => parts.push(part));
      res.on("end", () => done(null, Buffer.concat(parts)));
    });
    assert.equal(fetched.status, 200);
    assert.ok(Buffer.compare(fetched.body as Buffer, clip) === 0);
    assert.equal((await asKiosk(away, `/devices/me/voices/${held}`)).status, 404);
    const theirs = (await asKiosk(away, "/devices/me/voices")).body as { employeeId: number }[];
    assert.ok(!theirs.some((entry) => entry.employeeId === held));
    assert.equal((await claim()).status, 204);
    assert.ok(await app.get(ObjectStore).has(BUCKET.voices, `${held}/${mine.sha256}.wav`), "the clip is not in MinIO");
    const traced = await db.auditLog.findFirst({ where: { action: "voice.keep", subjectId: String(held) }, orderBy: { ts: "desc" } });
    assert.ok(traced, "a clip the worker token wrote left no trail");
    assert.equal(traced.actorId, null);
    const ready = await request(http).get(`/voices/employees/${held}`).set("Authorization", `Bearer ${await asAdmin()}`);
    assert.deepEqual(ready.body, { state: "READY", seconds: 0.75, workerOn: true });
    assert.equal((traced.meta as { sha256: string }).sha256, mine.sha256);
  });

  it("sends a clip lost from MinIO back to the worker", async () => {
    const kept = await db.employeeVoice.findUniqueOrThrow({ where: { employeeId: held } });
    await app.get(ObjectStore).remove(BUCKET.voices, [`${held}/${kept.sha256}.wav`]);
    assert.equal((await asKiosk(door, `/devices/me/voices/${held}`)).status, 404);
    const back = await db.employeeVoice.findUniqueOrThrow({ where: { employeeId: held } });
    assert.equal(back.state, "PENDING");
    assert.equal(back.sha256, null);
    const job = (await claim()).body;
    assert.equal(job.employeeId, held);
    assert.equal((await deliver(held, job.claimId, wav(12000))).status, 204);
  });

  it("puts a renamed person back in line and drops the old clip from every list and from MinIO", async () => {
    const old = await db.employeeVoice.findUniqueOrThrow({ where: { employeeId: held } });
    await db.employee.update({ where: { id: held }, data: { fullName: "Đỗ Văn Việt Anh" } });
    const listed = (await asKiosk(door, "/devices/me/voices")).body as { employeeId: number }[];
    assert.ok(!listed.some((entry) => entry.employeeId === held));
    const job = (await claim()).body;
    assert.equal(job.employeeId, held);
    assert.equal(job.text, "Đỗ Văn Việt Anh");
    assert.ok(!(await app.get(ObjectStore).has(BUCKET.voices, `${held}/${old.sha256}.wav`)), "the old clip stayed");
    await db.employee.update({ where: { id: held }, data: { fullName: "Đỗ Văn Việt Em" } });
    assert.equal((await deliver(held, job.claimId, wav(12000))).status, 409);
  });

  it("gives up on a name after three failures and takes it again once the name changes", async () => {
    await db.employeeVoice.update({ where: { employeeId: held }, data: { claimedAt: null } });
    for (let tries = 0; tries < 3; tries += 1) {
      const job = (await claim()).body;
      assert.equal(job.employeeId, held, `try ${tries}`);
      const failed = await request(http)
        .post(`/voices/${held}/failed`)
        .set("Authorization", `Bearer ${WORKER}`)
        .send({ claimId: job.claimId, reason: "no take heard as the name" });
      assert.equal(failed.status, 204);
    }
    assert.equal((await db.employeeVoice.findUniqueOrThrow({ where: { employeeId: held } })).state, "FAILED");
    assert.equal((await claim()).status, 204);
    const admin = await asAdmin();
    const shown = await request(http).get(`/voices/employees/${held}`).set("Authorization", `Bearer ${admin}`);
    assert.equal(shown.body.state, "FAILED", "the desk does not see the name it should respell");
    const nowhere = await request(http).get(`/voices/employees/${loose}`).set("Authorization", `Bearer ${admin}`);
    assert.equal(nowhere.body.state, "NONE");
    await db.employee.update({ where: { id: held }, data: { fullName: "Đỗ Văn Việt" } });
    assert.equal((await claim()).body.employeeId, held);
  });

  it("never offers a person who is on no kiosk", async () => {
    const offered = await db.employeeVoice.findUnique({ where: { employeeId: loose } });
    assert.equal(offered, null);
  });

  it("asks the online kiosks holding a person to sync as soon as the dashboard renames them", async () => {
    await db.device.update({ where: { id: DOOR }, data: { online: true } });
    const admin = await asAdmin();
    const renamed = await request(http)
      .patch(`/employees/${held}`)
      .set("Authorization", `Bearer ${admin}`)
      .send({ fullName: "Đỗ Văn Việt Bình" });
    assert.equal(renamed.status, 200, JSON.stringify(renamed.body));
    const asked = await db.deviceCommand.findMany({ where: { deviceId: DOOR, action: "SYNC_VOICES" } });
    assert.ok(asked.length > 0, "no SYNC_VOICES went to the kiosk");
    await db.device.update({ where: { id: DOOR }, data: { online: false } });
    await db.employee.update({ where: { id: held }, data: { fullName: "Đỗ Văn Việt" } });
  });

  it("drops the row and the clip of a person who leaves every kiosk", async () => {
    await db.employeeVoice.update({ where: { employeeId: held }, data: { claimedAt: null } });
    const job = (await claim()).body;
    const clip = wav(9000);
    assert.equal((await deliver(held, job.claimId, clip)).status, 204);
    const key = `${held}/${createHash("sha256").update(clip).digest("hex")}.wav`;
    assert.ok(await app.get(ObjectStore).has(BUCKET.voices, key));
    await db.deviceEnrollment.updateMany({ where: { employeeId: held }, data: { state: "REVOKED", revokedAt: new Date() } });
    assert.equal((await claim()).status, 204);
    assert.equal(await db.employeeVoice.findUnique({ where: { employeeId: held } }), null);
    assert.ok(!(await app.get(ObjectStore).has(BUCKET.voices, key)), "the clip of a person on no kiosk stayed");
  });
});
