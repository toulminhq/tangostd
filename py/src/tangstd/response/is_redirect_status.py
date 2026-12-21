def _is_redirect_status(s: int) -> bool:
    """s가 Location을 갖는 리다이렉트 상태인지."""
    return s in (301, 302, 303, 307, 308)
