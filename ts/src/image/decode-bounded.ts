import sharp, { type Sharp } from "sharp";
import { wrap } from "../errors/index.js";

/**
 * maxPixels is the largest image (width × height) Thumbnail and OgImage
 * decode: 40 megapixels. A few kilobytes of PNG or GIF can declare a
 * 100000 × 100000 canvas, and decoding it would allocate tens of gigabytes
 * (a decompression bomb).
 */
export const maxPixels = 40_000_000;

/**
 * decodeBounded reads the image header first (sharp metadata) and refuses
 * an image over maxPixels with a 413 ServiceError before any pixel is
 * decoded; otherwise it returns a sharp pipeline over data. Data sharp
 * cannot read is an error.
 */
export async function decodeBounded(data: Uint8Array): Promise<Sharp> {
  const meta = await sharp(data, { limitInputPixels: false }).metadata();
  const w = meta.width ?? 0;
  const h = meta.height ?? 0;
  const px = w * h;
  if (px > maxPixels) {
    throw wrap(413, "payload_too_large", "image too large", new Error(`image: ${w}x${h} is ${px} pixels, over ${maxPixels}`));
  }
  return sharp(data, { limitInputPixels: maxPixels });
}

/** fillPNG center-crops data to width × height (Lanczos) and encodes it as PNG. */
export async function fillPNG(data: Uint8Array, width: number, height: number): Promise<Uint8Array> {
  const src = await decodeBounded(data);
  const out = await src.resize({ width, height, fit: "cover", position: "centre", kernel: "lanczos3" }).png().toBuffer();
  return new Uint8Array(out);
}
