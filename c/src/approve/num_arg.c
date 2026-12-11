#define _POSIX_C_SOURCE 200809L
#include "approve_internal.h"

#include <math.h>

/* numArg: TANGO 수 리터럴은 int64, Flow Context는 float64(amount)·int(approver level)로 온다.
   그 밖의 형과 nil은 오류이고, NaN·±Inf도 오류다(NaN과의 비교는 모두 거짓이라 "amount > max"가
   NaN 금액을 작은 금액으로 통과시킨다). */
toulmin_error *tangostd__approve_num_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                         const char *name, double *out) {
    *out = 0;
    toulmin_value *v = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, name, TOULMIN_VALUE_ANY, &v);
    if (err) return err;
    double n;
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_FLOAT: n = toulmin_value_as_float(v); break;
    case TOULMIN_VALUE_INT:   n = (double)toulmin_value_as_int(v); break;
    default:
        err = toulmin_errorf("approve: input \"%s\": want a number, got %s", name, toulmin_value_type_name(v));
        toulmin_value_release(v);
        return err;
    }
    toulmin_value_release(v);
    if (isnan(n)) return toulmin_errorf("approve: input \"%s\": NaN is not a finite number", name);
    if (isinf(n)) return toulmin_errorf("approve: input \"%s\": %s is not a finite number", name, n > 0 ? "+Inf" : "-Inf");
    *out = n;
    return NULL;
}
