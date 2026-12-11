"""expression 시험(Go *_test.go 이식). 표는 Go 시험 표를 그대로 옮겼다.
Go의 형 있는 nil(nil 포인터·맵)은 None으로, int64(n)은 n으로, json.Number("2")는 "2"로 옮겼다."""
import math
import os

import pytest
from toulmin import CtxRef, Fact, InSpec, MapContext, Specs, new_string_list_spec

from tangostd.expression import (
    Funcs, equals, equals_ignore_case, is_at_least, is_at_most, is_empty, is_greater_than, is_in,
    is_less_than, is_not_at_least, is_not_at_most, is_not_empty, is_not_greater_than, is_not_in,
    is_not_less_than, is_not_true, is_true, not_equals, not_equals_ignore_case)
from tangostd.expression.compare import _compare
from tangostd.expression.compare_numeric import _compare_numeric
from tangostd.expression.contains_equal import _contains_equal
from tangostd.expression.contains_string import _contains_string
from tangostd.expression.decide import _decide
from tangostd.expression.format_v import _format_v
from tangostd.expression.in_comma_list import _in_comma_list
from tangostd.expression.is_empty_value import _is_empty_value
from tangostd.expression.is_member import _is_member
from tangostd.expression.is_nil import _is_nil
from tangostd.expression.judge import _judge
from tangostd.expression.numbers import _numbers
from tangostd.expression.numeric_op import _numeric_op


def S(*xs):
    return Specs(list(xs))


def I(name, v):
    return InSpec(name, value=v)


def P(name, path):
    return InSpec(name, path)


def R(path):
    return CtxRef(path)


def L(name, items):
    return new_string_list_spec(name, items)


def base_ctx():
    ctx = MapContext()
    ctx.set("score", 700)
    ctx.set("grade", "VIP")
    ctx.set("flag", True)
    ctx.set("blank", "")
    ctx.set("grades", new_string_list_spec("grades", ["VIP"]))
    return ctx


CASES_IS_EMPTY = [
    ("holds: empty string", S(I("value", "")), 1),
    ("fails: text", S(I("value", "x")), -1),
    ("holds: nil", S(I("value", None)), 1),
    ("boundary: zero is not empty", S(I("value", 0)), -1),
    ("boundary: space is not empty", S(I("value", " ")), -1),
    ("missing value", S(), 1),
    ("absent ctx path", S(P("value", ["nope"])), 1),
    ("type mismatch: false is not empty", S(I("value", False)), -1),
    ("ctx path", S(P("value", ["grade"])), -1),
    ("ctx ref absent", S(I("value", R(["nope"]))), 1),
    ("ctx ref empty", S(I("value", R(["blank"]))), 1),
]

CASES_IS_NOT_EMPTY = [
    ("holds: empty string", S(I("value", "")), -1),
    ("fails: text", S(I("value", "x")), 1),
    ("holds: nil", S(I("value", None)), -1),
    ("boundary: zero is not empty", S(I("value", 0)), 1),
    ("boundary: space is not empty", S(I("value", " ")), 1),
    ("missing value", S(), -1),
    ("absent ctx path", S(P("value", ["nope"])), -1),
    ("type mismatch: false is not empty", S(I("value", False)), 1),
    ("ctx path", S(P("value", ["grade"])), 1),
    ("ctx ref absent", S(I("value", R(["nope"]))), -1),
    ("ctx ref empty", S(I("value", R(["blank"]))), -1),
]

