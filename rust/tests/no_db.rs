//! DB 접근 금지 규칙 시험(Go `no_db_import_test.go`, `no_db_contract_test.go`와
//! `test_*_test.go` 도우미 이식). tangstd 함수는 DB에 접근하지 않고 DB를 감싼 저장소도
//! 받지 않는다. DB는 TANGDOWN가 부르는 yongol model의 몫이다.

use std::collections::{BTreeMap, BTreeSet, HashSet};
use std::fs;
use std::path::{Path, PathBuf};

use regex::Regex;

const ROOT: &str = env!("CARGO_MANIFEST_DIR");

/// Go의 database/sql(일반 SQL 접근), pgx, lib/pq(Postgres 드라이버)에 대응하는 크레이트.
const DB_CRATES: &[&str] = &[
    "sqlx",
    "postgres",
    "tokio_postgres",
    "deadpool_postgres",
    "bb8_postgres",
    "r2d2_postgres",
    "diesel",
    "rusqlite",
    "libsqlite3_sys",
    "sea_orm",
    "mysql",
    "mysql_async",
    "pq_sys",
    "odbc_api",
];

/// 경로(`a::b`, Cargo 이름은 `-`를 `_`로)가 SQL DB 접근 크레이트(또는 그 아래)인지
/// (Go `isDBImport`). 이름은 `::` 단위로 맞춘다.
fn is_db_import(path: &str) -> bool {
    let path = path.replace('-', "_");
    DB_CRATES
        .iter()
        .any(|c| path == *c || path.starts_with(&format!("{c}::")))
}

/// 시험 아닌 `.rs` 파일인지(`tests.rs`, `*_test.rs`는 시험).
fn is_source(p: &Path) -> bool {
    let n = p.file_name().unwrap().to_string_lossy();
    n.ends_with(".rs") && n != "tests.rs" && !n.ends_with("_test.rs")
}

/// `src/a/b.rs` → `crate::a`, `src/x.rs` → `crate::x`, `src/lib.rs` → `crate`.
fn module_of(src: &Path, file: &Path) -> String {
    let rel = file.strip_prefix(src).unwrap();
    let mut parts: Vec<String> = rel
        .iter()
        .map(|s| s.to_string_lossy().to_string())
        .collect();
    let last = parts.pop().unwrap();
    if parts.is_empty() && last != "lib.rs" {
        parts.push(last.trim_end_matches(".rs").to_string());
    }
    if parts.is_empty() {
        "crate".into()
    } else {
        format!("crate::{}", parts[0])
    }
}

fn walk(dir: &Path, out: &mut Vec<PathBuf>) {
    for e in fs::read_dir(dir).unwrap() {
        let p = e.unwrap().path();
        let name = p.file_name().unwrap().to_string_lossy().to_string();
        if p.is_dir() {
            if !name.starts_with('.') && !name.starts_with('_') && name != "target" {
                walk(&p, out);
            }
        } else {
            out.push(p);
        }
    }
}

/// 크레이트 안 모듈마다 시험 아닌 소스가 부르는 경로의 뿌리(Go `repoImports`):
/// `use x::…`·`x::…`의 `x`, `crate::m::…`는 `crate::m`. `Cargo.toml`의 의존은 `crate`가
/// 부르는 것으로 본다.
fn repo_imports() -> BTreeMap<String, BTreeSet<String>> {
    let src = Path::new(ROOT).join("src");
    let path_root =
        Regex::new(r"(?:^|[^\w:])(?:::)?([a-z_][a-z0-9_]*)::([a-z_][a-z0-9_]*)?").unwrap();
    let extern_crate = Regex::new(r"extern\s+crate\s+([a-z_][a-z0-9_]*)").unwrap();
    let mut out: BTreeMap<String, BTreeSet<String>> = BTreeMap::new();
    let mut files = Vec::new();
    walk(&src, &mut files);
    for f in files.iter().filter(|f| is_source(f)) {
        let m = module_of(&src, f);
        let text = fs::read_to_string(f).unwrap();
        let imps = out.entry(m.clone()).or_default();
        for line in text.lines() {
            let code = line.split("//").next().unwrap();
            for c in path_root.captures_iter(code) {
                let root = &c[1];
                match root {
                    "crate" => {
                        if let Some(sub) = c.get(2) {
                            imps.insert(format!("crate::{}", sub.as_str()));
                        }
                    }
                    "self" | "super" | "std" | "core" | "alloc" => {}
                    _ => {
                        imps.insert(root.to_string());
                    }
                }
            }
            for c in extern_crate.captures_iter(code) {
                imps.insert(c[1].to_string());
            }
        }
    }
    let manifest = fs::read_to_string(Path::new(ROOT).join("Cargo.toml")).unwrap();
    let mut in_deps = false;
    for line in manifest.lines() {
        let t = line.trim();
        if t.starts_with('[') {
            in_deps =
                t == "[dependencies]" || t.starts_with("[target.") && t.ends_with(".dependencies]");
            continue;
        }
        if in_deps {
            if let Some((name, _)) = t.split_once('=') {
                out.entry("crate".into())
                    .or_default()
                    .insert(name.trim().replace('-', "_"));
            }
        }
    }
    out
}

