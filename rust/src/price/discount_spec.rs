/// 할인 기준(Go `DiscountSpec`). rate와 fixed를 함께 쓸 수 있고 min·max가 결과를 자른다.
#[derive(Debug, Clone, Default, PartialEq)]
pub struct DiscountSpec {
    /// 할인 이름(`"SAVE30"`, `"basic"`, `"blackfriday"`).
    pub name: String,
    /// 비율 할인(0.3 = 30%). 0이면 안 씀.
    pub rate: f64,
    /// 정액 할인(5000). 0이면 안 씀.
    pub fixed: f64,
    /// 최소 할인 보장. 0이면 없음.
    pub min: f64,
    /// 최대 할인 상한. 0이면 없음.
    pub max: f64,
}
