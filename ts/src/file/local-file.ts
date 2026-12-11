import { lstat, mkdir, readFile, realpath, rmdir, stat, unlink, writeFile } from "node:fs/promises";
import { isAbsolute, join, normalize, relative, sep } from "node:path";
import { newError } from "../errors/index.js";
import type { FileModel } from "./file-model.js";
import { isNotFound } from "./not-found.js";

/** isLocal mirrors Go filepath.IsLocal on Unix: non-empty, relative, no ".." escape. */
function isLocal(name: string): boolean {
  if (name === "" || isAbsolute(name)) return false;
  const clean = normalize(name);
  return clean !== ".." && !clean.startsWith(".." + sep);
}

/** inside reports whether p is root or below it. */
function inside(root: string, p: string): boolean {
  const rel = relative(root, p);
  return rel === "" || (!isAbsolute(rel) && rel !== ".." && !rel.startsWith(".." + sep));
}

function escapeError(name: string): Error {
  return new Error(`path escapes from parent: ${name}`);
}

/**
 * openLocalRoot checks that key names a path inside the root — a relative
 * path without ".." escapes, else a 400 ServiceError — and resolves the root
 * to its real path. With create the root directory is made first (Upload);
 * without it a missing root is an ENOENT error. It returns the real root and
 * the key in normalized OS form. Go: os.OpenRoot.
 */
export async function openLocalRoot(root: string, key: string, create: boolean): Promise<[string, string]> {
  if (!isLocal(key)) throw newError(400, "bad_request", "invalid file key");
  if (create) await mkdir(root, { recursive: true, mode: 0o755 });
  const real = await realpath(root);
  if (!(await stat(real)).isDirectory()) {
    throw Object.assign(new Error(`open ${root}: not a directory`), { code: "ENOTDIR" });
  }
  return [real, normalize(key)];
}

/**
 * resolveParent walks the directory components of name under root, following
 * symlinks only while they stay inside root (Go os.Root semantics), and
 * returns the real parent directory. With mkdirs a missing directory is made.
 */
async function resolveParent(root: string, name: string, mkdirs: boolean): Promise<string> {
  const parts = name.split(sep).filter((p) => p !== "" && p !== ".");
  parts.pop();
  let cur = root;
  for (const part of parts) {
    const p = join(cur, part);
    let st;
    try {
      st = await lstat(p);
    } catch (e) {
      if (!mkdirs || !isNotFound(e)) throw e;
      await mkdir(p, { mode: 0o755 });
      cur = p;
      continue;
    }
    if (st.isSymbolicLink()) {
      const real = await realpath(p);
      if (!inside(root, real)) throw escapeError(name);
      cur = real;
      continue;
    }
    if (!st.isDirectory()) throw Object.assign(new Error(`${p}: not a directory`), { code: "ENOTDIR" });
    cur = p;
  }
  return cur;
}

/** resolveLeaf returns the path to open for the final component, refusing a symlink that leads out of root. */
async function resolveLeaf(root: string, name: string, dir: string): Promise<string> {
  const p = join(dir, name.split(sep).pop() ?? "");
  let st;
  try {
    st = await lstat(p);
  } catch (e) {
    if (isNotFound(e)) return p;
    throw e;
  }
  if (!st.isSymbolicLink()) return p;
  const real = await realpath(p);
  if (!inside(root, real)) throw escapeError(name);
  return real;
}

/** LocalFile is a FileModel backed by the local filesystem under root. */
export class LocalFile implements FileModel {
  readonly root: string;

  constructor(root: string) {
    this.root = root;
  }

  /**
   * upload writes body to root/key, creating the root and the key's parent
   * directories. A key that is absolute or climbs out of the root ("..") is a
   * 400 error, and a symlink leading out of the root is an error too.
   */
  async upload(key: string, body: string | Uint8Array): Promise<void> {
    const [root, name] = await openLocalRoot(this.root, key, true);
    const dir = await resolveParent(root, name, true);
    await writeFile(await resolveLeaf(root, name, dir), body, { mode: 0o644 });
  }

  /**
   * download reads root/key. A key that is absolute or climbs out of the root
   * is a 400 error; a symlink leading out of the root is an error too.
   */
  async download(key: string): Promise<Uint8Array> {
    const [root, name] = await openLocalRoot(this.root, key, false);
    const dir = await resolveParent(root, name, false);
    return new Uint8Array(await readFile(await resolveLeaf(root, name, dir)));
  }

  /**
   * delete removes root/key (a file, or an empty directory; a final symlink
   * itself is removed, not followed). A file (or root) that does not exist is
   * not an error: deleting is idempotent. A key that is absolute or climbs out
   * of the root is a 400 error.
   */
  async delete(key: string): Promise<void> {
    try {
      const [root, name] = await openLocalRoot(this.root, key, false);
      const dir = await resolveParent(root, name, false);
      const p = join(dir, name.split(sep).pop() ?? "");
      const st = await lstat(p);
      if (st.isDirectory()) await rmdir(p);
      else await unlink(p);
    } catch (e) {
      if (isNotFound(e)) return;
      throw e;
    }
  }
}

/** newLocalFile creates a FileModel backed by the local filesystem. */
export function newLocalFile(root: string): FileModel {
  return new LocalFile(root);
}
