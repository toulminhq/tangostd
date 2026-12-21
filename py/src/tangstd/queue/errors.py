class NotInitializedError(RuntimeError):
    """publish·publish_tx를 init·set_backend 전에 불렀다(Go ErrNotInitialized)."""

    def __init__(self) -> None:
        super().__init__("queue: not initialized, call Init first")


class UnknownBackendError(ValueError):
    """init에 지원하지 않는 백엔드 이름을 주었다(Go ErrUnknownBackend)."""


class TxUnsupportedError(RuntimeError):
    """지금 백엔드가 트랜잭션 묶음 발행을 지원하지 않는다(Go ErrTxUnsupported, memory 백엔드)."""

    def __init__(self) -> None:
        super().__init__("queue: tx-bound publish not supported by current backend")
