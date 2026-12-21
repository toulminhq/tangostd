import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { crc32, deflateSync } from "node:zlib";
import sharp from "sharp";
import { newContext, registryCheck, InSpec, OutSpec } from "tangine";
import { ServiceError } from "../../src/errors/index.js";
import { Funcs, OgImage, Thumbnail, decodeBounded, maxPixels } from "../../src/image/index.js";

const dir = fileURLToPath(new URL("../../src/image", import.meta.url));

async function thrown(f: () => unknown): Promise<unknown> {
  try { await f(); } catch (e) { return e; }
  return undefined;
}

/** chunk encodes one PNG chunk. */
function chunk(type: string, data: Buffer): Buffer {
  const td = Buffer.concat([Buffer.from(type, "latin1"), data]);
  const len = Buffer.alloc(4);
  len.writeUInt32BE(data.length);
  const crc = Buffer.alloc(4);
  crc.writeUInt32BE(crc32(td));
  return Buffer.concat([len, td, crc]);
}

/**
 * pngHeader returns a PNG signature and a valid IHDR chunk declaring a
 * width × height 8-bit grayscale image, then an empty IDAT and IEND: the
 * shape of a decompression-bomb header. (Go's helper stops after IHDR;
 * libvips refuses to read the header of a PNG without IDAT.)
 */
function pngHeader(width: number, height: number): Uint8Array {
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8;
  return new Uint8Array(Buffer.concat([
    Buffer.from("\x89PNG\r\n\x1a\n", "latin1"), chunk("IHDR", ihdr), chunk("IDAT", deflateSync(Buffer.alloc(0))), chunk("IEND", Buffer.alloc(0)),
  ]));
}

/** blankPNG encodes a width × height image. */
async function blankPNG(width: number, height: number, channels: 1 | 4): Promise<Uint8Array> {
  const bg = channels === 1 ? { r: 0, g: 0, b: 0 } : { r: 0, g: 0, b: 0, alpha: 0 };
  let img = sharp({ create: { width, height, channels: channels === 1 ? 3 : 4, background: bg } });
  if (channels === 1) img = img.greyscale();
  return new Uint8Array(await img.png().toBuffer());
}

describe("image", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("decodeBounded", async () => {
    const bomb = pngHeader(100000, 100000);
    for (const fn of [Thumbnail, OgImage]) {
      const err = await thrown(() => fn(newContext(), [new InSpec({ name: "data", value: bomb }), new OutSpec({ name: "data", path: ["out"] })]));
      expect(err).toBeInstanceOf(ServiceError);
      expect((err as ServiceError).status).toBe(413);
    }
    expect(await thrown(() => decodeBounded(pngHeader(maxPixels / 1000 + 1, 1000)))).toBeInstanceOf(Error);
    const img = await decodeBounded(await blankPNG(300, 200, 1));
    expect((await img.metadata()).width).toBe(300);
    expect(await thrown(() => decodeBounded(new TextEncoder().encode("not an image")))).toBeInstanceOf(Error);
  });

  for (const [name, fn, w, h] of [["Thumbnail", Thumbnail, 200, 200], ["OgImage", OgImage, 1200, 630]] as const) {
    it(name, async () => {
      const ctx = newContext();
      await fn(ctx, [new InSpec({ name: "data", value: await blankPNG(40, 30, 4) }), new OutSpec({ name: "data", path: ["out"] })]);
      const out = ctx.get("out");
      expect(out).toBeInstanceOf(Uint8Array);
      const meta = await sharp(out as Uint8Array).metadata();
      expect([meta.format, meta.width, meta.height]).toEqual(["png", w, h]);
      expect(await thrown(() => fn(ctx, []))).toBeInstanceOf(Error);
      expect(await thrown(() => fn(ctx, [new InSpec({ name: "data", value: new TextEncoder().encode("not an image") })]))).toBeInstanceOf(Error);
    });
  }
});
