/// 지역 기준(Go `RegionSpec`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct RegionSpec {
    /// 대상 지역 코드(`"KR"`, `"US"` …).
    pub region: String,
}
