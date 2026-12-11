"""moderate — 내용 검수 rule, 기준 Spec, Moderator(Go tangostd/moderate).

net/http 미들웨어 Guard와 그 부속 ExtractFunc는 옮기지 않았다.
"""
from .funcs import Funcs
from .model import (
    Action, Author, Channel, Classifier, ClassifierSpec, Content, ContentContext,
    MinPostsSpec, ReviewResult, TrustScoreSpec,
)
from .moderator import Moderator, new_moderator
from .rules import (
    contains_hate_speech, contains_nsfw, contains_spam, has_min_posts, is_adult_channel,
    is_educational, is_news_context, is_trusted_user, is_verified_user,
)

__all__ = [
    "Action", "Author", "Channel", "Classifier", "ClassifierSpec", "Content", "ContentContext",
    "Funcs", "MinPostsSpec", "Moderator", "ReviewResult", "TrustScoreSpec",
    "contains_hate_speech", "contains_nsfw", "contains_spam", "has_min_posts",
    "is_adult_channel", "is_educational", "is_news_context", "is_trusted_user",
    "is_verified_user", "new_moderator",
]
