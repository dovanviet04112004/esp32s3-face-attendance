import { Global, Module } from "@nestjs/common";

import { ObjectStore } from "./object-store.js";

@Global()
@Module({
  providers: [ObjectStore],
  exports: [ObjectStore],
})
export class StorageModule {}
