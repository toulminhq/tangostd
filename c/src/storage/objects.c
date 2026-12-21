#define _POSIX_C_SOURCE 200809L
#include <tangstd/storage.h>
#include <tangstd/errors.h>
#include "../internal/internal.h"
#include <stdlib.h>

static tangine_error *object(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                             tangstd_storage_transport *client, const char *method) {
    char *bucket=NULL, *key=NULL, *endpoint=NULL, *region=NULL, *type=NULL, *url=NULL;
    tangine_value *data=NULL;
    int64_t expires=0;
    bool put=*method=='P', get=*method=='G';
    tangine_error *err=tangstd__arg_string(ctx,specs,n,"bucket",&bucket);
    if (!err) err=tangstd__arg_string(ctx,specs,n,"key",&key);
    if (!err && put) err=tangine_arg(ctx,specs,n,"data",TANGINE_VALUE_BYTES,&data);
    if (!err && put) err=tangstd__arg_string(ctx,specs,n,"content-type",&type);
    if (!err && get) err=tangstd__opt_int(ctx,specs,n,"expires-in",&expires);
    if (!err) err=tangstd__opt_string(ctx,specs,n,"endpoint",&endpoint);
    if (!err) err=tangstd__arg_string(ctx,specs,n,"region",&region);
    if (!err && (!client || !client->request)) err=tangine_errorf("missing S3 transport");
    if (!err) {
        size_t len=0;
        const void *bytes=data?tangine_value_as_bytes(data,&len):NULL;
        if (get && expires<=0) expires=3600;
        err=client->request(client->self,method,endpoint,region,bucket,key,bytes,len,type,expires,&url);
        if (err && *method=='D') {
            tangstd_service_error *service=tangstd_errors_as_service_error(err);
            if (service && service->status==404) { tangine_error_free(err); err=NULL; }
        }
    }
    if (!err && put) {
        free(url);
        url=*endpoint?tangstd__sprintf("%s/%s/%s",endpoint,bucket,key):
                      tangstd__sprintf("https://%s.s3.%s.amazonaws.com/%s",bucket,region,key);
    }
    if (!err && (put || get))
        err=url?tangine_specs_set(ctx,specs,n,"url",tangine_value_string(url)):tangine_errorf("missing URL");
    free(bucket); free(key); free(endpoint); free(region); free(type); free(url);
    tangine_value_release(data);
    return err;
}

tangine_error *tangstd_storage_upload_file(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    return object(ctx,specs,n_specs,user_data,"PUT");
}

tangine_error *tangstd_storage_delete_file(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    return object(ctx,specs,n_specs,user_data,"DELETE");
}

tangine_error *tangstd_storage_presign_url(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    return object(ctx,specs,n_specs,user_data,"GET");
}
