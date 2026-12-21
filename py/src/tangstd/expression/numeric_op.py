from __future__ import annotations


def _numeric_op(op: str, fv: float, tv: float) -> bool:
    """tangdown eval.numericOp. 기본은 "is at least"(>=)(Go numericOp)."""
    if op == "is greater than":
        return fv > tv
    if op == "is less than":
        return fv < tv
    if op == "is at most":
        return fv <= tv
    return fv >= tv
