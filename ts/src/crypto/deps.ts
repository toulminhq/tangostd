// Replaceable randomness for crypto, the stand-in for Go's crypto/rand.Reader
// that the Go tests swap. Not re-exported from the package entry point.
import { randomBytes } from "node:crypto";

export const deps = {
  randomBytes: (n: number): Uint8Array => randomBytes(n),
};
