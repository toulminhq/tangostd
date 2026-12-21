#define _POSIX_C_SOURCE 200809L
#include <tangstd/authz.h>

static const tangine_func_entry entries[] = {
    {"Check", tangstd_authz_check, NULL, "\nin:\n  action: string\n  resource: string\n  resource-id: string\n  claim: any\n  owners: map[string]map[string]any\n"},
};

const tangine_registry tangstd_authz_funcs = {entries, sizeof entries / sizeof entries[0]};
