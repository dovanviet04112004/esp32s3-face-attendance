import { Role } from "@prisma/client";
import { z } from "zod";

const JWT_SECRETS = ["JWT_ACCESS_SECRET", "JWT_REFRESH_SECRET", "JWT_DEVICE_SECRET"] as const;
const DEFAULT_MQTT_CLIENT_ID = "svc-api";
const DEFAULT_MFA_ROLES = "ADMIN,HR,PAYROLL";
const NO_MFA_ROLES = "none";
const MFA_KEY_BYTES = 32;
// The one shape ttlToMs and jsonwebtoken read alike; a bare number is seconds to one and milliseconds to the other.
const TOKEN_TTL = /^[1-9]\d*[smhd]$/;

// The e2e suites sign the seeded accounts in hundreds of times a minute; the two-step suite opts in (KEHOACH 9.4).
function mfaRolesOf(held: string | undefined, nodeEnv: string): Role[] {
  const named = held ?? (nodeEnv === "test" ? NO_MFA_ROLES : DEFAULT_MFA_ROLES);
  return named === NO_MFA_ROLES ? [] : (named.split(",") as Role[]);
}

export const envSchema = z
  .object({
    NODE_ENV: z.enum(["development", "test", "production"]).default("development"),
    PORT: z.coerce.number().int().positive().default(3000),

    DATABASE_URL: z.string().min(1),
    REDIS_URL: z.string().min(1),

    JWT_ACCESS_SECRET: z.string().min(32),
    JWT_REFRESH_SECRET: z.string().min(32),
    JWT_ACCESS_TTL: z
      .string()
      .regex(TOKEN_TTL, "JWT_ACCESS_TTL must be a whole number and one unit of s, m, h or d, such as 15m")
      .default("15m"),
    JWT_REFRESH_TTL: z
      .string()
      .regex(TOKEN_TTL, "JWT_REFRESH_TTL must be a whole number and one unit of s, m, h or d, such as 7d")
      .default("7d"),

    DEVICE_TOKEN_TTL_DAYS: z.coerce.number().int().positive().default(90),
    DEVICE_BOOTSTRAP_TOKEN: z.string().min(16),
    DEVICE_CLAIM_ATTEMPTS: z.coerce.number().int().positive().max(20).default(5),
    DEVICE_POLL_INTERVAL_S: z.coerce.number().int().min(1).max(300).default(5),
    ENROLL_SESSION_MINUTES: z.coerce.number().int().positive().max(120).default(10),
    PUNCH_REVIEW_AFTER_DAYS: z.coerce.number().int().positive().max(90).default(7),
    JWT_DEVICE_SECRET: z.string().min(32),

    LOGIN_ATTEMPTS_PER_MINUTE: z.coerce.number().int().positive().default(30),
    SESSIONS_PER_USER: z.coerce.number().int().positive().default(10),
    DEVICE_REGISTER_ATTEMPTS_PER_MINUTE: z.coerce.number().int().positive().default(60),
    FORGOT_ATTEMPTS_PER_HOUR: z.coerce.number().int().positive().default(5),
    API_REQUESTS_PER_MINUTE: z.coerce.number().int().positive().default(600),
    HEAVY_REQUESTS_PER_MINUTE: z.coerce.number().int().positive().default(20),
    SEARCH_REQUESTS_PER_MINUTE: z.coerce.number().int().positive().default(120),
    LOGIN_LOCK_AFTER: z.coerce.number().int().min(3).max(100).default(10),
    LOGIN_LOCK_MINUTES: z.coerce.number().int().positive().max(1440).default(15),
    LOGIN_IP_MISSES: z.coerce.number().int().min(3).default(50),
    MFA_KEY: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined))
      .refine(
        (held) => held === undefined || Buffer.from(held, "base64").length === MFA_KEY_BYTES,
        "MFA_KEY must be 32 bytes in base64 (openssl rand -base64 32)",
      ),
    // Empty reads as unset, so a compose file passing an unset variable keeps the default.
    MFA_ROLES: z
      .string()
      .optional()
      .transform((held) => (held ? held.replace(/\s/g, "") : undefined))
      .refine(
        (held) => held === undefined || held === NO_MFA_ROLES || held.split(",").every((one) => one in Role),
        `MFA_ROLES must be "${NO_MFA_ROLES}" or a comma list of roles`,
      ),
    MFA_ATTEMPTS_PER_MINUTE: z.coerce.number().int().positive().default(20),
    MFA_LOCK_AFTER: z.coerce.number().int().min(3).max(20).default(5),
    MFA_LOCK_MINUTES: z.coerce.number().int().positive().max(1440).default(15),
    MFA_CHALLENGE_MINUTES: z.coerce.number().int().min(1).max(30).default(10),
    // Proxies between the client and api; 0 trusts no X-Forwarded-For (KEHOACH 4.8).
    TRUST_PROXY_HOPS: z.coerce.number().int().min(0).max(4).default(0),
    PROVISION_BATCH: z.coerce.number().int().positive().max(10000).default(2000),
    PASSWORD_SETUP_TTL_HOURS: z.coerce.number().int().positive().default(72),
    PASSWORD_RESET_TTL_MINUTES: z.coerce.number().int().positive().max(1440).default(60),
    PASSWORD_ALARM_TTL_HOURS: z.coerce.number().int().positive().max(720).default(72),
    FORGOT_PER_EMAIL_PER_HOUR: z.coerce.number().int().min(1).max(20).default(3),
    DISPUTE_ANSWER_DAYS: z.coerce.number().int().positive().default(5),
    BACKUP_STALE_HOURS: z.coerce.number().int().min(0).max(168).default(0),
    BIOMETRIC_NOTICE_VERSION: z.string().min(1).max(64).default("2026-01-v1"),
    OTA_MAX_BYTES: z.coerce.number().int().positive().default(2_883_584),
    RELEASE_DIR: z.string().min(1).default("./releases"),
    // MinIO in the stack holds release images and name clips (KEHOACH 4.8).
    MINIO_URL: z.string().url(),
    MINIO_ACCESS_KEY: z.string().min(3),
    MINIO_SECRET_KEY: z.string().min(8),
    RELEASE_LINK_HOURS: z.coerce.number().int().positive().max(168).default(24),
    OTA_BUSY_MINUTES: z.coerce.number().int().positive().max(1440).default(10),
    DEVICE_COMMAND_TTL_SECONDS: z.coerce.number().int().positive().max(3600).default(120),
    API_PUBLIC_URL: z
      .string()
      .url()
      .refine((held) => held.startsWith("https://"), "API_PUBLIC_URL must be https")
      .default("https://localhost"),
    RELEASE_PUBLISH_TOKEN: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined))
      .refine((held) => held === undefined || held.length >= 32, "RELEASE_PUBLISH_TOKEN needs 32 characters"),
    VOICE_WORKER_TOKEN: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined))
      .refine((held) => held === undefined || held.length >= 32, "VOICE_WORKER_TOKEN needs 32 characters"),

    // The server clock is UTC, so this decides every day boundary (KEHOACH 9.8).
    APP_TIMEZONE: z
      .string()
      .min(1)
      .default("Asia/Ho_Chi_Minh")
      .refine((zone) => {
        try {
          new Intl.DateTimeFormat("en", { timeZone: zone });
          return true;
        } catch {
          return false;
        }
      }, "APP_TIMEZONE must be an IANA zone name"),

    SEED_ADMIN_PASSWORD: z.string().min(8).optional(),

    TEMPLATE_ENCRYPTION_KEY: z.string().min(44),

    // Empty is how .env.example turns it off, so empty must read as unset.
    NOTIFY_WEBHOOK_URL: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined)),

    CORS_ORIGIN: z.string().min(1),
    API_DOCS: z
      .enum(["open", "admin", "off", ""])
      .optional()
      .transform((held) => (held ? held : undefined)),

    // No host is how a deployment turns payslip mail off (KEHOACH 9.11).
    MAIL_HOST: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined)),
    MAIL_PORT: z.coerce.number().int().min(1).max(65535).default(587),
    MAIL_USER: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined)),
    MAIL_PASSWORD: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined)),
    MAIL_FROM: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined)),
    APP_PUBLIC_URL: z.string().min(1),

    // No public key is how a deployment turns push off (KEHOACH 9.21.4).
    VAPID_PUBLIC_KEY: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined)),
    VAPID_PRIVATE_KEY: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined)),
    VAPID_SUBJECT: z.string().default("mailto:no-reply@example.com"),
    // Push services a subscription may point at; a leading dot allows the subdomains (KEHOACH 7.2).
    PUSH_ENDPOINT_HOSTS: z
      .string()
      .default("fcm.googleapis.com,updates.push.services.mozilla.com,.push.apple.com,.notify.windows.com")
      .transform((listed) => listed.split(",").map((one) => one.trim().toLowerCase()).filter(Boolean)),
    // A cron pattern in APP_TIMEZONE; empty turns the reconcile off (KEHOACH 9.21.4).
    NOTICE_RECONCILE_CRON: z.string().optional(),
    NOTICE_CLAIM_HOURS: z.coerce.number().int().positive().max(168).default(24),
    NOTICE_PUSH_GATHER_SECONDS: z.coerce.number().int().min(0).max(3600).default(120),
    NOTICE_KEEP_DAYS: z.coerce.number().int().min(30).max(3650).default(180),
    KIOSK_OFFLINE_ALERT_MINUTES: z.coerce.number().int().min(5).max(1440).default(60),
    KIOSK_SPOOF_BURST: z.coerce.number().int().min(2).max(1000).default(5),
    KIOSK_UNKNOWN_BURST: z.coerce.number().int().min(2).max(1000).default(20),
    KIOSK_BURST_WINDOW_MINUTES: z.coerce.number().int().min(1).max(1440).default(10),

    MQTT_URL: z.string().min(1),
    MQTT_USERNAME: z.string().min(1),
    MQTT_PASSWORD: z.string().min(1),
    MQTT_CA_CERT_PATH: z.string().optional(),
    // The id the broker keeps the api's session under; no kiosk may log in as svc- (KEHOACH 7.4).
    MQTT_CLIENT_ID: z
      .string()
      .optional()
      .transform((held) => (held ? held : undefined))
      .pipe(z.string().regex(/^svc-[A-Za-z0-9_-]{1,60}$/).optional()),
    // The broker's REST api, which closes a revoked kiosk's session (KEHOACH 7.4).
    EMQX_API_URL: z.string().url().optional(),
    EMQX_API_USERNAME: z.string().min(1).default("admin"),
    EMQX_API_PASSWORD: z.string().min(1).optional(),
  })
  // Without a host the mailer logs and drops, and the bank-change warning that
  // makes a payout change safe stops leaving the machine (KEHOACH 9.11).
  .superRefine((env, ctx) => {
    if (env.NODE_ENV === "production" && env.MAIL_HOST === undefined) {
      ctx.addIssue({
        code: "custom",
        path: ["MAIL_HOST"],
        message: "MAIL_HOST is required when NODE_ENV is production",
      });
    }
    for (const key of ["EMQX_API_URL", "EMQX_API_PASSWORD"] as const) {
      if (env.NODE_ENV === "production" && env[key] === undefined) {
        ctx.addIssue({ code: "custom", path: [key], message: `${key} is required when NODE_ENV is production` });
      }
    }
    // One secret under two kinds of token lets either pass where the other is asked for (KEHOACH 7.2).
    for (const [at, key] of JWT_SECRETS.entries()) {
      if (JWT_SECRETS.slice(0, at).some((other) => env[other] === env[key])) {
        ctx.addIssue({ code: "custom", path: [key], message: `${key} must differ from the other JWT secrets` });
      }
    }
    if (mfaRolesOf(env.MFA_ROLES, env.NODE_ENV).length > 0 && env.MFA_KEY === undefined) {
      ctx.addIssue({
        code: "custom",
        path: ["MFA_KEY"],
        message: `MFA_KEY is required while MFA_ROLES names a role; set MFA_ROLES=${NO_MFA_ROLES} to turn two-step sign-in off`,
      });
    }
  })
  .transform((env) => ({
    ...env,
    MFA_ROLES: mfaRolesOf(env.MFA_ROLES, env.NODE_ENV),
    API_DOCS: env.API_DOCS ?? (env.NODE_ENV === "production" ? "admin" : "open"),
    // Parallel e2e suites share one broker, and one shared id would pass the session between them.
    MQTT_CLIENT_ID: env.MQTT_CLIENT_ID ?? (env.NODE_ENV === "test" ? undefined : DEFAULT_MQTT_CLIENT_ID),
    // An e2e suite runs the reconcile itself; an hourly one landing mid-suite would rewrite its fixtures.
    NOTICE_RECONCILE_CRON: env.NOTICE_RECONCILE_CRON ?? (env.NODE_ENV === "test" ? "" : "0 * * * *"),
  }));

export type Env = z.infer<typeof envSchema>;

/** Read and check the environment once, at boot.
 *  The default argument is the api's only `process.env` read (KEHOACH 4.9).
 */
export function validateEnv(source: NodeJS.ProcessEnv = process.env): Env {
  const parsed = envSchema.safeParse(source);
  if (parsed.success) {
    return parsed.data;
  }
  const faults = parsed.error.issues
    .map((issue) => `  ${issue.path.join(".") || "(root)"}: ${issue.message}`)
    .join("\n");
  throw new Error(`environment is not usable:\n${faults}`);
}
