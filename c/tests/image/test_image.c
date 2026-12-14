#include <tangostd/image.h>
#include <tangostd/errors.h>
#include <dlfcn.h>
#include "test.h"

void run_tests(void) {
    ASSERT_NULL(toulmin_registry_check(&tangostd_image_funcs,"src/image"));
    const unsigned char huge[]="\211PNG\r\n\032\n\0\0\0\015IHDR\0\001\0\0\0\001\0\0";
    toulmin_spec *data=toulmin_in_spec_value("data",toulmin_value_bytes(huge,sizeof huge));
    toulmin_error *err=tangostd_image_thumbnail(NULL,&data,1,NULL);
    tangostd_service_error *se=tangostd_errors_as_service_error(err);
    ASSERT_TRUE(se && se->status==413);
    toulmin_error_free(err);
    toulmin_spec_free(data);
    void *lib=dlopen("libgd.so.3",RTLD_NOW);
    if (!lib) return;
    const unsigned char gif[]="GIF89a\1\0\1\0\200\0\0\0\0\0\377\377\377,\0\0\0\0\1\0\1\0\0\2\2D\1\0;";
    const char *path[]={"image"};
    toulmin_context *ctx=toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx,toulmin_value_release);
    toulmin_spec *a[]={toulmin_in_spec_value("data",toulmin_value_bytes(gif,sizeof gif)),toulmin_out_spec("data",path,1)};
    for (int i=0;i<2;i++) {
        err=(i?tangostd_image_og_image:tangostd_image_thumbnail)(ctx,a,2,NULL);
        ASSERT_NULL(err);
        toulmin_error_free(err);
        size_t n;
        const unsigned char *p=toulmin_value_as_bytes(ctx->get(ctx,"image"),&n);
        ASSERT_TRUE(p && n>=24 && p[18]*256+p[19]==(i?1200:200) && p[22]*256+p[23]==(i?630:200));
    }
    toulmin_spec_free(a[0]); toulmin_spec_free(a[1]); toulmin_map_context_destroy(ctx);
    dlclose(lib);
}
