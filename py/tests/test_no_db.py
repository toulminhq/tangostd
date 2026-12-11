"""DB 접근 금지 규칙 시험 (Go no_db_import_test.go, no_db_contract_test.go 및
test_*_test.go 도우미 이식).

tangostd 함수는 DB에 접근하지 않고 DB를 감싼 저장소도 받지 않는다. DB는
TANGO가 부르는 yongol model의 몫이다.
"""
from __future__ import annotations

import ast
import os
import re

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "src")
PACKAGE = "tangostd"

# Go의 database/sql(일반 SQL 접근), pgx, lib/pq(Postgres 드라이버)에 대응하는 모듈.
_DB_MODULES = ["sqlite3", "sqlalchemy", "psycopg", "psycopg2", "psycopg_pool", "asyncpg", "pg8000"]


def is_db_import(module: str) -> bool:
    """module이 SQL DB 접근 모듈(또는 그 하위)인지. 이름은 점 단위로 맞춘다."""
    return any(module == p or module.startswith(p + ".") for p in _DB_MODULES)


def _package_of(path: str) -> str:
    rel = os.path.relpath(os.path.dirname(path), ROOT)
    return rel.replace(os.sep, ".")


def _resolve_relative(pkg: str, level: int, module: str | None) -> str:
    parts = pkg.split(".")
    base = parts[: len(parts) - (level - 1)] if level > 1 else parts
    return ".".join(base + ([module] if module else []))


def repo_imports() -> dict[str, list[str]]:
    """저장소 안 패키지마다 시험 아닌 .py 파일이 불러오는 모듈 목록."""
    out: dict[str, list[str]] = {}
    for dirpath, dirnames, filenames in os.walk(os.path.join(ROOT, PACKAGE)):
        dirnames[:] = [d for d in dirnames if not d.startswith((".", "_"))]
        for name in filenames:
            if not name.endswith(".py") or name.startswith("test_") or name == "conftest.py":
                continue
            p = os.path.join(dirpath, name)
            pkg = _package_of(p)
            imps = out.setdefault(pkg, [])
            with open(p, encoding="utf-8") as f:
                tree = ast.parse(f.read(), p)
            for node in ast.walk(tree):
                if isinstance(node, ast.Import):
                    imps.extend(a.name for a in node.names)
                elif isinstance(node, ast.ImportFrom):
                    if node.level:
                        imps.append(_resolve_relative(pkg, node.level, node.module))
                    elif node.module:
                        imps.append(node.module)
    return out


def _in_repo(module: str, imports: dict[str, list[str]]) -> str | None:
    """module이 저장소 안 패키지(또는 그 모듈)면 그 패키지 이름."""
    m = module
    while m:
        if m in imports:
            return m
        m = m.rpartition(".")[0]
    return None


def db_import_chain(pkg: str, imports: dict[str, list[str]], seen: set[str]) -> list[str] | None:
    """pkg에서 처음 닿는 DB 접근 모듈까지의 import 사슬. 없으면 None."""
    if pkg in seen:
        return None
    seen.add(pkg)
    for imp in imports.get(pkg, []):
        if is_db_import(imp):
            return [pkg, imp]
        inner = _in_repo(imp, imports)
        if inner is None or inner == pkg:
            continue
        chain = db_import_chain(inner, imports, seen)
        if chain is not None:
            return [pkg] + chain
    return None


def test_no_db_import():
    cases = {
        "sqlite3": True,
        "sqlalchemy.orm": True,
        "psycopg": True,
        "psycopg2.extras": True,
        "asyncpg": True,
        "pg8000.native": True,
        "psycopgx": False,
        "sqlite3x": False,
        "json": False,
    }
    for module, want in cases.items():
        assert is_db_import(module) is want, module

    imports = repo_imports()
    assert len(imports) >= 20, f"found only {len(imports)} packages; the walk is broken"
    errors = []
    for pkg in sorted(imports):
        chain = db_import_chain(pkg, imports, set())
        if chain:
            errors.append("DB access import: " + " → ".join(chain))
    assert not errors, "\n".join(errors)


def test_db_import_chain_through_repo_package():
    imports = {"tangostd.a": ["tangostd.b.x"], "tangostd.b": ["sqlite3"]}
    assert db_import_chain("tangostd.a", imports, set()) == ["tangostd.a", "tangostd.b", "sqlite3"]
    assert db_import_chain("tangostd.c", {"tangostd.c": ["json"]}, set()) is None


_DB_CONTRACT_CHECKS = [
    (re.compile(r"^\s*-?\s*query:", re.M), "SQL 포트(ports[].query)"),
    (re.compile(r"^\s*canonical_(ddl|queries):", re.M), "canonical_ddl / canonical_queries"),
    (re.compile(r"\b(create|alter|drop)\s+(table|index)\b", re.I), "DDL 문"),
    (re.compile(r"\binsert\s+into\b|\bdelete\s+from\b|\bupdate\s+\w+\s+set\b|\bselect\b.+?\bfrom\b", re.I), "SQL 쿼리 문"),
    (re.compile(r"postgres", re.I), "postgres 구현 계약"),
]


def db_contract_reasons(content: str) -> list[str] | None:
    """interface.yaml이 주입 저장소를 SQL DB로 만드는 표시마다 그 이유. 없으면 None."""
    out = [reason for rx, reason in _DB_CONTRACT_CHECKS if rx.search(content)]
    return out or None


def test_no_db_contract():
    violating = (
        'ports:\n  - name: X\n    when: manifest.cache.backend == "postgres"\n    query:\n      cardinality: one\n'
        "canonical_ddl: |\n  CREATE TABLE t (k TEXT);\ncanonical_queries: |\n  SELECT v FROM t WHERE k = @k;\n"
    )
    got = db_contract_reasons(violating)
    assert got is not None and len(got) == 5, got
    assert db_contract_reasons('version: 1\npackage: p\ndescription: "DB-free"\nports: []\n') is None

    files = []
    for dirpath, dirnames, filenames in os.walk(ROOT):
        dirnames[:] = [d for d in dirnames if not d.startswith(".")]
        files.extend(os.path.join(dirpath, n) for n in filenames if n == "interface.yaml")
    assert files, "no interface.yaml found; the walk is broken"
    errors = []
    for f in files:
        with open(f, encoding="utf-8") as fh:
            reasons = db_contract_reasons(fh.read())
        if reasons:
            errors.append(f"{f}: DB contract: {', '.join(reasons)}")
    assert not errors, "\n".join(errors)
