import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { registryCheck, newStringListSpec } from "tangine";
import { Funcs } from "../../src/expression/index.js";
import { decide } from "../../src/expression/judge.js";
import {
  compare, compareNumeric, containsEqual, containsString, inCommaList, isEmptyValue, isMember, isNil, numbers, numericOp,
} from "../../src/expression/compare.js";

describe("expression helpers", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, fileURLToPath(new URL("../../src/expression", import.meta.url)))).not.toThrow();
  });

  it("compareNumeric", () => {
    const cases: [string, unknown, unknown, boolean][] = [
      ["is at least", "x", 1, false],
      ["is at most", "NaN", 1, false],
      ["is greater than", 3, "2", true],
      ["is less than", 3.5, 2, false],
    ];
    for (const [op, l, r, want] of cases) expect(compareNumeric(op, l, r), `${op} ${l} ${r}`).toBe(want);
  });

  it("compare", () => {
    const cases: [string, string, unknown, boolean, unknown, boolean][] = [
      ["is empty: no value", "is empty", null, false, null, true],
      ["is empty: value", "is empty", "a", true, null, false],
      ["is not empty: value", "is not empty", "a", true, null, true],
      ["is not empty: no value", "is not empty", "a", false, null, false],
      ["equals: same", "equals", 2, true, "2", true],
      ["equals: nil rhs", "equals", "a", true, null, false],
      ["equals ignoring case: same", "equals ignoring case", "ABC", true, "abc", true],
      ["equals ignoring case: different", "equals ignoring case", "ABC", true, "abd", false],
      ["is in: member", "is in", "b", true, "a, b", true],
      ["is in: not member", "is in", "c", true, "a, b", false],
      ["is greater than", "is greater than", 3, true, 2, true],
      ["is less than: no value", "is less than", 1, false, 2, false],
      ["is at most", "is at most", 2, true, 2, true],
      ["is at least", "is at least", 1, true, 2, false],
      ["unknown operator", "is between", 1, true, 1, false],
    ];
    for (const [name, op, l, ok, r, want] of cases) expect(compare(op, l, ok, r), name).toBe(want);
  });

  it("containsEqual", () => {
    expect(containsEqual("2", [1, 2])).toBe(true);
    expect(containsEqual("3", [1, 2])).toBe(false);
    expect(containsEqual("1", null)).toBe(false);
    expect(containsEqual("<nil>", [null])).toBe(false);
  });

  it("containsString", () => {
    expect(containsString(["a", "b"], "b")).toBe(true);
    expect(containsString(["a", "b"], "B")).toBe(false);
    expect(containsString(null, "a")).toBe(false);
  });

  it("decide", () => {
    expect(decide("equals", "a", true, "a", true, false)).toEqual([1, { where: "value", expected: "equals a", actual: "a" }]);
    expect(decide("equals", "a", true, "b", true, false)).toEqual([-1, { where: "value", expected: "equals b", actual: "a" }]);
    expect(decide("is empty", "ignored", false, null, false, false)).toEqual([1, { where: "value", expected: "is empty", actual: null }]);
    expect(decide("is empty", "ignored", false, null, false, true)).toEqual([-1, { where: "value", expected: "is empty", actual: null }]);
  });

  it("inCommaList", () => {
    expect(inCommaList("b", "a, b ,c")).toBe(true);
    expect(inCommaList("d", "a,b,c")).toBe(false);
    expect(inCommaList("", "")).toBe(false);
    expect(inCommaList("", "a,,b")).toBe(false);
  });

  it("isEmptyValue", () => {
    const cases: [unknown, boolean][] = [
      [null, true], [undefined, true], [[], true], [["a"], false], [{}, true], [{ a: 1 }, false], ["", true], ["a", false], [0, false],
    ];
    for (const [v, want] of cases) expect(isEmptyValue(v), String(v)).toBe(want);
  });

  it("isMember", () => {
    const cases: [unknown, boolean, unknown, boolean][] = [
      ["a", false, "a", false],
      [null, true, "a", false],
      ["b", true, newStringListSpec("roles", ["a", "b"]), true],
      [2, true, ["1", "2"], true],
      ["c", true, ["a", "b"], false],
      ["2", true, [2], true],
      ["b", true, "a, b", true],
      ["c", true, "a, b", false],
    ];
    for (const [l, ok, r, want] of cases) expect(isMember(l, ok, r), `${l} ${r}`).toBe(want);
  });

  it("isNil (Go typed nils have no TS counterpart: only null/undefined)", () => {
    expect(isNil(null)).toBe(true);
    expect(isNil(undefined)).toBe(true);
    expect(isNil([])).toBe(false);
    expect(isNil(0)).toBe(false);
    expect(isNil("")).toBe(false);
  });

  it("numbers", () => {
    const cases: [unknown, unknown, number, number, boolean][] = [
      [2, "3.5", 2, 3.5, true],
      ["x", 1, 0, 0, false],
      [1, "y", 0, 0, false],
      [NaN, 1, 0, 0, false],
      [1, "NaN", 0, 0, false],
      [Infinity, 1, 0, 0, false],
      [1, "-Inf", 0, 0, false],
    ];
    for (const [l, r, fv, tv, ok] of cases) expect(numbers(l, r), `${l} ${r}`).toEqual([fv, tv, ok]);
  });

  it("numericOp", () => {
    const cases: [string, number, number, boolean][] = [
      ["is greater than", 2, 1, true], ["is greater than", 1, 1, false],
      ["is less than", 1, 2, true], ["is less than", 2, 2, false],
      ["is at most", 2, 2, true], ["is at most", 3, 2, false],
      ["is at least", 2, 2, true], ["is at least", 1, 2, false],
    ];
    for (const [op, f, t, want] of cases) expect(numericOp(op, f, t)).toBe(want);
  });
});
