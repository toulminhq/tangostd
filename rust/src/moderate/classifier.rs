/// 콘텐츠 분류기(LLM, ML 모델, 키워드 등) 추상화(Go `Classifier`).
pub trait Classifier {
    /// text가 category에 속하는 점수.
    fn predict(&self, text: &str, category: &str) -> f64;
}
