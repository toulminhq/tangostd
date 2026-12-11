from __future__ import annotations

from dataclasses import dataclass


@dataclass
class OwnershipMapping:
    """@ownership 주석에서 나온 리소스-테이블 매핑(Go OwnershipMapping)."""
    resource: str = ""  # "gig", "proposal"
    table: str = ""     # "gigs", "proposals"
    column: str = ""    # "client_id", "freelancer_id"
