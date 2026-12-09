import { Controller, Get, HttpStatus, Param, ParseIntPipe, Req, StreamableFile, UseGuards } from "@nestjs/common";
import { ApiBearerAuth, ApiOkResponse, ApiOperation, ApiParam, ApiProduces, ApiTags } from "@nestjs/swagger";
import type { Request } from "express";

import { API_AUTH, ApiErrors } from "../../common/decorators/api-docs.decorator.js";
import { DeviceAuthGuard } from "../../common/guards/device-auth.guard.js";
import type { DeviceClaims } from "../auth/auth.types.js";
import { VoiceEntryView } from "./dto/voices.dto.js";
import { WAV } from "./voices.controller.js";
import { VoicesService, type VoiceEntry } from "./voices.service.js";

/** A kiosk reading the clips of its own people (KEHOACH 7.8). */
@ApiTags("voices")
@ApiBearerAuth(API_AUTH.device)
@UseGuards(DeviceAuthGuard)
@Controller("devices/me/voices")
export class DeviceVoicesController {
  constructor(private readonly voices: VoicesService) {}

  @Get()
  @ApiOperation({ summary: "Every name clip this kiosk should hold, with its hash" })
  @ApiOkResponse({ type: [VoiceEntryView] })
  @ApiErrors(HttpStatus.UNAUTHORIZED)
  list(@Req() req: Request & { user: DeviceClaims }): Promise<VoiceEntry[]> {
    return this.voices.manifest(req.user.deviceId);
  }

  @Get(":employeeId")
  @ApiOperation({ summary: "One name clip of this kiosk's list" })
  @ApiProduces(WAV)
  @ApiParam({ name: "employeeId", description: "Employee id from the list", example: 42 })
  @ApiOkResponse({ schema: { type: "string", format: "binary" } })
  @ApiErrors(HttpStatus.BAD_REQUEST, HttpStatus.UNAUTHORIZED, HttpStatus.NOT_FOUND)
  async clip(
    @Req() req: Request & { user: DeviceClaims },
    @Param("employeeId", ParseIntPipe) employeeId: number,
  ): Promise<StreamableFile> {
    const file = await this.voices.clip(req.user.deviceId, employeeId);
    return new StreamableFile(file, { type: WAV, length: file.length });
  }
}
