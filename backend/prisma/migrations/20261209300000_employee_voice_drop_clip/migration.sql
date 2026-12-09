-- The contract of 20261209200000_employee_voice_in_minio: clips live in MinIO and no api reads the column.
ALTER TABLE "EmployeeVoice" DROP COLUMN "clip";
