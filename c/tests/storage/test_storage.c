#define _POSIX_C_SOURCE 200809L
#include <tangostd/storage.h>
#include <tangostd/errors.h>
#include "test.h"

static toulmin_error *request(void *self,const char *method,const char *endpoint,const char *region,
                               const char *bucket,const char *key,const void *data,size_t len,
                               const char *type,int64_t expires,char **url) {
    (void)self; (void)endpoint; (void)region; (void)bucket; (void)key; (void)type;
    if (!strcmp(method,"DELETE")) return (toulmin_error *)tangostd_errors_new(404,"","missing");
    if (!strcmp(method,"GET")) { ASSERT_TRUE(expires==3600); *url=strdup("signed"); }
    else ASSERT_TRUE(data && len==2);
    return NULL;
}
void run_tests(void) {
    ASSERT_NULL(toulmin_registry_check(&tangostd_storage_funcs,"src/storage"));
    const char *path[]={"url"};
    toulmin_spec *a[]={
        toulmin_in_spec_value("region",toulmin_value_string("us")),
        toulmin_in_spec_value("bucket",toulmin_value_string("test")),
        toulmin_in_spec_value("key",toulmin_value_string("x")),
        toulmin_out_spec("url",path,1),
        toulmin_in_spec_value("data",toulmin_value_bytes("hi",2)),
        toulmin_in_spec_value("content-type",toulmin_value_string("text/plain"))
    };
    tangostd_storage_transport client={NULL,request};
    toulmin_context *c=toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(c,toulmin_value_release);
    ASSERT_NULL(tangostd_storage_upload_file(c,a,6,&client));
    ASSERT_STR_EQ(toulmin_value_as_string(c->get(c,"url"),NULL),"https://test.s3.us.amazonaws.com/x");
    ASSERT_NULL(tangostd_storage_presign_url(c,a,4,&client));
    ASSERT_STR_EQ(toulmin_value_as_string(c->get(c,"url"),NULL),"signed");
    ASSERT_NULL(tangostd_storage_delete_file(c,a,3,&client));
    for (int i=0;i<6;i++) toulmin_spec_free(a[i]);
    toulmin_map_context_destroy(c);
}
