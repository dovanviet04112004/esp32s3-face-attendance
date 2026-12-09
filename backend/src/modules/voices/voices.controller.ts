import {
  Body,
  Controller,
  HttpCode,
  HttpStatus,
  Param,
  ParseIntPipe,
  Post,
  Put,
  Query,
  Req,
  Res,
  UseGuards,
} from "@nestjs/common";
import {
  ApiBearerAuth,
  ApiBody,
  ApiConsumes,
  ApiNoContentResponse,
  ApiOkResponse,
  ApiOperation,
  ApiParam,
  ApiTags,
} from "@nestjs/swagger";
import type { Request, Response } from "express";

import { API_AUTH, ApiErrors } from "../../common/decorators/api-docs.decorator.js";
import { NotAudited } from "../../common/decorators/audited.decorator.js";
import { VoiceClaimDto, VoiceFailedDto, VoiceJobView } from "./dto/voices.dto.js";
import { VoiceWorkerGuard } from "./voice-worker.guard.js";
import { VoicesService, type VoiceJob } from "./voices.service.js";
import { VOICE_CLIP_MAX_BYTES } from "./wav.js";

export const WAV = "audio/wav";

// Read here rather than by a parser, so a body past the cap is never held whole.
async function readCapped(req: Request, cap: number): Promise<Buffer | null> {
  const parts: Buffer[] = [];
  let length = 0;
  for await (const chunk of req as AsyncIterable<Buffer>) {
    length += chunk.length;
    if (length > cap) {
      return null;
    }
    parts.push(chunk);
  }
  return Buffer.concat(parts);
}

/** The voice worker's three doors: take a name, hand its clip in, or say it could not (KEHOACH 7.8). */
@ApiTags("voices")
@ApiBearerAuth(API_AUTH.voiceWorker)
@UseGuards(VoiceWorkerGuard)
@Controller("voices")
export class VoicesController {
  constructor(private readonly voices: VoicesService) {}

  @Post("claim")
  @HttpCode(HttpStatus.OK)
  @NotAudited()
  @ApiOperation({ summary: "Take the next name to speak, or nothing when every person on a kiosk has one" })
  @ApiOkResponse({ type: VoiceJobView })
  @ApiNoContentResponse({ description: "No name is waiting" })
  @ApiErrors(HttpStatus.UNAUTHORIZED, HttpStatus.FORBIDDEN)
  async claim(@Res({ passthrough: true }) res: Response): Promise<VoiceJob | undefined> {
    const job = await this.voices.claim();
    if (!job) {
      res.status(HttpStatus.NO_CONTENT);
      return undefined;
    }
    return job;
  }

  @Put(":employeeId")
  @HttpCode(HttpStatus.NO_CONTENT)
  @NotAudited()
  @ApiOperation({ summary: "Hand in the clip of a claimed name, an audio/wav body" })
  @ApiConsumes(WAV)
  @ApiBody({ schema: { type: "string", format: "binary" }, description: "16 kHz, 16-bit, mono PCM WAV, at most 128 KiB" })
  @ApiParam({ name: "employeeId", description: "Employee id of the claim", example: 42 })
  @ApiNoContentResponse({ description: "Kept; every kiosk holding the person is asked to fetch it" })
  @ApiErrors(HttpStatus.BAD_REQUEST, HttpStatus.UNAUTHORIZED, HttpStatus.FORBIDDEN, HttpStatus.CONFLICT)
  async deliver(
    @Param("employeeId", ParseIntPipe) employeeId: number,
    @Query() claim: VoiceClaimDto,
    @Req() req: Request,
  ): Promise<void> {
    const file = await readCapped(req, VOICE_CLIP_MAX_BYTES);
    await this.voices.deliver(employeeId, claim.claimId, file ?? Buffer.alloc(0));
  }

  @Post(":employeeId/failed")
  @HttpCode(HttpStatus.NO_CONTENT)
  @NotAudited()
  @ApiOperation({ summary: "Say a claimed name could not be spoken so that it was heard back right" })
  @ApiParam({ name: "employeeId", description: "Employee id of the claim", example: 42 })
  @ApiNoContentResponse({ description: "Counted; the name is offered again until it has failed three times" })
  @ApiErrors(HttpStatus.BAD_REQUEST, HttpStatus.UNAUTHORIZED, HttpStatus.FORBIDDEN, HttpStatus.CONFLICT)
  fail(@Param("employeeId", ParseIntPipe) employeeId: number, @Body() body: VoiceFailedDto): Promise<void> {
    return this.voices.fail(employeeId, body.claimId, body.reason);
  }
}
