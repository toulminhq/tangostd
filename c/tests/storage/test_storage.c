#define _POSIX_C_SOURCE 200809L
#include <tangstd/storage.h>
#include <tangstd/errors.h>
#include "test.h"

static tangine_error *request(void *self,const char *method,const char *endpoint,const char *region,
                               const char *bucket,const char *key,const void *data,size_t len,
                               const char *type,int64_t expires,char **url) {
    (void)self; (void)endpoint; (void)region; (void)bucket; (void)key; (void)type;
    if (!strcmp(method,"DELETE")) return (tangine_error *)tangstd_errors_new(404,"","missing");
    if (!strcmp(method,"GET")) { ASSERT_TRUE(expires==3600); *url=strdup("signed"); }
    else ASSERT_TRUE(data && len==2);
    return NULL;
}
void run_tests(void) {
    ASSERT_NULL(tangine_registry_check(&tangstd_storage_funcs,"src/storage"));
    const char *path[]={"url"};
    tangine_spec *a[]={
        tangine_in_spec_value("region",tangine_value_string("us")),
        tangine_in_spec_value("bucket",tangine_value_string("test")),
        tangine_in_spec_value("key",tangine_value_string("x")),
        tangine_out_spec("url",path,1),
        tangine_in_spec_value("data",tangine_value_bytes("hi",2)),
        tangine_in_spec_value("content-type",tangine_value_string("text/plain"))
    };
    tangstd_storage_transport client={NULL,request};
    tangine_context *c=tangine_map_context_create();
    tangine_map_context_set_value_destructor(c,tangine_value_release);
    ASSERT_NULL(tangstd_storage_upload_file(c,a,6,&client));
    ASSERT_STR_EQ(tangine_value_as_string(c->get(c,"url"),NULL),"https://test.s3.us.amazonaws.com/x");
    ASSERT_NULL(tangstd_storage_presign_url(c,a,4,&client));
    ASSERT_STR_EQ(tangine_value_as_string(c->get(c,"url"),NULL),"signed");
    ASSERT_NULL(tangstd_storage_delete_file(c,a,3,&client));
    for (int i=0;i<6;i++) tangine_spec_free(a[i]);
    tangine_map_context_destroy(c);
}
