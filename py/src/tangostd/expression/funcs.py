from toulmin import FuncEntry, Registry

from .is_empty import is_empty
from .is_not_empty import is_not_empty
from .equals import equals
from .not_equals import not_equals
from .equals_ignore_case import equals_ignore_case
from .not_equals_ignore_case import not_equals_ignore_case
from .is_in import is_in
from .is_not_in import is_not_in
from .is_greater_than import is_greater_than
from .is_not_greater_than import is_not_greater_than
from .is_less_than import is_less_than
from .is_not_less_than import is_not_less_than
from .is_at_least import is_at_least
from .is_not_at_least import is_not_at_least
from .is_at_most import is_at_most
from .is_not_at_most import is_not_at_most
from .is_true import is_true
from .is_not_true import is_not_true

# Funcs: TANGO 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "IsEmpty": FuncEntry(fn=is_empty, usage="""
in:
  value: any
"""),
    "IsNotEmpty": FuncEntry(fn=is_not_empty, usage="""
in:
  value: any
"""),
    "Equals": FuncEntry(fn=equals, usage="""
in:
  value: any
  target: any
"""),
    "NotEquals": FuncEntry(fn=not_equals, usage="""
in:
  value: any
  target: any
"""),
    "EqualsIgnoreCase": FuncEntry(fn=equals_ignore_case, usage="""
in:
  value: any
  target: any
"""),
    "NotEqualsIgnoreCase": FuncEntry(fn=not_equals_ignore_case, usage="""
in:
  value: any
  target: any
"""),
    "IsIn": FuncEntry(fn=is_in, usage="""
in:
  value: any
  list: any
"""),
    "IsNotIn": FuncEntry(fn=is_not_in, usage="""
in:
  value: any
  list: any
"""),
    "IsGreaterThan": FuncEntry(fn=is_greater_than, usage="""
in:
  value: any
  target: any
"""),
    "IsNotGreaterThan": FuncEntry(fn=is_not_greater_than, usage="""
in:
  value: any
  target: any
"""),
    "IsLessThan": FuncEntry(fn=is_less_than, usage="""
in:
  value: any
  target: any
"""),
    "IsNotLessThan": FuncEntry(fn=is_not_less_than, usage="""
in:
  value: any
  target: any
"""),
    "IsAtLeast": FuncEntry(fn=is_at_least, usage="""
in:
  value: any
  target: any
"""),
    "IsNotAtLeast": FuncEntry(fn=is_not_at_least, usage="""
in:
  value: any
  target: any
"""),
    "IsAtMost": FuncEntry(fn=is_at_most, usage="""
in:
  value: any
  target: any
"""),
    "IsNotAtMost": FuncEntry(fn=is_not_at_most, usage="""
in:
  value: any
  target: any
"""),
    "IsTrue": FuncEntry(fn=is_true, usage="""
in:
  value: any
"""),
    "IsNotTrue": FuncEntry(fn=is_not_true, usage="""
in:
  value: any
"""),
})
