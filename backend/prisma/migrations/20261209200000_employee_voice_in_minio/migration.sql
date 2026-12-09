-- Name clips live in MinIO's voices bucket (KEHOACH 7.8): replaced by EmployeeVoice_ready_has_object,
-- which asks a READY row for the sha256 naming its object.
ALTER TABLE "EmployeeVoice" DROP CONSTRAINT "EmployeeVoice_ready_has_clip";
ALTER TABLE "EmployeeVoice" ADD CONSTRAINT "EmployeeVoice_ready_has_object"
    CHECK ("state" <> 'READY' OR ("sha256" IS NOT NULL AND "bytes" IS NOT NULL));

-- The clips held in the column go back to the worker, which speaks them again into MinIO.
UPDATE "EmployeeVoice"
   SET "state" = 'PENDING', "clip" = NULL, "sha256" = NULL, "bytes" = NULL,
       "claimId" = NULL, "claimedAt" = NULL, "attempts" = 0, "error" = NULL, "updatedAt" = now()
 WHERE "clip" IS NOT NULL;
