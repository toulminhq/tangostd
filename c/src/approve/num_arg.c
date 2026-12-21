#define _POSIX_C_SOURCE 200809L
#include "approve_internal.h"

#include <math.h>

/* numArg: TANGDOWN 수 리터럴은 int64, Context는 float64(amount)·int(approver level)로 온다.
   그 밖의 형과 nil은 오류이고, NaN·±Inf도 오류다(NaN과의 비교는 모두 거짓이라 "amount > max"가
   NaN 금액을 작은 금액으로 통과시킨다). */
tangine_error *tangstd__approve_num_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                         const char *name, double *out) {
    *out = 0;
    tangine_value *v = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, name, TANGINE_VALUE_ANY, &v);
    if (err) return err;
    double n;
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_FLOAT: n = tangine_value_as_float(v); break;
    case TANGINE_VALUE_INT:   n = (double)tangine_value_as_int(v); break;
    default:
        err = tangine_errorf("approve: input \"%s\": want a number, got %s", name, tangine_value_type_name(v));
        tangine_value_release(v);
        return err;
    }
    tangine_value_release(v);
    if (isnan(n)) return tangine_errorf("approve: input \"%s\": NaN is not a finite number", name);
    if (isinf(n)) return tangine_errorf("approve: input \"%s\": %s is not a finite number", name, n > 0 ? "+Inf" : "-Inf");
    *out = n;
    return NULL;
}