CASES_EQUALS = [
    ("holds", S(I("value", "VIP"), I("target", "VIP")), 1),
    ("fails", S(I("value", "VIP"), I("target", "GOLD")), -1),
    ("boundary: case sensitive", S(I("value", "vip"), I("target", "VIP")), -1),
    ("boundary: empty strings", S(I("value", ""), I("target", "")), 1),
    ("missing value", S(I("target", "VIP")), -1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", "VIP")), -1),
    ("nil equals nothing, not even a missing target", S(I("value", None)), -1),
    ("type mismatch: int64 vs string", S(I("value", 5), I("target", "5")), 1),
    ("type mismatch: bool vs string", S(I("value", True), I("target", "true")), 1),
    ("type mismatch: float vs int", S(I("value", float(5)), I("target", 5)), 1),
    ("ctx path", S(P("value", ["grade"]), I("target", "VIP")), 1),
    ("ctx ref both sides", S(I("value", R(["grade"])), I("target", R(["grade"]))), 1),
]

CASES_NOT_EQUALS = [
    ("holds", S(I("value", "VIP"), I("target", "VIP")), -1),
    ("fails", S(I("value", "VIP"), I("target", "GOLD")), 1),
    ("boundary: case sensitive", S(I("value", "vip"), I("target", "VIP")), 1),
    ("boundary: empty strings", S(I("value", ""), I("target", "")), -1),
    ("missing value", S(I("target", "VIP")), 1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", "VIP")), 1),
    ("nil equals nothing, not even a missing target", S(I("value", None)), 1),
    ("type mismatch: int64 vs string", S(I("value", 5), I("target", "5")), -1),
    ("type mismatch: bool vs string", S(I("value", True), I("target", "true")), -1),
    ("type mismatch: float vs int", S(I("value", float(5)), I("target", 5)), -1),
    ("ctx path", S(P("value", ["grade"]), I("target", "VIP")), -1),
    ("ctx ref both sides", S(I("value", R(["grade"])), I("target", R(["grade"]))), -1),
]

CASES_EQUALS_IGNORE_CASE = [
    ("same case", S(I("value", "a@b.c"), I("target", "a@b.c")), 1),
    ("different case", S(I("value", "A@B.C"), I("target", "a@b.c")), 1),
    ("unicode fold", S(I("value", "ΣΑΣ"), I("target", "σας")), 1),
    ("different text", S(I("value", "a@b.c"), I("target", "x@b.c")), -1),
    ("whitespace not trimmed", S(I("value", " a@b.c"), I("target", "a@b.c")), -1),
    ("empty strings", S(I("value", ""), I("target", "")), 1),
    ("missing value", S(I("target", "a")), -1),
    ("nil equals nothing, not even a missing target", S(I("value", None)), -1),
    ("type mismatch: bool vs string", S(I("value", True), I("target", "TRUE")), 1),
    ("ctx path", S(P("value", ["email"]), I("target", "person@gmail.com")), 1),
]

CASES_NOT_EQUALS_IGNORE_CASE = [
    ("different case is equal", S(I("value", "A@B.C"), I("target", "a@b.c")), -1),
    ("different text", S(I("value", "a@b.c"), I("target", "x@b.c")), 1),
    ("missing value", S(I("target", "a")), 1),
]

CASES_IS_IN = [
    ("holds: comma list", S(I("value", "GOLD"), I("list", "VIP, GOLD")), 1),
    ("fails: comma list", S(I("value", "SILVER"), I("list", "VIP, GOLD")), -1),
    ("boundary: comma list trims spaces", S(I("value", "GOLD"), I("list", " VIP ,  GOLD ")), 1),
    ("holds: list spec exact", S(I("value", "a,b"), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), 1),
    ("boundary: list spec does not split", S(I("value", "a"), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), -1),
    ("boundary: list spec does not trim", S(I("value", "GOLD"), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), -1),
    ("boundary: list spec case sensitive", S(I("value", "vip"), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), -1),
    ("missing value", S(I("list", "VIP")), -1),
    ("absent ctx path", S(P("value", ["nope"]), I("list", "VIP")), -1),
    ("missing list", S(I("value", "VIP")), -1),
    ("type mismatch: int64 in string list", S(I("value", 2), I("list", "1, 2, 3")), 1),
    ("ctx path", S(P("value", ["grade"]), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), 1),
    ("ctx ref list", S(I("value", "VIP"), I("list", R(["grades"]))), 1),
]

CASES_IS_NOT_IN = [
    ("holds: comma list", S(I("value", "GOLD"), I("list", "VIP, GOLD")), -1),
    ("fails: comma list", S(I("value", "SILVER"), I("list", "VIP, GOLD")), 1),
    ("boundary: comma list trims spaces", S(I("value", "GOLD"), I("list", " VIP ,  GOLD ")), -1),
    ("holds: list spec exact", S(I("value", "a,b"), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), -1),
    ("boundary: list spec does not split", S(I("value", "a"), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), 1),
    ("boundary: list spec does not trim", S(I("value", "GOLD"), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), 1),
    ("boundary: list spec case sensitive", S(I("value", "vip"), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), 1),
    ("missing value", S(I("list", "VIP")), 1),
    ("absent ctx path", S(P("value", ["nope"]), I("list", "VIP")), 1),
    ("missing list", S(I("value", "VIP")), 1),
    ("type mismatch: int64 in string list", S(I("value", 2), I("list", "1, 2, 3")), -1),
    ("ctx path", S(P("value", ["grade"]), I("list", L("grades", ["VIP", "a,b", " GOLD"]))), -1),
    ("ctx ref list", S(I("value", "VIP"), I("list", R(["grades"]))), -1),
]

CASES_IS_IN_ARRAY = [
    ("[]any holds", S(I("value", "GOLD"), I("list", ["VIP", "GOLD"])), 1),
    ("[]any fails", S(I("value", "SILVER"), I("list", ["VIP", "GOLD"])), -1),
    ("[]any int64 in string elements", S(I("value", 2), I("list", ["1", "2"])), 1),
    ("[]any string in int64 elements", S(I("value", "2"), I("list", [1, 2])), 1),
    ("[]any json.Number in int64 elements", S(I("value", "2"), I("list", [2])), 1),
    ("[]any other number", S(I("value", 3), I("list", [1, "2"])), -1),
    ("[]any element not trimmed", S(I("value", "GOLD"), I("list", [" GOLD"])), -1),
    ("[]any element not split", S(I("value", "a"), I("list", ["a,b"])), -1),
    ("[]any comma element exact", S(I("value", "a,b"), I("list", ["a,b"])), 1),
    ("[]any case sensitive", S(I("value", "gold"), I("list", ["GOLD"])), -1),
    ("[]any bool element", S(I("value", True), I("list", ["true"])), 1),
    ("[]any empty", S(I("value", "GOLD"), I("list", [])), -1),
    ("[]any nil", S(I("value", "GOLD"), I("list", None)), -1),
    ("[]any missing value", S(I("list", ["GOLD"])), -1),
    ("[]any nil value is never a member, not even of nil", S(I("value", None), I("list", [None])), -1),
    ("[]any nil value vs strings", S(I("value", None), I("list", ["", "GOLD"])), -1),
    ("[]string holds", S(I("value", "GOLD"), I("list", ["VIP", "GOLD"])), 1),
    ("[]string int64 value", S(I("value", 2), I("list", ["1", "2"])), 1),
    ("[]string fails", S(I("value", "SILVER"), I("list", ["VIP", "GOLD"])), -1),
    ("[]string not trimmed", S(I("value", "GOLD"), I("list", [" GOLD"])), -1),
    ("[]string empty", S(I("value", ""), I("list", [])), -1),
    ("ctx path value, ctx ref array", S(P("value", ["grade"]), I("list", R(["allowed"]))), 1),
    ("comma string still works", S(I("value", "GOLD"), I("list", "VIP, GOLD")), 1),
]

CASES_IS_GREATER_THAN = [
    ("holds int64", S(I("value", 701), I("target", 700)), 1),
    ("fails int64", S(I("value", 699), I("target", 700)), -1),
    ("boundary equal int64", S(I("value", 700), I("target", 700)), -1),
    ("float vs int", S(I("value", float(700.5)), I("target", 700)), 1),
    ("numeric string", S(I("value", "701"), I("target", "700")), 1),
    ("missing value", S(I("target", 700)), -1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", 700)), -1),
    ("missing target", S(I("value", 1)), -1),
    ("type mismatch: not a number", S(I("value", "abc"), I("target", 700)), -1),
    ("type mismatch: bool", S(I("value", True), I("target", 700)), -1),
    ("ctx path", S(P("value", ["score"]), I("target", 700)), -1),
    ("ctx ref", S(I("value", R(["score"])), I("target", "699")), 1),
]

CASES_IS_NOT_GREATER_THAN = [
    ("holds int64", S(I("value", 701), I("target", 700)), -1),
    ("fails int64", S(I("value", 699), I("target", 700)), 1),
    ("boundary equal int64", S(I("value", 700), I("target", 700)), 1),
    ("float vs int", S(I("value", float(700.5)), I("target", 700)), -1),
    ("numeric string", S(I("value", "701"), I("target", "700")), -1),
    ("missing value", S(I("target", 700)), 1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", 700)), 1),
    ("missing target", S(I("value", 1)), 1),
    ("type mismatch: not a number", S(I("value", "abc"), I("target", 700)), 1),
    ("type mismatch: bool", S(I("value", True), I("target", 700)), 1),
    ("ctx path", S(P("value", ["score"]), I("target", 700)), 1),
    ("ctx ref", S(I("value", R(["score"])), I("target", "699")), -1),
]

CASES_IS_LESS_THAN = [
    ("holds int64", S(I("value", 699), I("target", 700)), 1),
    ("fails int64", S(I("value", 701), I("target", 700)), -1),
    ("boundary equal int64", S(I("value", 700), I("target", 700)), -1),
    ("float vs int", S(I("value", float(700.5)), I("target", 700)), -1),
    ("numeric string", S(I("value", "699"), I("target", "700")), 1),
    ("missing value", S(I("target", 700)), -1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", 700)), -1),
    ("missing target", S(I("value", 1)), -1),
    ("type mismatch: not a number", S(I("value", "abc"), I("target", 700)), -1),
    ("type mismatch: bool", S(I("value", True), I("target", 700)), -1),
    ("ctx path", S(P("value", ["score"]), I("target", 700)), -1),
    ("ctx ref", S(I("value", R(["score"])), I("target", "701")), 1),
]

CASES_IS_NOT_LESS_THAN = [
    ("holds int64", S(I("value", 699), I("target", 700)), -1),
    ("fails int64", S(I("value", 701), I("target", 700)), 1),
    ("boundary equal int64", S(I("value", 700), I("target", 700)), 1),
    ("float vs int", S(I("value", float(700.5)), I("target", 700)), 1),
    ("numeric string", S(I("value", "699"), I("target", "700")), -1),
    ("missing value", S(I("target", 700)), 1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", 700)), 1),
    ("missing target", S(I("value", 1)), 1),
    ("type mismatch: not a number", S(I("value", "abc"), I("target", 700)), 1),
    ("type mismatch: bool", S(I("value", True), I("target", 700)), 1),
    ("ctx path", S(P("value", ["score"]), I("target", 700)), 1),
    ("ctx ref", S(I("value", R(["score"])), I("target", "701")), -1),
]

CASES_IS_AT_LEAST = [
    ("holds int64", S(I("value", 701), I("target", 700)), 1),
    ("fails int64", S(I("value", 699), I("target", 700)), -1),
    ("boundary equal int64", S(I("value", 700), I("target", 700)), 1),
    ("float vs int", S(I("value", float(700.5)), I("target", 700)), 1),
    ("numeric string", S(I("value", "701"), I("target", "700")), 1),
    ("missing value", S(I("target", 700)), -1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", 700)), -1),
    ("missing target", S(I("value", 1)), -1),
    ("type mismatch: not a number", S(I("value", "abc"), I("target", 700)), -1),
    ("type mismatch: bool", S(I("value", True), I("target", 700)), -1),
    ("ctx path", S(P("value", ["score"]), I("target", 700)), 1),
    ("ctx ref", S(I("value", R(["score"])), I("target", "699")), 1),
]

CASES_IS_NOT_AT_LEAST = [
    ("holds int64", S(I("value", 701), I("target", 700)), -1),
    ("fails int64", S(I("value", 699), I("target", 700)), 1),
    ("boundary equal int64", S(I("value", 700), I("target", 700)), -1),
    ("float vs int", S(I("value", float(700.5)), I("target", 700)), -1),
    ("numeric string", S(I("value", "701"), I("target", "700")), -1),
    ("missing value", S(I("target", 700)), 1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", 700)), 1),
    ("missing target", S(I("value", 1)), 1),
    ("type mismatch: not a number", S(I("value", "abc"), I("target", 700)), 1),
    ("type mismatch: bool", S(I("value", True), I("target", 700)), 1),
    ("ctx path", S(P("value", ["score"]), I("target", 700)), -1),
    ("ctx ref", S(I("value", R(["score"])), I("target", "699")), -1),
]

CASES_IS_AT_MOST = [
    ("holds int64", S(I("value", 699), I("target", 700)), 1),
    ("fails int64", S(I("value", 701), I("target", 700)), -1),
    ("boundary equal int64", S(I("value", 700), I("target", 700)), 1),
    ("float vs int", S(I("value", float(700.5)), I("target", 700)), -1),
    ("numeric string", S(I("value", "699"), I("target", "700")), 1),
    ("missing value", S(I("target", 700)), -1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", 700)), -1),
    ("missing target", S(I("value", 1)), -1),
    ("type mismatch: not a number", S(I("value", "abc"), I("target", 700)), -1),
    ("type mismatch: bool", S(I("value", True), I("target", 700)), -1),
    ("ctx path", S(P("value", ["score"]), I("target", 700)), 1),
    ("ctx ref", S(I("value", R(["score"])), I("target", "701")), 1),
]

CASES_IS_NOT_AT_MOST = [
    ("holds int64", S(I("value", 699), I("target", 700)), -1),
    ("fails int64", S(I("value", 701), I("target", 700)), 1),
    ("boundary equal int64", S(I("value", 700), I("target", 700)), -1),
    ("float vs int", S(I("value", float(700.5)), I("target", 700)), 1),
    ("numeric string", S(I("value", "699"), I("target", "700")), -1),
    ("missing value", S(I("target", 700)), 1),
    ("absent ctx path", S(P("value", ["nope"]), I("target", 700)), 1),
    ("missing target", S(I("value", 1)), 1),
    ("type mismatch: not a number", S(I("value", "abc"), I("target", 700)), 1),
    ("type mismatch: bool", S(I("value", True), I("target", 700)), 1),
    ("ctx path", S(P("value", ["score"]), I("target", 700)), -1),
    ("ctx ref", S(I("value", R(["score"])), I("target", "701")), -1),
]

CASES_IS_TRUE = [
    ("holds: bool", S(I("value", True)), 1),
    ("fails: bool", S(I("value", False)), -1),
    ("holds: string true", S(I("value", "true")), 1),
    ("boundary: case sensitive", S(I("value", "True")), -1),
    ("missing value", S(), -1),
    ("absent ctx path", S(P("value", ["nope"])), -1),
    ("type mismatch: int64 1", S(I("value", 1)), -1),
    ("ctx path", S(P("value", ["flag"])), 1),
    ("ctx ref", S(I("value", R(["flag"]))), 1),
    ("absent ctx ref", S(I("value", R(["nope"]))), -1),
]

CASES_IS_NOT_TRUE = [
    ("holds: bool", S(I("value", True)), -1),
    ("fails: bool", S(I("value", False)), 1),
    ("holds: string true", S(I("value", "true")), -1),
    ("boundary: case sensitive", S(I("value", "True")), 1),
    ("missing value", S(), 1),
    ("absent ctx path", S(P("value", ["nope"])), 1),
    ("type mismatch: int64 1", S(I("value", 1)), 1),
    ("ctx path", S(P("value", ["flag"])), -1),
    ("ctx ref", S(I("value", R(["flag"]))), -1),
    ("absent ctx ref", S(I("value", R(["nope"]))), 1),
]

CASES_NIL_SPOOF = [
    ("Equals: both nil", equals, S(I("value", None), I("target", None)), -1),
    ("Equals: missing owner vs missing user", equals, S(P("value", ["owner"]), P("target", ["user"])), -1),
    ("Equals: \"<nil>\" vs nil target", equals, S(I("value", "<nil>"), I("target", None)), -1),
    ("Equals: \"<nil>\" vs typed nil", equals, S(I("value", "<nil>"), I("target", None)), -1),
    ("Equals: typed nil vs typed nil", equals, S(I("value", None), I("target", None)), -1),
    ("Equals: normal values", equals, S(I("value", 7), I("target", "7")), 1),
    ("Equals: pointer to value", equals, S(I("value", 1), I("target", 1)), 1),
    ("EqualsIgnoreCase: \"<NIL>\" vs nil", equals_ignore_case, S(I("value", "<NIL>"), I("target", None)), -1),
    ("EqualsIgnoreCase: normal", equals_ignore_case, S(I("value", "A@X.test"), I("target", "a@x.TEST")), 1),
    ("NotEquals: \"<nil>\" vs nil", not_equals, S(I("value", "<nil>"), I("target", None)), 1),
    ("IsNotEmpty: typed nil pointer", is_not_empty, S(I("value", None)), -1),
    ("IsNotEmpty: nil map", is_not_empty, S(I("value", None)), -1),
    ("IsNotEmpty: empty slice", is_not_empty, S(I("value", [])), -1),
    ("IsNotEmpty: empty map", is_not_empty, S(I("value", {})), -1),
    ("IsNotEmpty: slice with element", is_not_empty, S(I("value", ["admin"])), 1),
    ("IsNotEmpty: zero number", is_not_empty, S(I("value", 0)), 1),
    ("IsEmpty: typed nil pointer", is_empty, S(I("value", None)), 1),
    ("IsEmpty: empty slice", is_empty, S(I("value", [])), 1),
    ("IsIn: typed nil in \"<nil>\"", is_in, S(I("value", None), I("list", "<nil>")), -1),
    ("IsIn: empty value in empty list", is_in, S(I("value", ""), I("list", "")), -1),
    ("IsIn: empty value in list with empty item", is_in, S(I("value", ""), I("list", "a, ,b")), -1),
    ("IsIn: normal member", is_in, S(I("value", "b"), I("list", "a, ,b")), 1),
]

CASES_NON_FINITE = [
    ("IsGreaterThan: \"Inf\" > limit", is_greater_than, S(I("value", "Inf"), I("target", 100)), -1),
    ("IsGreaterThan: \"infinity\" > limit", is_greater_than, S(I("value", "infinity"), I("target", 100)), -1),
    ("IsLessThan: \"-Inf\" < limit", is_less_than, S(I("value", "-Inf"), I("target", 100)), -1),
    ("IsAtMost: float NaN", is_at_most, S(I("value", math.nan), I("target", 100)), -1),
    ("IsAtLeast: target +Inf", is_at_least, S(I("value", 1), I("target", math.inf)), -1),
    ("IsGreaterThan: finite holds", is_greater_than, S(I("value", "101"), I("target", 100)), 1),
    ("IsAtMost: finite holds", is_at_most, S(I("value", 99.5), I("target", 100)), 1),
]

CASES_COMPARE = [
    ("is empty: no value", "is empty", None, False, None, True),
    ("is empty: value", "is empty", "a", True, None, False),
    ("is not empty: value", "is not empty", "a", True, None, True),
    ("is not empty: no value", "is not empty", "a", False, None, False),
    ("equals: same", "equals", 2, True, "2", True),
    ("equals: nil rhs", "equals", "a", True, None, False),
    ("equals ignoring case: same", "equals ignoring case", "ABC", True, "abc", True),
    ("equals ignoring case: different", "equals ignoring case", "ABC", True, "abd", False),
    ("is in: member", "is in", "b", True, "a, b", True),
    ("is in: not member", "is in", "c", True, "a, b", False),
    ("is greater than", "is greater than", 3, True, 2, True),
    ("is less than: no value", "is less than", 1, False, 2, False),
    ("is at most", "is at most", 2, True, 2, True),
    ("is at least", "is at least", 1, True, 2, False),
    ("unknown operator", "is between", 1, True, 1, False),
]


CASES_JUDGE = [
    ("rhs equals", S(I("value", "a"), I("target", "a")), "equals", "target", False, 1),
    ("rhs missing", S(I("value", "a")), "equals", "target", False, -1),
    ("no rhs, missing value", None, "is empty", "", False, 1),
    ("no rhs, negated", S(I("value", "a")), "is empty", "", True, 1),
]

CASES_IS_EMPTY_VALUE = [
    ("nil", None, True),
    ("typed nil pointer", None, True),
    ("empty slice", [], True),
    ("slice", ["a"], False),
    ("empty map", {}, True),
    ("map", {"a":  1}, False),
    ("empty string", "", True),
    ("string", "a", False),
    ("zero number", 0, False),
]

CASES_IS_MEMBER = [
    ("no value", "a", False, "a", False),
    ("nil lhs", None, True, "a", False),
    ("StringList", "b", True, L("roles", ["a", "b"]), True),
    ("[]string", 2, True, ["1", "2"], True),
    ("[]string miss", "c", True, ["a", "b"], False),
    ("[]any", "2", True, [2], True),
    ("comma list", "b", True, "a, b", True),
    ("comma list miss", "c", True, "a, b", False),
]

CASES_NUMBERS = [
    ("both parse", 2, "3.5", 2, 3.5, True),
    ("lhs not a number", "x", 1, 0, 0, False),
    ("rhs not a number", 1, "y", 0, 0, False),
    ("lhs NaN", math.nan, 1, 0, 0, False),
    ("rhs NaN", 1, "NaN", 0, 0, False),
    ("lhs Inf", math.inf, 1, 0, 0, False),
    ("rhs -Inf", 1, "-Inf", 0, 0, False),
]

CASES_CONTAINS_EQUAL = [
    ("match by %v form", "2", [1, 2], True),
    ("no match", "3", [1, 2], False),
    ("empty list", "1", None, False),
    ("nil element", "<nil>", [None], False),
]

CASES_CONTAINS_STRING = [
    ("match", ["a", "b"], "b", True),
    ("case differs", ["a", "b"], "B", False),
    ("empty list", None, "a", False),
]

CASES_IN_COMMA_LIST = [
    ("trimmed match", "b", "a, b ,c", True),
    ("no match", "d", "a,b,c", False),
    ("empty lhs, empty rhs", "", "", False),
    ("empty lhs, empty item", "", "a,,b", False),
]

CASES_NUMERIC_OP = [
    ("is greater than", 2, 1, True),
    ("is greater than", 1, 1, False),
    ("is less than", 1, 2, True),
    ("is less than", 2, 2, False),
    ("is at most", 2, 2, True),
    ("is at most", 3, 2, False),
    ("is at least", 2, 2, True),
    ("is at least", 1, 2, False),
]

CASES_COMPARE_NUMERIC = [
    ("not a number", "is at least", "x", 1, False),
    ("NaN", "is at most", "NaN", 1, False),
    ("greater", "is greater than", 3, "2", True),
    ("not less", "is less than", 3.5, 2, False),
]


RULE_TABLES = [
    (is_empty, CASES_IS_EMPTY), (is_not_empty, CASES_IS_NOT_EMPTY),
    (equals, CASES_EQUALS), (not_equals, CASES_NOT_EQUALS),
    (equals_ignore_case, CASES_EQUALS_IGNORE_CASE), (not_equals_ignore_case, CASES_NOT_EQUALS_IGNORE_CASE),
    (is_in, CASES_IS_IN), (is_not_in, CASES_IS_NOT_IN),
    (is_greater_than, CASES_IS_GREATER_THAN), (is_not_greater_than, CASES_IS_NOT_GREATER_THAN),
    (is_less_than, CASES_IS_LESS_THAN), (is_not_less_than, CASES_IS_NOT_LESS_THAN),
    (is_at_least, CASES_IS_AT_LEAST), (is_not_at_least, CASES_IS_NOT_AT_LEAST),
    (is_at_most, CASES_IS_AT_MOST), (is_not_at_most, CASES_IS_NOT_AT_MOST),
    (is_true, CASES_IS_TRUE), (is_not_true, CASES_IS_NOT_TRUE),
]


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


@pytest.mark.parametrize("rule,table", RULE_TABLES, ids=[r.__name__ for r, _ in RULE_TABLES])
def test_rule_tables(rule, table):
    ctx = base_ctx()
    ctx.set("email", "Person@Gmail.com")
    for name, specs, want in table:
        v, ev = rule(ctx, specs)
        assert v == want and isinstance(ev, Fact), f"{rule.__name__} {name}: got {v}, {ev}"


def test_is_in_array():
    ctx = MapContext()
    ctx.set("grade", "GOLD")
    ctx.set("allowed", ["VIP", "GOLD"])
    for name, specs, want in CASES_IS_IN_ARRAY:
        v, ev = is_in(ctx, specs)
        assert v == want and isinstance(ev, Fact), f"IsIn {name}"
        v, ev = is_not_in(ctx, specs)
        assert v == -want and isinstance(ev, Fact), f"IsNotIn {name}"


def test_nil_spoof():
    for name, rule, specs, want in CASES_NIL_SPOOF:
        assert rule(MapContext(), specs)[0] == want, name


def test_null_value():
    ctx = MapContext()
    ctx.set("body", {"password": None})
    values = {
        "null path": P("value", ["body", "password"]),
        "null ref": I("value", R(["body", "password"])),
        "absent ref": I("value", R(["body", "none"])),
        "null literal": InSpec("value"),
        "absent ctx key": P("value", ["none"]),
    }
    target = I("target", "")
    lst = I("list", [None, ""])
    checks = [(is_empty, 1), (is_not_empty, -1), (equals, -1), (is_in, -1), (is_true, -1), (is_not_true, 1)]
    for name, v in values.items():
        for rule, want in checks:
            assert rule(ctx, S(v, target, lst))[0] == want, f"{name} {rule.__name__}"


def test_non_finite():
    for name, rule, specs, want in CASES_NON_FINITE:
        assert rule(MapContext(), specs)[0] == want, name


def test_compare():
    for name, op, lhs, ok, rhs, want in CASES_COMPARE:
        assert _compare(op, lhs, ok, rhs) is want, name


def test_decide():
    cases = [
        ("true with rhs", "equals", "a", True, "a", True, False, 1, Fact("value", "equals a", "a")),
        ("false with rhs", "equals", "a", True, "b", True, False, -1, Fact("value", "equals b", "a")),
        ("no value, no rhs", "is empty", "ignored", False, None, False, False, 1, Fact("value", "is empty", None)),
        ("negated", "is empty", "ignored", False, None, False, True, -1, Fact("value", "is empty", None)),
    ]
    for name, op, lhs, ok, rhs, has_rhs, negate, want, fact in cases:
        got, ev = _decide(op, lhs, ok, rhs, has_rhs, negate)
        assert got == want and ev == fact, name


def test_judge():
    for name, specs, op, rhs_name, negate, want in CASES_JUDGE:
        assert _judge(MapContext(), specs, op, rhs_name, negate)[0] == want, name


def test_is_empty_value():
    for name, v, want in CASES_IS_EMPTY_VALUE:
        assert _is_empty_value(v) is want, name


def test_is_nil():
    # Go의 형 있는 nil(포인터·맵·슬라이스·함수·채널)은 파이썬에 없다. None만 nil이다.
    assert _is_nil(None)
    for v in [1, [], 0, "", {}, lambda: None]:
        assert not _is_nil(v)


def test_is_member():
    for name, lhs, ok, rhs, want in CASES_IS_MEMBER:
        assert _is_member(lhs, ok, rhs) is want, name


def test_numbers():
    for name, lhs, rhs, fv, tv, ok in CASES_NUMBERS:
        assert _numbers(lhs, rhs) == (fv, tv, ok), name


def test_contains_equal():
    for name, lhs, items, want in CASES_CONTAINS_EQUAL:
        assert _contains_equal(lhs, items) is want, name


def test_contains_string():
    for name, items, want_s, want in CASES_CONTAINS_STRING:
        assert _contains_string(items or [], want_s) is want, name


def test_in_comma_list():
    for name, lhs, rhs, want in CASES_IN_COMMA_LIST:
        assert _in_comma_list(lhs, rhs) is want, name


def test_numeric_op():
    for op, fv, tv, want in CASES_NUMERIC_OP:
        assert _numeric_op(op, fv, tv) is want, (op, fv, tv)


def test_compare_numeric():
    for name, op, lhs, rhs, want in CASES_COMPARE_NUMERIC:
        assert _compare_numeric(op, lhs, rhs) is want, name


def test_format_v():
    # Go fmt "%v"와 같은 꼴인지(파이썬 포트에만 있는 도우미).
    cases = [(None, "<nil>"), (True, "true"), (False, "false"), (5, "5"), (5.0, "5"), (700.5, "700.5"),
             (1e20, "100000000000000000000"), (1e21, "1e+21"), (0.0001, "0.0001"), (0.00001, "1e-05"),
             (-2.5e-7, "-2.5e-07"), (math.nan, "NaN"), (math.inf, "+Inf"), (-math.inf, "-Inf"),
             (["a", 1], "[a 1]"), ({"b": 2, "a": 1}, "map[a:1 b:2]"), ("s", "s")]
    for v, want in cases:
        assert _format_v(v) == want, v
