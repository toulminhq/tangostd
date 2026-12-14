#define _POSIX_C_SOURCE 200809L
#include <tangostd/authz.h>

static const toulmin_func_entry entries[] = {
    {"Check", tangostd_authz_check, NULL, "\nin:\n  action: string\n  resource: string\n  resource-id: string\n  claim: any\n  owners: map[string]map[string]any\n"},
};

const toulmin_registry tangostd_authz_funcs = {entries, sizeof entries / sizeof entries[0]};
