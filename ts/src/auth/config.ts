// Package-level JWT configuration (Go: Config, Configure, currentConfig,
// jwtSecret). Not re-exported in full from the package entry point:
// currentConfig and jwtSecret are internal helpers the tests import directly.

/**
 * Config captures runtime JWT settings. Only the environment variable NAME
 * is stored; the secret value is read from process.env on every
 * issue/refresh/verify call, so secrets may be rotated without calling
 * configure again. A missing field is the Go zero value ("" or 0).
 *
 * Go's Mode and CookieAttrs are not ported: only the gin cookie helpers read
 * them, and those are framework-bound.
 */
export interface Config {
  /** Name of the environment variable holding the signing secret (e.g. "JWT_SECRET"). */
  secretEnv?: string;
  /** Lifetime of access tokens issued via IssueToken, in milliseconds. */
  accessTTL?: number;
  /** Lifetime of refresh tokens issued via RefreshToken, in milliseconds. */
  refreshTTL?: number;
}

/** ResolvedConfig is Config with every field filled (zero values for missing ones). */
export interface ResolvedConfig {
  secretEnv: string;
  accessTTL: number;
  refreshTTL: number;
}

let globalCfg: ResolvedConfig = { secretEnv: "", accessTTL: 0, refreshTTL: 0 };

/**
 * configure (Go: Configure) sets the package-level JWT configuration.
 * Intended to be called once during bootstrap; later calls overwrite earlier
 * values (last-write-wins).
 */
export function configure(cfg: Config): void {
  globalCfg = { secretEnv: cfg.secretEnv ?? "", accessTTL: cfg.accessTTL ?? 0, refreshTTL: cfg.refreshTTL ?? 0 };
}

/** currentConfig returns a snapshot (copy) of the package-level Config. */
export function currentConfig(): ResolvedConfig {
  return { ...globalCfg };
}

/**
 * minSecretLen is the shortest HS256 signing secret accepted, in bytes (RFC
 * 7518 §3.2 asks for a key at least as long as the 256-bit hash output).
 */
export const minSecretLen = 32;

/**
 * jwtSecret reads the signing secret from process.env[cfg.secretEnv] on
 * every call. An unset secretEnv, an empty secret or one shorter than
 * minSecretLen bytes (UTF-8) throws.
 */
export function jwtSecret(cfg: ResolvedConfig): string {
  if (cfg.secretEnv === "") throw new Error("auth: SecretEnv not configured");
  const secret = process.env[cfg.secretEnv] ?? "";
  if (secret === "") throw new Error(`auth: ${cfg.secretEnv} not set`);
  if (Buffer.byteLength(secret, "utf8") < minSecretLen) {
    throw new Error(`auth: ${cfg.secretEnv} must be at least ${minSecretLen} bytes`);
  }
  return secret;
}
