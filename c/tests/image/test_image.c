#include <tangstd/image.h>
#include <tangstd/errors.h>
#include <dlfcn.h>
#include "test.h"

void run_tests(void) {
    ASSERT_NULL(tangine_registry_check(&tangstd_image_funcs,"src/image"));
    const unsigned char huge[]="\211PNG\r\n\032\n\0\0\0\015IHDR\0\001\0\0\0\001\0\0";
    tangine_spec *data=tangine_in_spec_value("data",tangine_value_bytes(huge,sizeof huge));
    tangine_error *err=tangstd_image_thumbnail(NULL,&data,1,NULL);
    tangstd_service_error *se=tangstd_errors_as_service_error(err);
    ASSERT_TRUE(se && se->status==413);
    tangine_error_free(err);
    tangine_spec_free(data);
    void *lib=dlopen("libgd.so.3",RTLD_NOW);
    if (!lib) return;
    const unsigned char gif[]="GIF89a\1\0\1\0\200\0\0\0\0\0\377\377\377,\0\0\0\0\1\0\1\0\0\2\2D\1\0;";
    const char *path[]={"image"};
    tangine_context *ctx=tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx,tangine_value_release);
    tangine_spec *a[]={tangine_in_spec_value("data",tangine_value_bytes(gif,sizeof gif)),tangine_out_spec("data",path,1)};
    for (int i=0;i<2;i++) {
        err=(i?tangstd_image_og_image:tangstd_image_thumbnail)(ctx,a,2,NULL);
        ASSERT_NULL(err);
        tangine_error_free(err);
        size_t n;
        const unsigned char *p=tangine_value_as_bytes(ctx->get(ctx,"image"),&n);
        ASSERT_TRUE(p && n>=24 && p[18]*256+p[19]==(i?1200:200) && p[22]*256+p[23]==(i?630:200));
    }
    tangine_spec_free(a[0]); tangine_spec_free(a[1]); tangine_map_context_destroy(ctx);
    dlclose(lib);
}
