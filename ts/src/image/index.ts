import { arg, FuncKind, specsSet, type Context, type Registry, type Specs } from "tangine";
import { tBytes } from "../internal/check.js";
import { fillPNG } from "./decode-bounded.js";

export { decodeBounded, maxPixels } from "./decode-bounded.js";

/**
 * Thumbnail reads data (image bytes: JPEG, PNG, GIF, ...) and writes data
 * as a 200x200 PNG (center crop, Lanczos). It throws when the image cannot
 * be decoded or encoded, or (413) when it is over maxPixels.
 */
export async function Thumbnail(ctx: Context, specs: Specs): Promise<void> {
  const data = arg(ctx, specs, "data", tBytes);
  specsSet(specs, ctx, "data", await fillPNG(data, 200, 200));
}

/**
 * OgImage reads data (image bytes: JPEG, PNG, GIF, ...) and writes data as
 * a 1200x630 PNG (center crop, Lanczos). It throws when the image cannot be
 * decoded or encoded, or (413) when it is over maxPixels.
 */
export async function OgImage(ctx: Context, specs: Specs): Promise<void> {
  const data = arg(ctx, specs, "data", tBytes);
  specsSet(specs, ctx, "data", await fillPNG(data, 1200, 630));
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  Thumbnail: { fn: Thumbnail, kind: FuncKind.Do, usage: `
in:
  data: "[]byte"
out:
  data: "[]byte"
` },
  OgImage: { fn: OgImage, kind: FuncKind.Do, usage: `
in:
  data: "[]byte"
out:
  data: "[]byte"
` },
};
