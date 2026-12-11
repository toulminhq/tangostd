// Ports of the Go root tests TestNoDBImport and TestNoDBContract: tangostd
// neither accesses a database nor takes an injected store that wraps one.
import { describe, it, expect } from "vitest";
import { readdirSync, readFileSync } from "node:fs";
import { dirname, join, relative, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";

const root = fileURLToPath(new URL("..", import.meta.url));
const srcDir = join(root, "src");

/** SQL database driver packages (the TS counterparts of database/sql, pgx, lib/pq). */
const dbPackages = ["pg", "pg-pool", "postgres", "mysql", "mysql2", "sqlite3", "better-sqlite3", "node:sqlite"];

/** isDBImport reports whether an import specifier is a SQL database access package. Prefixes match on whole path segments. */
function isDBImport(spec: string): boolean {
  return dbPackages.some((p) => spec === p || spec.startsWith(p + "/"));
}

const importRe = /(?:^|[^\w$.])(?:import|export)\s+(?:type\s+)?(?:[\w$*{}\s,]+\s+from\s+)?["']([^"']+)["']|(?:^|[^\w$.])(?:import|require)\s*\(\s*["']([^"']+)["']\s*\)/g;

function walk(dir: string, out: string[]): void {
  for (const e of readdirSync(dir, { withFileTypes: true })) {
    if (e.name.startsWith(".") || e.name.startsWith("_") || e.name === "node_modules") continue;
    const p = join(dir, e.name);
    if (e.isDirectory()) walk(p, out);
    else if (e.name.endsWith(".ts") && !e.name.endsWith(".test.ts") && !e.name.endsWith(".d.ts")) out.push(p);
  }
}

/** repoImports returns, per in-repo package (a directory under src), the imports of its non-test .ts files; relative imports become the package they point to. */
function repoImports(): Map<string, string[]> {
  const files: string[] = [];
  walk(srcDir, files);
  const out = new Map<string, string[]>();
  for (const f of files) {
    const pkg = relative(srcDir, dirname(f)).split(sep).join("/") || ".";
    const list = out.get(pkg) ?? [];
    const text = readFileSync(f, "utf8");
    for (const m of text.matchAll(importRe)) {
      const spec = m[1] ?? m[2];
      if (spec.startsWith(".")) {
        const target = relative(srcDir, dirname(resolve(dirname(f), spec))).split(sep).join("/") || ".";
        if (target !== pkg) list.push(target);
      } else {
        list.push(spec);
      }
    }
    out.set(pkg, list);
  }
  return out;
}

function dbImportChain(pkg: string, imports: Map<string, string[]>, seen: Set<string>): string[] | null {
  if (seen.has(pkg)) return null;
  seen.add(pkg);
  for (const imp of imports.get(pkg) ?? []) {
    if (isDBImport(imp)) return [pkg, imp];
    if (!imports.has(imp)) continue;
    const chain = dbImportChain(imp, imports, seen);
    if (chain) return [pkg, ...chain];
  }
  return null;
}

const dbContractChecks: [RegExp, string][] = [
  [/^\s*-?\s*query:/m, "SQL 포트(ports[].query)"],
  [/^\s*canonical_(ddl|queries):/m, "canonical_ddl / canonical_queries"],
  [/\b(create|alter|drop)\s+(table|index)\b/i, "DDL 문"],
  [/\binsert\s+into\b|\bdelete\s+from\b|\bupdate\s+\w+\s+set\b|\bselect\b.+?\bfrom\b/i, "SQL 쿼리 문"],
  [/postgres/i, "postgres 구현 계약"],
];

/** dbContractReasons returns the reason of every check content matches, in check order; null when none. */
function dbContractReasons(content: string): string[] | null {
  const out = dbContractChecks.filter(([re]) => re.test(content)).map(([, reason]) => reason);
  return out.length ? out : null;
}

function findInterfaceYaml(dir: string, out: string[]): void {
  for (const e of readdirSync(dir, { withFileTypes: true })) {
    if (e.isDirectory()) {
      if (!e.name.startsWith(".") && e.name !== "node_modules") findInterfaceYaml(join(dir, e.name), out);
    } else if (e.name === "interface.yaml") out.push(join(dir, e.name));
  }
}

describe("no DB", () => {
  it("NoDBImport", () => {
    const cases: Record<string, boolean> = {
      pg: true, "pg/lib/client": true, "pg-pool": true, postgres: true, mysql2: true, "mysql2/promise": true,
      sqlite3: true, "better-sqlite3": true, "node:sqlite": true,
      "pg-format": false, pgtype: false, "node:fs": false, toulmin: false,
    };
    for (const [p, want] of Object.entries(cases)) expect(isDBImport(p), p).toBe(want);
    const imports = repoImports();
    expect(imports.size, "the walk is broken").toBeGreaterThanOrEqual(20);
    const violations: string[] = [];
    for (const p of [...imports.keys()].sort()) {
      const chain = dbImportChain(p, imports, new Set());
      if (chain) violations.push("DB access import: " + chain.join(" → "));
    }
    expect(violations).toEqual([]);
  });

  it("NoDBContract", () => {
    const violating = "ports:\n  - name: X\n    when: manifest.cache.backend == \"postgres\"\n    query:\n      cardinality: one\n" +
      "canonical_ddl: |\n  CREATE TABLE t (k TEXT);\ncanonical_queries: |\n  SELECT v FROM t WHERE k = @k;\n";
    expect(dbContractReasons(violating)).toHaveLength(5);
    expect(dbContractReasons("version: 1\npackage: p\ndescription: \"DB-free\"\nports: []\n")).toBeNull();
    const files: string[] = [];
    findInterfaceYaml(root, files);
    expect(files.length, "no interface.yaml found; the walk is broken").toBeGreaterThan(0);
    for (const f of files) {
      expect(dbContractReasons(readFileSync(f, "utf8")), f).toBeNull();
    }
  });
});
