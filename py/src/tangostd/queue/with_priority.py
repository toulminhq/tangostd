from .publish_config import PublishConfig, PublishOption


def with_priority(p: str) -> PublishOption:
    """메시지 우선순위를 정한다("high", "normal", "low")(Go WithPriority)."""
    def apply(c: PublishConfig) -> None:
        c.priority = p
    return apply
