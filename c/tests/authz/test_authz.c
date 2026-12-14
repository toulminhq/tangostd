#define _POSIX_C_SOURCE 200809L
#include <tangostd/authz.h>
#include "test.h"
#include <stdlib.h>
#include <unistd.h>

static void check(toulmin_spec **a, size_t n, int expected) {
    double v;
    void *ev=NULL;
    ASSERT_TRUE(!tangostd_authz_check(NULL,a,n,NULL,&v,&ev));
    ASSERT_TRUE(v==expected);
    if (expected<0) ASSERT_NOT_NULL(toulmin_value_as_error(ev));
    else ASSERT_NULL(ev);
    toulmin_value_release(ev);
}

void run_tests(void) {
    ASSERT_NULL(toulmin_registry_check(&tangostd_authz_funcs,"src/authz"));
    setenv("DISABLE_AUTHZ","1",1);
    check(NULL,0,1);
    unsetenv("DISABLE_AUTHZ");
    unsetenv("OPA_POLICY_PATH");
    check(NULL,0,-1);
    setenv("OPA_POLICY_PATH","tests/authz/test.rego",1);
    check(NULL,0,-1);
    toulmin_value *owners=toulmin_value_map(), *task=toulmin_value_map(), *claim=toulmin_value_map();
    toulmin_value_map_set(task,"one",toulmin_value_int(42));
    toulmin_value_map_set(owners,"task",task);
    toulmin_value_map_set(claim,"id",toulmin_value_int(42));
    toulmin_spec *a[]={
        toulmin_in_spec_value("action",toulmin_value_string("read")),
        toulmin_in_spec_value("resource",toulmin_value_string("task")),
        toulmin_in_spec_value("resource-id",toulmin_value_string("one")),
        toulmin_in_spec_value("claim",claim),
        toulmin_in_spec_value("owners",owners)
    };
    if (getenv("PATH")) {
        char *paths=strdup(getenv("PATH")), *save=NULL;
        for (char *d=strtok_r(paths,":",&save);d;d=strtok_r(NULL,":",&save)) {
            char f[4096];
            if (snprintf(f,sizeof f,"%s/opa",d)>=(int)sizeof f || access(f,X_OK)) continue;
            check(a,5,1);
            check(a,4,-1);
            break;
        }
        free(paths);
    }
    setenv("PATH","/nonexistent",1);
    check(a,5,-1);
    for (int i=0;i<5;i++) toulmin_spec_free(a[i]);
}
