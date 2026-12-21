import { arg, FuncKind, specsSet, type Context, type Registry, type Specs } from "tangine";
import { tInt64, tString } from "../internal/check.js";
import { base32NoPad, goPathEscape, goValuesEncode, lowerBase32Alphabet } from "../internal/mfa-url.js";
import { deps } from "./deps.js";
import {
  backupCodeCount,
  backupHash,
  decryptSecret,
  encryptSecret,
  keyInputs,
  matchStep,
  normalizeBackupCode,
  subKey,
  totpDigits,
  totpPeriod,
} from "./totp.js";

/**
 * NewTotpSecret inputs: user-id (int64, > 0), account-name (shown in the
 * authenticator app, e.g. the email), issuer (the app name in the otpauth
 * URI), key-env and domain. It draws 20 random bytes and writes
 *
 *   secret      — base32 without padding; show it once in the response
 *   secret-enc  — "v1:" + base64(nonce || AES-256-GCM ciphertext), AAD bound to user-id; store it
 *   otpauth-uri — otpauth://totp/<issuer>:<account-name>?secret&issuer&algorithm=SHA1&digits=6&period=30
 *
 * A non-positive user-id or a missing or malformed master key throws.
 */
export function NewTotpSecret(ctx: Context, specs: Specs): void {
  const userID = arg(ctx, specs, "user-id", tInt64);
  const accountName = arg(ctx, specs, "account-name", tString);
  const issuer = arg(ctx, specs, "issuer", tString);
  const { keyEnv, domain } = keyInputs(ctx, specs);
  if (userID <= 0) throw new Error("mfa: user id required");
  const raw = deps.randomBytes(20);
  const enc = encryptSecret(keyEnv, domain, userID, raw);
  const secret = base32NoPad(raw);
  const q = goValuesEncode({
    secret,
    issuer,
    algorithm: "SHA1",
    digits: String(totpDigits),
    period: String(totpPeriod),
  });
  const uri = "otpauth://totp/" + goPathEscape(issuer + ":" + accountName) + "?" + q;
  specsSet(specs, ctx, "secret", secret);
  specsSet(specs, ctx, "secret-enc", enc);
  specsSet(specs, ctx, "otpauth-uri", uri);
}

/**
 * CheckTotp inputs: user-id (int64), secret-enc (NewTotpSecret's
 * ciphertext), code (the user's code; spaces are ignored), last-used-step
 * (int64, the last step already accepted), key-env and domain. It writes
 * failed (bool) and step (int64): a code that is not 6 digits, or matches no
 * step in now-1..now+1 above last-used-step, gives failed=true, step=0;
 * otherwise failed=false and step is the matched step, which the caller
 * claims atomically in storage. A secret that cannot be decrypted throws, not
 * a failed code.
 */
export function CheckTotp(ctx: Context, specs: Specs): void {
  const userID = arg(ctx, specs, "user-id", tInt64);
  const secretEnc = arg(ctx, specs, "secret-enc", tString);
  let code = arg(ctx, specs, "code", tString);
  const lastUsed = arg(ctx, specs, "last-used-step", tInt64);
  const { keyEnv, domain } = keyInputs(ctx, specs);
  const key = decryptSecret(keyEnv, domain, userID, secretEnc);
  code = code.trim().replaceAll(" ", "");
  let matched = -1;
  if (code.length === totpDigits && /^[0-9]*$/.test(code)) {
    const cur = Math.floor(Math.floor(deps.now().getTime() / 1000) / totpPeriod);
    matched = matchStep(key, code, cur, lastUsed);
  }
  specsSet(specs, ctx, "failed", matched < 0);
  specsSet(specs, ctx, "step", Math.max(matched, 0));
}

/**
 * GenerateBackupCodes inputs: user-id (int64), key-env and domain. It writes
 * codes (ten distinct "xxxxx-xxxxx" codes of lower-case base32, 50 bits each;
 * show them once) and hashes (the HashBackupCode hash of each code, in the
 * same order; store only these). A missing or malformed master key throws.
 */
export function GenerateBackupCodes(ctx: Context, specs: Specs): void {
  const userID = arg(ctx, specs, "user-id", tInt64);
  const { keyEnv, domain } = keyInputs(ctx, specs);
  const key = subKey(keyEnv, domain, "backup-code v1");
  const codes: string[] = [];
  const hashes: string[] = [];
  const seen = new Set<string>();
  while (codes.length < backupCodeCount) {
    const s = base32NoPad(deps.randomBytes(7), lowerBase32Alphabet).slice(0, 10);
    if (seen.has(s)) continue;
    seen.add(s);
    codes.push(s.slice(0, 5) + "-" + s.slice(5));
    hashes.push(backupHash(key, userID, s));
  }
  specsSet(specs, ctx, "codes", codes);
  specsSet(specs, ctx, "hashes", hashes);
}

/**
 * HashBackupCode inputs: user-id (int64), code (as typed; case, hyphens,
 * spaces and tabs are ignored), key-env and domain. It writes hash, the hex
 * HMAC-SHA256 of "<user-id>:<normalized code>" under the "backup-code v1"
 * sub-key — the value GenerateBackupCodes stored. A missing or malformed
 * master key throws.
 */
export function HashBackupCode(ctx: Context, specs: Specs): void {
  const userID = arg(ctx, specs, "user-id", tInt64);
  const code = arg(ctx, specs, "code", tString);
  const { keyEnv, domain } = keyInputs(ctx, specs);
  const key = subKey(keyEnv, domain, "backup-code v1");
  specsSet(specs, ctx, "hash", backupHash(key, userID, normalizeBackupCode(code)));
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  NewTotpSecret: {
    fn: NewTotpSecret,
    kind: FuncKind.Do,
    usage: `
in:
  user-id: int64
  account-name: string
  issuer: string
  key-env: string
  domain: string
out:
  secret: string
  secret-enc: string
  otpauth-uri: string
`,
  },
  CheckTotp: {
    fn: CheckTotp,
    kind: FuncKind.Do,
    usage: `
in:
  user-id: int64
  secret-enc: string
  code: string
  last-used-step: int64
  key-env: string
  domain: string
out:
  failed: bool
  step: int64
`,
  },
  GenerateBackupCodes: {
    fn: GenerateBackupCodes,
    kind: FuncKind.Do,
    usage: `
in:
  user-id: int64
  key-env: string
  domain: string
out:
  codes: "[]string"
  hashes: "[]string"
`,
  },
  HashBackupCode: {
    fn: HashBackupCode,
    kind: FuncKind.Do,
    usage: `
in:
  user-id: int64
  code: string
  key-env: string
  domain: string
out:
  hash: string
`,
  },
};
