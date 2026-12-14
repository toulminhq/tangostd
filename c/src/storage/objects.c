#define _POSIX_C_SOURCE 200809L
#include <tangostd/storage.h>
#include <tangostd/errors.h>
#include "../internal/internal.h"
#include <stdlib.h>

static toulmin_error *object(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                             tangostd_storage_transport *client, const char *method) {
    char *bucket=NULL, *key=NULL, *endpoint=NULL, *region=NULL, *type=NULL, *url=NULL;
    toulmin_value *data=NULL;
    int64_t expires=0;
    bool put=*method=='P', get=*method=='G';
    toulmin_error *err=tangostd__arg_string(ctx,specs,n,"bucket",&bucket);
    if (!err) err=tangostd__arg_string(ctx,specs,n,"key",&key);
    if (!err && put) err=toulmin_arg(ctx,specs,n,"data",TOULMIN_VALUE_BYTES,&data);
    if (!err && put) err=tangostd__arg_string(ctx,specs,n,"content-type",&type);
    if (!err && get) err=tangostd__opt_int(ctx,specs,n,"expires-in",&expires);
    if (!err) err=tangostd__opt_string(ctx,specs,n,"endpoint",&endpoint);
    if (!err) err=tangostd__arg_string(ctx,specs,n,"region",&region);
    if (!err && (!client || !client->request)) err=toulmin_errorf("missing S3 transport");
    if (!err) {
        size_t len=0;
        const void *bytes=data?toulmin_value_as_bytes(data,&len):NULL;
        if (get && expires<=0) expires=3600;
        err=client->request(client->self,method,endpoint,region,bucket,key,bytes,len,type,expires,&url);
        if (err && *method=='D') {
            tangostd_service_error *service=tangostd_errors_as_service_error(err);
            if (service && service->status==404) { toulmin_error_free(err); err=NULL; }
        }
    }
    if (!err && put) {
        free(url);
        url=*endpoint?tangostd__sprintf("%s/%s/%s",endpoint,bucket,key):
                      tangostd__sprintf("https://%s.s3.%s.amazonaws.com/%s",bucket,region,key);
    }
    if (!err && (put || get))
        err=url?toulmin_specs_set(ctx,specs,n,"url",toulmin_value_string(url)):toulmin_errorf("missing URL");
    free(bucket); free(key); free(endpoint); free(region); free(type); free(url);
    toulmin_value_release(data);
    return err;
}

toulmin_error *tangostd_storage_upload_file(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    return object(ctx,specs,n_specs,user_data,"PUT");
}

toulmin_error *tangostd_storage_delete_file(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    return object(ctx,specs,n_specs,user_data,"DELETE");
}

toulmin_error *tangostd_storage_presign_url(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    return object(ctx,specs,n_specs,user_data,"GET");
}
