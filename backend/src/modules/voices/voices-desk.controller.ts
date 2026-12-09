import { Controller, Get, HttpStatus, Param, ParseIntPipe, UseGuards } from "@nestjs/common";
import { ApiBearerAuth, ApiOkResponse, ApiOperation, ApiParam, ApiTags } from "@nestjs/swagger";

import { ApiErrors } from "../../common/decorators/api-docs.decorator.js";
import { Roles } from "../../common/decorators/roles.decorator.js";
import { JwtAuthGuard } from "../../common/guards/jwt-auth.guard.js";
import { RolesGuard } from "../../common/guards/roles.guard.js";
import { Reach } from "../../common/scope/reach.js";
import { CurrentViewer, type Viewer } from "../../common/scope/viewer.js";
import { VoiceStandingView } from "./dto/voices.dto.js";
import { VoicesService, type VoiceStanding } from "./voices.service.js";

@ApiTags("voices")
@ApiBearerAuth()
@ApiErrors(HttpStatus.BAD_REQUEST, HttpStatus.UNAUTHORIZED, HttpStatus.FORBIDDEN, HttpStatus.NOT_FOUND)
@UseGuards(JwtAuthGuard, RolesGuard)
@Controller("voices/employees")
export class VoicesDeskController {
  constructor(private readonly voices: VoicesService) {}

  @Get(":employeeId")
  @Roles("ADMIN", "HR")
  @Reach("person")
  @ApiOperation({ summary: "Whether a person's spoken name is ready, on its way, or given up on" })
  @ApiOkResponse({ type: VoiceStandingView })
  @ApiParam({ name: "employeeId", description: "Employee id", example: 42 })
  standing(@CurrentViewer() viewer: Viewer, @Param("employeeId", ParseIntPipe) employeeId: number): Promise<VoiceStanding> {
    return this.voices.standing(viewer, employeeId);
  }
}
