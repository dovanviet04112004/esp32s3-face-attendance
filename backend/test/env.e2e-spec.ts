import assert from "node:assert/strict";
import { describe, it } from "node:test";

import { validateEnv } from "../src/config/env.schema.js";
import { ttlToMs } from "../src/modules/auth/auth.service.js";

// Spelled out rather than read from process.env: this suite never loads
// AppModule, which is what puts the dotenv file there for every other one.
const BASE: NodeJS.ProcessEnv = {
  NODE_ENV: "test",
  DATABASE_URL: "postgresql://kiosk:kiosk@localhost:5432/kiosk",
  REDIS_URL: "redis://localhost:6379",
  JWT_ACCESS_SECRET: "a".repeat(32),
  JWT_REFRESH_SECRET: "b".repeat(32),
  DEVICE_BOOTSTRAP_TOKEN: "c".repeat(16),
  JWT_DEVICE_SECRET: "d".repeat(32),
  TEMPLATE_ENCRYPTION_KEY: "e".repeat(44),
  CORS_ORIGIN: "http://localhost:3001",
  APP_PUBLIC_URL: "http://localhost:3001",
  MQTT_URL: "mqtts://localhost:8883",
  MQTT_USERNAME: "api",
  MQTT_PASSWORD: "api",
  MFA_KEY: Buffer.alloc(32, 1).toString("base64"),
  MINIO_URL: "http://localhost:9000",
  MINIO_ACCESS_KEY: "kiosk",
  MINIO_SECRET_KEY: "f".repeat(16),
};

const BROKER_API: NodeJS.ProcessEnv = {
  EMQX_API_URL: "http://emqx:18083/api/v5",
  EMQX_API_PASSWORD: "dashboard",
};

