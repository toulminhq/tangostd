import type { TypeCheck } from "toulmin";
import { isPlainObject } from "../internal/check.js";

/** Coupon represents a coupon that may apply to a purchase. */
export interface Coupon {
  code: string;
  minPrice: number;
}

/** Promotion represents an active or inactive promotion. */
export interface Promotion {
  name: string;
  active: boolean;
}

/** tCoupons accepts an array of objects with a numeric minPrice (Go []Coupon). */
export const tCoupons: TypeCheck<Coupon[]> = {
  name: "[]Coupon",
  is: (v): v is Coupon[] => Array.isArray(v) && v.every(c => isPlainObject(c) && typeof c.minPrice === "number"),
};

/** tPromotions accepts an array of objects with a string name and boolean active (Go []Promotion). */
export const tPromotions: TypeCheck<Promotion[]> = {
  name: "[]Promotion",
  is: (v): v is Promotion[] => Array.isArray(v) && v.every(p => isPlainObject(p) && typeof p.name === "string" && typeof p.active === "boolean"),
};
