from __future__ import annotations

from dataclasses import dataclass
from typing import Optional, Protocol, runtime_checkable


@runtime_checkable
class Classifier(Protocol):
    """내용 분류기(LLM, ML 모델, 키워드 등, Go Classifier)."""

    def predict(self, text: str, category: str) -> float: ...


@dataclass
class Author:
    """글쓴이(Go Author)."""
    id: str = ""
    verified: bool = False
    post_count: int = 0
    trust_score: float = 0.0


@dataclass
class Channel:
    """게시 채널(Go Channel)."""
    id: str = ""
    type: str = ""
    age_gated: bool = False


@dataclass
class ClassifierSpec:
    """분류 rule이 쓸 분류기(Go ClassifierSpec)."""
    classifier: Optional[Classifier] = None

    def spec_name(self) -> str:
        return "ClassifierSpec"

    def validate(self) -> None:
        if self.classifier is None:
            raise ValueError("ClassifierSpec: Classifier must not be nil")


@dataclass
class MinPostsSpec:
    """최소 게시 수 기준(Go MinPostsSpec)."""
    min_posts: int = 0

    def spec_name(self) -> str:
        return "MinPostsSpec"

    def validate(self) -> None:
        if self.min_posts < 0:
            raise ValueError(f"MinPostsSpec: MinPosts must be non-negative, got {self.min_posts}")


@dataclass
class TrustScoreSpec:
    """최소 신뢰 점수 기준(0~1, Go TrustScoreSpec)."""
    min_score: float = 0.0

    def spec_name(self) -> str:
        return "TrustScoreSpec"

    def validate(self) -> None:
        if self.min_score < 0 or self.min_score > 1:
            raise ValueError(f"TrustScoreSpec: MinScore must be between 0 and 1, got {self.min_score:f}")
