// Replaceable clock and randomness for mfa, the stand-ins for Go's `now`
// variable and crypto/rand.Reader that the Go tests swap. Not re-exported
// from the package entry point.
import { randomBytes } from "node:crypto";

export const deps = {
  now: (): Date => new Date(),
  randomBytes: (n: number): Uint8Array => randomBytes(n),
};
