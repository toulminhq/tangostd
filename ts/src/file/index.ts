import { arg, FuncKind, specsSet, type Context, type Registry, type Specs } from "tangine";
import { tString } from "../internal/check.js";
import type { FileModel } from "./file-model.js";
import { wrapNotFound } from "./not-found.js";

export type { FileModel } from "./file-model.js";
export { LocalFile, newLocalFile, openLocalRoot } from "./local-file.js";
export { S3File, newS3File } from "./s3-file.js";
export { isNotFound, wrapNotFound } from "./not-found.js";

let defaultModel: FileModel | null = null;

/**
 * init sets the package-level FileModel used by the Upload, Download and
 * Delete dos. Call it once at application start; null clears it.
 */
export function init(model: FileModel | null): void {
  defaultModel = model;
}

/**
 * requireModel returns the package model set by init. Before init (or after
 * init(null)) it throws so the dos fail cleanly.
 */
export function requireModel(): FileModel {
  if (defaultModel === null) throw new Error("file: model not configured (call file.Init first)");
  return defaultModel;
}

/**
 * Upload is the file-upload do (@func upload): it stores body under key in
 * the FileModel set by init and writes key to the "key" output. A missing
 * input or a storage failure is thrown. Calling it before init throws.
 */
export async function Upload(ctx: Context, specs: Specs): Promise<void> {
  const key = arg(ctx, specs, "key", tString);
  const body = arg(ctx, specs, "body", tString);
  const model = requireModel();
  await model.upload(key, body);
  specsSet(specs, ctx, "key", key);
}

/**
 * Download is the file-download do (@func download, @error 404): it reads
 * key from the FileModel set by init and writes the content as a string to
 * the "body" output. A missing file is thrown as a 404 ServiceError (code
 * "not_found") wrapping the backend's error; any other I/O failure is thrown
 * as the backend's error. Calling it before init throws.
 */
export async function Download(ctx: Context, specs: Specs): Promise<void> {
  const key = arg(ctx, specs, "key", tString);
  const model = requireModel();
  let data: Uint8Array;
  try {
    data = await model.download(key);
  } catch (e) {
    throw wrapNotFound(e);
  }
  specsSet(specs, ctx, "body", new TextDecoder().decode(data));
}

/**
 * Delete is the file-delete do (@func delete): it removes key from the
 * FileModel set by init. A file that is already missing is success; a
 * missing input or another storage failure is thrown. Calling it before init
 * throws.
 */
export async function Delete(ctx: Context, specs: Specs): Promise<void> {
  const key = arg(ctx, specs, "key", tString);
  const model = requireModel();
  await model.delete(key);
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  Upload: { fn: Upload, kind: FuncKind.Do, usage: `
in:
  key: string
  body: string
out:
  key: string
` },
  Download: { fn: Download, kind: FuncKind.Do, usage: `
in:
  key: string
out:
  body: string
` },
  Delete: { fn: Delete, kind: FuncKind.Do, usage: `
in:
  key: string
` },
};
