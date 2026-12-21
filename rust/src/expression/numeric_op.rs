/// tangdown의 `eval.numericOp`(Go `numericOp`). 기본은 "is at least"(>=).
pub(super) fn numeric_op(op: &str, fv: f64, tv: f64) -> bool {
    match op {
        "is greater than" => fv > tv,
        "is less than" => fv < tv,
        "is at most" => fv <= tv,
        _ => fv >= tv,
    }
}
