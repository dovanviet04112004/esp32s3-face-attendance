-- The spoken name of a person on a kiosk, made by the voice worker (KEHOACH 7.8).
CREATE TYPE "VoiceState" AS ENUM ('PENDING', 'READY', 'FAILED');

CREATE TABLE "EmployeeVoice" (
    "employeeId" INTEGER NOT NULL,
    "text" TEXT NOT NULL,
    "state" "VoiceState" NOT NULL DEFAULT 'PENDING',
    "clip" BYTEA,
    "sha256" CHAR(64),
    "bytes" INTEGER,
    "claimId" UUID,
    "claimedAt" TIMESTAMP(3),
    "attempts" INTEGER NOT NULL DEFAULT 0,
    "error" VARCHAR(200),
    "createdAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "updatedAt" TIMESTAMP(3) NOT NULL,

    CONSTRAINT "EmployeeVoice_pkey" PRIMARY KEY ("employeeId"),
    -- A READY row always carries the clip it names.
    CONSTRAINT "EmployeeVoice_ready_has_clip" CHECK ("state" <> 'READY' OR ("clip" IS NOT NULL AND "sha256" IS NOT NULL AND "bytes" IS NOT NULL))
);

CREATE INDEX "EmployeeVoice_state_claimedAt_idx" ON "EmployeeVoice"("state", "claimedAt");

ALTER TABLE "EmployeeVoice" ADD CONSTRAINT "EmployeeVoice_employeeId_fkey" FOREIGN KEY ("employeeId") REFERENCES "Employee"("id") ON DELETE CASCADE ON UPDATE CASCADE;
