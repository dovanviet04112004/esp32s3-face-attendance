import { ApiProperty } from "@nestjs/swagger";
import { IsString, IsUUID, MaxLength } from "class-validator";

// The width of EmployeeVoice.error.
const REASON_MAX_LEN = 200;

export class VoiceJobView {
  @ApiProperty({ example: 42, description: "Employee whose name this is" })
  employeeId!: number;

  @ApiProperty({ example: "Đỗ Văn Việt", description: "The name to speak, NFC, exactly as the server holds it now" })
  text!: string;

  @ApiProperty({ format: "uuid", example: "7d1a5c3e-2f2b-4c6e-9b1e-0f4c2a9d8e11", description: "Hand it back with the clip or the failure" })
  claimId!: string;
}

export class VoiceClaimDto {
  @ApiProperty({ format: "uuid", example: "7d1a5c3e-2f2b-4c6e-9b1e-0f4c2a9d8e11", description: "From POST /voices/claim" })
  @IsUUID()
  claimId!: string;
}

/** A name the worker could not speak so that it heard it back right. */
export class VoiceFailedDto extends VoiceClaimDto {
  @ApiProperty({ example: "no take heard as the name in 4 tries", description: "Kept on the row for whoever looks" })
  @IsString()
  @MaxLength(REASON_MAX_LEN)
  reason!: string;
}

export class VoiceEntryView {
  @ApiProperty({ example: 42, description: "Employee whose name the clip speaks" })
  employeeId!: number;

  @ApiProperty({ example: "9f2c…", description: "SHA-256 of the WAV file, lowercase hex" })
  sha256!: string;

  @ApiProperty({ example: 26924, description: "Size of the WAV file in bytes" })
  bytes!: number;
}

export const VOICE_STANDINGS = ["NONE", "QUEUED", "MAKING", "READY", "FAILED"] as const;

export class VoiceStandingView {
  @ApiProperty({
    enum: VOICE_STANDINGS,
    example: "READY",
    description:
      "NONE: on no kiosk; QUEUED: waiting for the worker; MAKING: the worker holds the name now; READY: kiosks play it; FAILED: three takes were not heard as the name, which waits for a new spelling",
  })
  state!: (typeof VOICE_STANDINGS)[number];

  @ApiProperty({ type: Number, nullable: true, example: 0.82, description: "Length of the clip in seconds, READY only" })
  seconds!: number | null;

  @ApiProperty({ example: true, description: "Whether the worker asked for work in the last 30 seconds" })
  workerOn!: boolean;
}
