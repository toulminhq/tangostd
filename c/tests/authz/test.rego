package authz

import rego.v1
default allow := false
allow if {
    input.action == "read"
    input.resource == "task"
    data.owners.task[input.resource_id] == input.claims.id
}
