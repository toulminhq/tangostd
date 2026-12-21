from .publish_config import PublishConfig, PublishOption


def with_delay(seconds: int) -> PublishOption:
    """배달 지연을 초로 정한다(Go WithDelay)."""
    def apply(c: PublishConfig) -> None:
        c.delay = seconds
    return apply
