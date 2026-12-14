#define _POSIX_C_SOURCE 200809L
#include <tangostd/mail.h>
#include <stdlib.h>
#include "test.h"

static toulmin_error *send_stub(void *self,const char *host,int64_t port,const char *user,const char *password,
                               const char *from,const char *to,const char *subject,const char *body,bool html) {
    (void)host; (void)user; (void)password; (void)from; (void)to; (void)subject;
    ASSERT_TRUE(port==587 && !html);
    ASSERT_STR_EQ(body,"https://app/reset?token=a%2Bb");
    (*(int *)self)++;
    return toulmin_errorf("offline");
}

void run_tests(void) {
    ASSERT_NULL(toulmin_registry_check(&tangostd_mail_funcs,"src/mail"));
    setenv("SMTP_HOST","test",1);
    unsetenv("SMTP_PORT");
    setenv("APP_BASE_URL","https://app/",1);
    int calls=0;
    tangostd_mail_transport client={&calls,send_stub};
    toulmin_context *c=toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(c,toulmin_value_release);
    const char *path[]={"ok"};
    toulmin_spec *a[]={
        toulmin_in_spec_value("subject",toulmin_value_string("subject")),
        toulmin_in_spec_value("body",toulmin_value_string("{{.link}}")),
        toulmin_in_spec_value("link-path",toulmin_value_string("/reset")),
        toulmin_out_spec("accepted",path,1),
        toulmin_in_spec_value("to",toulmin_value_string("user@example.test")),
        toulmin_in_spec_value("token",toulmin_value_string("a+b"))
    };
    ASSERT_NULL(tangostd_mail_send_account_mail(c,a,5,&client));
    ASSERT_TRUE(calls==0 && toulmin_value_as_bool(c->get(c,"ok")));
    ASSERT_NULL(tangostd_mail_send_account_mail(c,a,6,&client));
    ASSERT_TRUE(calls==1 && toulmin_value_as_bool(c->get(c,"ok")));
    for (int i=0;i<6;i++) toulmin_spec_free(a[i]);
    toulmin_map_context_destroy(c);
}
