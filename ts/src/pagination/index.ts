import type { Registry } from "tangine";

/** Page is a generic wrapper for offset-based paginated responses. */
export interface Page<T> {
  items: T[];
  total: number;
}

/** Cursor is a generic wrapper for cursor-based paginated responses. */
export interface Cursor<T> {
  items: T[];
  next_cursor: string;
  has_next: boolean;
}

/** Funcs lists the functions TANGDOWN documents may call from this package. The package has no rule or do functions. */
export const Funcs: Registry = {};
