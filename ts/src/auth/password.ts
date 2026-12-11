// bcrypt helpers on bcryptjs with Go's x/crypto/bcrypt error values.
// DummyHash and ErrNoPasswordHash are re-exported from the package entry
// point; the bcrypt errors and helpers are internal.
import bcrypt from "bcryptjs";

/**
 * DummyHash is a pre-computed bcrypt hash (cost 10) used to equalise
 * response time on the "user not found" path of login-style flows. When a
 * user lookup misses, VerifyPassword still compares the supplied password
 * against it so both branches pay the same bcrypt cost. Its plaintext is a
 * sentinel the caller never submits.
 */
export const DummyHash = "$2a$10$N9qo8uLOickgx2ZMRZoMyeIjZAgcfl7p92ldGxad68LJZdL17lhWy";

/**
 * ErrNoPasswordHash is VerifyPassword's evidence when password-hash is
 * empty (no such account, or an account without a password).
 */
export const ErrNoPasswordHash = new Error("auth: no password hash");

/** bcrypt.DefaultCost. */
export const defaultCost = 10;

export const errMismatchedHashAndPassword = new Error("crypto/bcrypt: hashedPassword is not the hash of the given password");
export const errHashTooShort = new Error("crypto/bcrypt: hashedSecret too short to be a bcrypted password");
export const errPasswordTooLong = new Error("bcrypt: password length exceeds 72 bytes");

/** generateFromPassword hashes password at defaultCost; over 72 bytes throws errPasswordTooLong. */
export function generateFromPassword(password: string): string {
  if (bcrypt.truncates(password)) throw errPasswordTooLong;
  return bcrypt.hashSync(password, defaultCost);
}

/**
 * compareHashAndPassword returns null when password matches hash, otherwise
 * the error: errHashTooShort for a hash under 59 bytes,
 * errMismatchedHashAndPassword for a mismatch, or the bcryptjs error for a
 * malformed hash.
 */
export function compareHashAndPassword(hash: string, password: string): Error | null {
  if (Buffer.byteLength(hash, "utf8") < 59) return errHashTooShort;
  try {
    return bcrypt.compareSync(password, hash) ? null : errMismatchedHashAndPassword;
  } catch (e) {
    return e instanceof Error ? e : new Error(String(e));
  }
}
