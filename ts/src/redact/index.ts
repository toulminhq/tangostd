import type { Registry } from "tangine";

/** Redacted is the masked value written in place of a sensitive attribute value. */
export const Redacted = "[REDACTED]";

/**
 * DefaultKeys is the baseline map of sensitive attribute keys. Logger init
 * code copies this map and extends it with DDL `-- @sensitive` column names.
 *
 * Keys are all lowercase; a caller lowercases the incoming key before lookup.
 * Each key is listed in snake_case and, where TANGDOWN names it that way,
 * kebab-case (refresh-token, password-hash, secret-enc).
 *
 * Go's ReplaceAttr (a log/slog callback) is not ported.
 */
export const DefaultKeys: Record<string, boolean> = {
  password: true,
  password_hash: true,
  passwordhash: true,
  secret: true,
  token: true,
  access_token: true,
  refresh_token: true,
  api_key: true,
  apikey: true,
  ssn: true,
  credit_card: true,
  cvv: true,
  authorization: true,
  // TANGDOWN input and output names are kebab-case.
  "password-hash": true,
  "access-token": true,
  "refresh-token": true,
  "api-key": true,
  "credit-card": true,
  id_token: true,
  "id-token": true,
  client_secret: true,
  "client-secret": true,
  private_key: true,
  "private-key": true,
  secret_enc: true,
  "secret-enc": true,
  cookie: true,
  "set-cookie": true,
};

/** Funcs lists the functions TANGDOWN documents may call from this package (none). */
export const Funcs: Registry = {};
