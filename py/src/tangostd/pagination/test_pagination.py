import dataclasses
import os

from tangostd.pagination import Cursor, Funcs, Page


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_page_and_cursor_fields():
    assert dataclasses.asdict(Page(items=[1], total=1)) == {"items": [1], "total": 1}
    assert dataclasses.asdict(Cursor(items=["a"], next_cursor="n", has_next=True)) == {
        "items": ["a"], "next_cursor": "n", "has_next": True}
