import type { Readable } from "node:stream";

import {
  CreateBucketCommand,
  DeleteObjectsCommand,
  GetObjectCommand,
  HeadBucketCommand,
  HeadObjectCommand,
  PutObjectCommand,
  S3Client,
  S3ServiceException,
} from "@aws-sdk/client-s3";
import { Injectable } from "@nestjs/common";
import { ConfigService } from "@nestjs/config";

import type { Env } from "../../config/env.schema.js";

/** The buckets of KEHOACH 4.8, each name written once. */
export const BUCKET = { releases: "releases", voices: "voices" } as const;
export type Bucket = (typeof BUCKET)[keyof typeof BUCKET];

// MinIO ignores the region, but the signature needs one.
const REGION = "us-east-1";
const HTTP_NOT_FOUND = 404;

function missing(error: unknown): boolean {
  return error instanceof S3ServiceException && error.$metadata.httpStatusCode === HTTP_NOT_FOUND;
}

/** MinIO in the stack: the one place release images and name clips live (KEHOACH 4.8). */
@Injectable()
export class ObjectStore {
  private readonly s3: S3Client;
  private readonly made = new Map<Bucket, Promise<void>>();

  constructor(config: ConfigService<Env, true>) {
    this.s3 = new S3Client({
      endpoint: config.get("MINIO_URL", { infer: true }),
      region: REGION,
      forcePathStyle: true,
      credentials: {
        accessKeyId: config.get("MINIO_ACCESS_KEY", { infer: true }),
        secretAccessKey: config.get("MINIO_SECRET_KEY", { infer: true }),
      },
      // Checksums MinIO may not know are sent only where S3 itself demands one.
      requestChecksumCalculation: "WHEN_REQUIRED",
      responseChecksumValidation: "WHEN_REQUIRED",
    });
  }

  async put(bucket: Bucket, key: string, body: Buffer, type: string): Promise<void> {
    await this.bucket(bucket);
    await this.s3.send(
      new PutObjectCommand({ Bucket: bucket, Key: key, Body: body, ContentLength: body.length, ContentType: type }),
    );
  }

  /** The object as a stream with its length, or null when the bucket does not hold it. */
  async get(bucket: Bucket, key: string): Promise<{ body: Readable; bytes: number } | null> {
    try {
      const got = await this.s3.send(new GetObjectCommand({ Bucket: bucket, Key: key }));
      return { body: got.Body as Readable, bytes: got.ContentLength ?? 0 };
    } catch (error) {
      if (missing(error)) {
        return null;
      }
      throw error;
    }
  }

  async has(bucket: Bucket, key: string): Promise<boolean> {
    try {
      await this.s3.send(new HeadObjectCommand({ Bucket: bucket, Key: key }));
      return true;
    } catch (error) {
      if (missing(error)) {
        return false;
      }
      throw error;
    }
  }

  /** Drop objects; a key the bucket does not hold is not an error. */
  async remove(bucket: Bucket, keys: readonly string[]): Promise<void> {
    if (keys.length === 0) {
      return;
    }
    await this.s3.send(
      new DeleteObjectsCommand({ Bucket: bucket, Delete: { Objects: keys.map((Key) => ({ Key })), Quiet: true } }),
    );
  }

  // Made on first use, so a fresh MinIO needs no setup step.
  private bucket(name: Bucket): Promise<void> {
    let made = this.made.get(name);
    if (!made) {
      made = this.s3.send(new HeadBucketCommand({ Bucket: name })).then(
        () => undefined,
        async (error: unknown) => {
          if (!missing(error)) {
            throw error;
          }
          await this.s3.send(new CreateBucketCommand({ Bucket: name }));
        },
      );
      made.catch(() => this.made.delete(name));
      this.made.set(name, made);
    }
    return made;
  }
}
