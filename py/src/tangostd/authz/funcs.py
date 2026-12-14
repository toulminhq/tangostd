from toulmin import FuncEntry, Registry

from .check import check

Funcs = Registry({
    "Check": FuncEntry(fn=check, usage="""
in:
  action: string
  resource: string
  resource-id: string
  claim: any
  owners: map[string]map[string]any
"""),
})
