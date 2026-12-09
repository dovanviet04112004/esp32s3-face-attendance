import { Module } from "@nestjs/common";

import { AuthModule } from "../auth/auth.module.js";
import { DevicesModule } from "../devices/devices.module.js";
import { DeviceVoicesController } from "./device-voices.controller.js";
import { VoicesController } from "./voices.controller.js";
import { VoicesDeskController } from "./voices-desk.controller.js";
import { VoicesService } from "./voices.service.js";
import { VoiceWorkerGuard } from "./voice-worker.guard.js";

@Module({
  imports: [AuthModule, DevicesModule],
  controllers: [VoicesController, DeviceVoicesController, VoicesDeskController],
  providers: [VoicesService, VoiceWorkerGuard],
  exports: [VoicesService],
})
export class VoicesModule {}
