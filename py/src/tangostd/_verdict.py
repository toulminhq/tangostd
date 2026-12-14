def minimum(results):
    """Combine all active warrants, retaining their traces in declaration order."""
    return (
        min((r.verdict for r in results), default=-1.0),
        [entry for r in results for entry in r.trace or ()],
    )