describe("environment (e2e)", () => {
  it("refuses to boot without the MinIO that holds release images and name clips", () => {
    for (const name of ["MINIO_URL", "MINIO_ACCESS_KEY", "MINIO_SECRET_KEY"]) {
      const short = { ...BASE };
      delete short[name];
      assert.throws(() => validateEnv(short), new RegExp(name));
    }
  });

  it("gives the register door room for two kiosks polling behind one address at the pace they are given", () => {
    const env = validateEnv(BASE);
    assert.ok(env.DEVICE_REGISTER_ATTEMPTS_PER_MINUTE >= 2 * Math.ceil(60 / env.DEVICE_POLL_INTERVAL_S));
  });

  it("keeps the login door wide enough for an office behind one address, and misses counted apart", () => {
    const env = validateEnv(BASE);
    assert.ok(env.LOGIN_ATTEMPTS_PER_MINUTE >= 30, "a morning of sign-ins behind one NAT would meet a 429");
    assert.ok(env.LOGIN_IP_MISSES > env.LOGIN_LOCK_AFTER, "one mistyped account would close a whole office");
  });

  it("boots without a mail host outside production", () => {
    const env = validateEnv(BASE);
    assert.equal(env.MAIL_HOST, undefined);
  });

  it("refuses to boot in production without a mail host", () => {
    assert.throws(
      () => validateEnv({ ...BASE, ...BROKER_API, NODE_ENV: "production" }),
      /MAIL_HOST/,
    );
  });

  it("boots in production once a mail host is set", () => {
    const env = validateEnv({
      ...BASE,
      ...BROKER_API,
      NODE_ENV: "production",
      MAIL_HOST: "smtp.example.com",
    });
    assert.equal(env.MAIL_HOST, "smtp.example.com");
  });

  it("reads an empty mail host as unset", () => {
    assert.throws(
      () => validateEnv({ ...BASE, ...BROKER_API, NODE_ENV: "production", MAIL_HOST: "" }),
      /MAIL_HOST/,
    );
  });

  it("refuses to boot in production without the broker api that closes revoked sessions", () => {
    const shipped = { ...BASE, NODE_ENV: "production", MAIL_HOST: "smtp.example.com" };
    assert.throws(() => validateEnv(shipped), /EMQX_API_URL[\s\S]*EMQX_API_PASSWORD/);
    assert.throws(() => validateEnv({ ...shipped, EMQX_API_URL: BROKER_API.EMQX_API_URL }), /EMQX_API_PASSWORD/);
  });

  it("boots without the broker api outside production", () => {
    const env = validateEnv(BASE);
    assert.equal(env.EMQX_API_URL, undefined);
    assert.equal(env.EMQX_API_USERNAME, "admin");
  });

  it("asks ADMIN, HR and PAYROLL for a code unless told otherwise, and nobody under test", () => {
    const shipped = { ...BASE, ...BROKER_API, NODE_ENV: "production", MAIL_HOST: "smtp.example.com" };
    assert.deepEqual(validateEnv(shipped).MFA_ROLES, ["ADMIN", "HR", "PAYROLL"]);
    assert.deepEqual(validateEnv({ ...shipped, MFA_ROLES: "" }).MFA_ROLES, ["ADMIN", "HR", "PAYROLL"]);
    assert.deepEqual(validateEnv({ ...shipped, MFA_ROLES: "ADMIN, MANAGER" }).MFA_ROLES, ["ADMIN", "MANAGER"]);
    assert.deepEqual(validateEnv(BASE).MFA_ROLES, []);
    assert.throws(() => validateEnv({ ...shipped, MFA_ROLES: "OWNER" }), /MFA_ROLES/);
  });

  it("refuses to boot with roles that ask for a code and no key to seal their secrets", () => {
    const shipped = { ...BASE, ...BROKER_API, NODE_ENV: "production", MAIL_HOST: "smtp.example.com", MFA_KEY: "" };
    assert.throws(() => validateEnv(shipped), /MFA_KEY is required/);
    assert.deepEqual(validateEnv({ ...shipped, MFA_ROLES: "none" }).MFA_ROLES, []);
    assert.throws(() => validateEnv({ ...BASE, MFA_KEY: "change-me-openssl-rand-base64-32" }), /MFA_KEY must be 32 bytes/);
  });

  it("refuses to boot when two kinds of token share one secret", () => {
    assert.throws(
      () => validateEnv({ ...BASE, JWT_REFRESH_SECRET: BASE.JWT_ACCESS_SECRET }),
      /JWT_REFRESH_SECRET must differ/,
    );
    assert.throws(
      () => validateEnv({ ...BASE, JWT_DEVICE_SECRET: BASE.JWT_REFRESH_SECRET }),
      /JWT_DEVICE_SECRET must differ/,
    );
  });

  it("refuses a token lifetime that cutting a session cannot read, and reads the one it takes", () => {
    for (const key of ["JWT_ACCESS_TTL", "JWT_REFRESH_TTL"]) {
      for (const held of ["15min", "900", "0m", "1.5h", ""]) {
        assert.throws(() => validateEnv({ ...BASE, [key]: held }), new RegExp(key), `${key}=${held} booted`);
      }
    }
    const env = validateEnv({ ...BASE, JWT_ACCESS_TTL: "20m" });
    assert.equal(ttlToMs(env.JWT_ACCESS_TTL), 20 * 60_000);
    assert.equal(ttlToMs(env.JWT_REFRESH_TTL), 7 * 86_400_000);
  });

  it("opens the api reference outside production unless told otherwise", () => {
    assert.equal(validateEnv(BASE).API_DOCS, "open");
    assert.equal(validateEnv({ ...BASE, API_DOCS: "" }).API_DOCS, "open");
    assert.equal(validateEnv({ ...BASE, API_DOCS: "off" }).API_DOCS, "off");
  });

  it("keeps the api reference behind an admin pass in production unless told otherwise", () => {
    const shipped = { ...BASE, ...BROKER_API, NODE_ENV: "production", MAIL_HOST: "smtp.example.com" };
    assert.equal(validateEnv(shipped).API_DOCS, "admin");
    assert.equal(validateEnv({ ...shipped, API_DOCS: "off" }).API_DOCS, "off");
    assert.equal(validateEnv({ ...shipped, API_DOCS: "open" }).API_DOCS, "open");
    assert.throws(() => validateEnv({ ...shipped, API_DOCS: "yes" }), /API_DOCS/);
  });

  it("keeps the broker session under svc-api, gives each test run its own, and refuses a name a kiosk logs in with", () => {
    assert.equal(validateEnv({ ...BASE, NODE_ENV: "development" }).MQTT_CLIENT_ID, "svc-api");
    assert.equal(validateEnv({ ...BASE, NODE_ENV: "development", MQTT_CLIENT_ID: "" }).MQTT_CLIENT_ID, "svc-api");
    assert.equal(validateEnv(BASE).MQTT_CLIENT_ID, undefined);
    assert.equal(validateEnv({ ...BASE, MQTT_CLIENT_ID: "svc-api-2" }).MQTT_CLIENT_ID, "svc-api-2");
    assert.throws(() => validateEnv({ ...BASE, MQTT_CLIENT_ID: "kiosk-2884859fd3c8" }), /MQTT_CLIENT_ID/);
  });

  it("names every variable it cannot do without", () => {
    const naked = validateEnv;
    assert.throws(() => naked({ NODE_ENV: "test" }), /DATABASE_URL[\s\S]*MQTT_PASSWORD/);
  });
});
