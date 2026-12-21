#define _POSIX_C_SOURCE 200809L
#include <tangstd/mail.h>
#include <stdlib.h>
#include "test.h"

static tangine_error *send_stub(void *self,const char *host,int64_t port,const char *user,const char *password,
                               const char *from,const char *to,const char *subject,const char *body,bool html) {
    (void)host; (void)user; (void)password; (void)from; (void)to; (void)subject;
    ASSERT_TRUE(port==587 && !html);
    ASSERT_STR_EQ(body,"https://app/reset?token=a%2Bb");
    (*(int *)self)++;
    return tangine_errorf("offline");
}

void run_tests(void) {
    ASSERT_NULL(tangine_registry_check(&tangstd_mail_funcs,"src/mail"));
    setenv("SMTP_HOST","test",1);
    unsetenv("SMTP_PORT");
    setenv("APP_BASE_URL","https://app/",1);
    int calls=0;
    tangstd_mail_transport client={&calls,send_stub};
    tangine_context *c=tangine_map_context_create();
    tangine_map_context_set_value_destructor(c,tangine_value_release);
    const char *path[]={"ok"};
    tangine_spec *a[]={
        tangine_in_spec_value("subject",tangine_value_string("subject")),
        tangine_in_spec_value("body",tangine_value_string("{{.link}}")),
        tangine_in_spec_value("link-path",tangine_value_string("/reset")),
        tangine_out_spec("accepted",path,1),
        tangine_in_spec_value("to",tangine_value_string("user@example.test")),
        tangine_in_spec_value("token",tangine_value_string("a+b"))
    };
    ASSERT_NULL(tangstd_mail_send_account_mail(c,a,5,&client));
    ASSERT_TRUE(calls==0 && tangine_value_as_bool(c->get(c,"ok")));
    ASSERT_NULL(tangstd_mail_send_account_mail(c,a,6,&client));
    ASSERT_TRUE(calls==1 && tangine_value_as_bool(c->get(c,"ok")));
    for (int i=0;i<6;i++) tangine_spec_free(a[i]);
    tangine_map_context_destroy(c);
}