/// pkg에서 처음 닿는 DB 접근 크레이트까지의 사슬(Go `dbImportChain`). 없으면 `None`.
fn db_import_chain(
    pkg: &str,
    imports: &BTreeMap<String, BTreeSet<String>>,
    seen: &mut HashSet<String>,
) -> Option<Vec<String>> {
    if !seen.insert(pkg.to_string()) {
        return None;
    }
    for imp in imports.get(pkg).into_iter().flatten() {
        if is_db_import(imp) {
            return Some(vec![pkg.to_string(), imp.clone()]);
        }
        if !imports.contains_key(imp) {
            continue;
        }
        if let Some(mut chain) = db_import_chain(imp, imports, seen) {
            chain.insert(0, pkg.to_string());
            return Some(chain);
        }
    }
    None
}

#[test]
fn test_no_db_import() {
    for (p, want) in [
        ("sqlx", true),
        ("sqlx::postgres", true),
        ("tokio-postgres", true),
        ("postgres::Client", true),
        ("diesel", true),
        ("rusqlite", true),
        ("sea_orm", true),
        ("postgres_types", false),
        ("sqlxx", false),
        ("serde_json", false),
    ] {
        assert_eq!(is_db_import(p), want, "is_db_import({p:?})");
    }
    let imports = repo_imports();
    assert!(
        imports.len() >= 20,
        "found only {} modules; the walk is broken",
        imports.len()
    );
    let mut errs = Vec::new();
    for p in imports.keys() {
        if let Some(chain) = db_import_chain(p, &imports, &mut HashSet::new()) {
            errs.push(format!("DB access import: {}", chain.join(" → ")));
        }
    }
    assert!(errs.is_empty(), "{}", errs.join("\n"));
}

#[test]
fn test_db_import_chain_through_repo_module() {
    let imports: BTreeMap<String, BTreeSet<String>> = [
        (
            "crate::a".to_string(),
            BTreeSet::from(["crate::b".to_string()]),
        ),
        ("crate::b".to_string(), BTreeSet::from(["sqlx".to_string()])),
    ]
    .into();
    assert_eq!(
        db_import_chain("crate::a", &imports, &mut HashSet::new()).unwrap(),
        vec!["crate::a", "crate::b", "sqlx"]
    );
    let clean: BTreeMap<String, BTreeSet<String>> = [(
        "crate::c".to_string(),
        BTreeSet::from(["serde_json".to_string()]),
    )]
    .into();
    assert!(db_import_chain("crate::c", &clean, &mut HashSet::new()).is_none());
}

/// interface.yaml이 주입 저장소를 SQL DB로 만드는 표시(Go `dbContractChecks`).
fn db_contract_reasons(content: &str) -> Vec<&'static str> {
    let checks = [
        (r"(?m)^\s*-?\s*query:", "SQL 포트(ports[].query)"),
        (
            r"(?m)^\s*canonical_(ddl|queries):",
            "canonical_ddl / canonical_queries",
        ),
        (r"(?i)\b(create|alter|drop)\s+(table|index)\b", "DDL 문"),
        (
            r"(?i)\binsert\s+into\b|\bdelete\s+from\b|\bupdate\s+\w+\s+set\b|\bselect\b.+?\bfrom\b",
            "SQL 쿼리 문",
        ),
        (r"(?i)postgres", "postgres 구현 계약"),
    ];
    checks
        .iter()
        .filter(|(re, _)| Regex::new(re).unwrap().is_match(content))
        .map(|(_, reason)| *reason)
        .collect()
}

#[test]
fn test_no_db_contract() {
    let violating = "ports:\n  - name: X\n    when: manifest.cache.backend == \"postgres\"\n    query:\n      cardinality: one\n\
        canonical_ddl: |\n  CREATE TABLE t (k TEXT);\ncanonical_queries: |\n  SELECT v FROM t WHERE k = @k;\n";
    let got = db_contract_reasons(violating);
    assert_eq!(
        got.len(),
        5,
        "detector must flag all five signs, got {got:?}"
    );
    assert!(
        db_contract_reasons("version: 1\npackage: p\ndescription: \"DB-free\"\nports: []\n")
            .is_empty()
    );

    let mut files = Vec::new();
    walk(Path::new(ROOT), &mut files);
    let files: Vec<PathBuf> = files
        .into_iter()
        .filter(|f| f.file_name().unwrap() == "interface.yaml")
        .collect();
    assert!(
        !files.is_empty(),
        "no interface.yaml found; the walk is broken"
    );
    let mut errs = Vec::new();
    for f in files {
        let reasons = db_contract_reasons(&fs::read_to_string(&f).unwrap());
        if !reasons.is_empty() {
            errs.push(format!(
                "{}: DB contract: {}",
                f.display(),
                reasons.join(", ")
            ));
        }
    }
    assert!(errs.is_empty(), "{}", errs.join("\n"));
}
