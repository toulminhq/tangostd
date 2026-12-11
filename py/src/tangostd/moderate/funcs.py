from toulmin import FuncEntry, Registry

from .rules import (
    contains_hate_speech, contains_nsfw, contains_spam, has_min_posts, is_adult_channel,
    is_educational, is_news_context, is_trusted_user, is_verified_user,
)

# Funcs: TANGO 문서가 이 패키지에서 부를 수 있는 함수 목록.
# 기준 입력(classifier, min-score, min-posts)은 ClassifierSpec, TrustScoreSpec,
# MinPostsSpec으로도 받는다.
Funcs = Registry({
    "IsVerifiedUser": FuncEntry(fn=is_verified_user, usage="""
in:
  verified: bool
"""),
    "IsTrustedUser": FuncEntry(fn=is_trusted_user, usage="""
in:
  trust-score: float64
  min-score: float64
"""),
    "ContainsHateSpeech": FuncEntry(fn=contains_hate_speech, usage="""
in:
  body: string
  classifier: Classifier
"""),
    "ContainsSpam": FuncEntry(fn=contains_spam, usage="""
in:
  body: string
  classifier: Classifier
"""),
    "ContainsNSFW": FuncEntry(fn=contains_nsfw, usage="""
in:
  body: string
  classifier: Classifier
"""),
    "IsNewsContext": FuncEntry(fn=is_news_context, usage="""
in:
  channel-type: string
"""),
    "IsEducational": FuncEntry(fn=is_educational, usage="""
in:
  channel-type: string
"""),
    "IsAdultChannel": FuncEntry(fn=is_adult_channel, usage="""
in:
  age-gated: bool
"""),
    "HasMinPosts": FuncEntry(fn=has_min_posts, usage="""
in:
  post-count: int64
  min-posts: int64
"""),
})
