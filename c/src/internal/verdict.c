#include "internal.h"
#include <stdlib.h>
#include <string.h>

double tangostd__minimum(const toulmin_eval_result *items, size_t n) {
    double v = n ? items[0].verdict : -1;
    for (size_t i = 1; i < n; i++) if (items[i].verdict < v) v = items[i].verdict;
    return v;
}

bool tangostd__merge_trace(const toulmin_eval_result *items, size_t n, const toulmin_trace_entry **out, size_t *len) {
    size_t count = 0;
    for (size_t i = 0; i < n; i++) count += items[i].n_trace;
    toulmin_trace_entry *p = count ? calloc(count, sizeof *p) : NULL;
    if (count && !p) return false;
    *out = p;
    *len = count;
    for (size_t i = 0; i < n; i++) {
        if (!items[i].n_trace) continue;
        memcpy(p, items[i].trace, items[i].n_trace * sizeof *p);
        p += items[i].n_trace;
    }
    return true;
}
