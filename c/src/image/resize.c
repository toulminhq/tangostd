#define _POSIX_C_SOURCE 200809L
#include <tangostd/image.h>
#include <tangostd/errors.h>
#include <limits.h>
#include <dlfcn.h>
#include <string.h>

static unsigned be16(const unsigned char *p) { return (p[0]<<8) | p[1]; }
static unsigned be32(const unsigned char *p) { return (be16(p)<<16) | be16(p+2); }

/* Bound dimensions before passing data to libgd. */
static const char *dimensions(const unsigned char *p, size_t n, unsigned *w, unsigned *h) {
    if (n >= 24 && !memcmp(p,"\211PNG\r\n\032\n",8) && !memcmp(p+12,"IHDR",4)) {
        *w=be32(p+16); *h=be32(p+20);
        return "gdImageCreateFromPngPtr";
    }
    if (n >= 13 && (!memcmp(p,"GIF89a",6) || !memcmp(p,"GIF87a",6))) {
        *w=p[6]+(p[7]<<8); *h=p[8]+(p[9]<<8);
        size_t pos=13+((p[10]&128)?(6u<<(p[10]&7)):0);
        while (pos+2<n && p[pos]==0x21) {
            pos+=2;
            while (pos<n && p[pos]) pos+=p[pos]+1;
            pos++;
        }
        if (pos+10>n || p[pos]!=0x2c) return NULL;
        *w=p[pos+5]+(p[pos+6]<<8); *h=p[pos+7]+(p[pos+8]<<8);
        return "gdImageCreateFromGifPtr";
    }
    if (n>=4 && be16(p)==0xffd8) {
        for (size_t i=2;i+8<n;) {
            if (p[i++]!=255) break;
            while (i<n && p[i]==255) i++;
            if (i+8>n) break;
            unsigned marker=p[i++], size=be16(p+i);
            if (size<2 || size>n-i) break;
            if (marker>=0xc0 && marker<=0xc3 && size>=8) {
                *w=be16(p+i+5); *h=be16(p+i+3);
                return "gdImageCreateFromJpegPtr";
            }
            i+=size;
        }
    }
    return NULL;
}

static toulmin_error *resize(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, int width, int height) {
    toulmin_value *data=NULL;
    toulmin_error *err=toulmin_arg(ctx,specs,n,"data",TOULMIN_VALUE_BYTES,&data);
    if (err) return err;
    size_t len;
    const unsigned char *bytes=toulmin_value_as_bytes(data,&len);
    unsigned w=0,h=0;
    const char *decoder=dimensions(bytes,len,&w,&h);
    void *lib=NULL;
    if (!decoder || !w || !h || len>INT_MAX) { err=toulmin_errorf("invalid or unsupported image"); goto done; }
    if ((uint64_t)w*h>40000000) {
        err=(toulmin_error *)tangostd_errors_wrap(413,"payload_too_large","image too large",toulmin_errorf("image: %ux%u",w,h));
        goto done;
    }
    lib=dlopen("libgd.so.3",RTLD_NOW|RTLD_LOCAL);
    if (!lib) { err=toulmin_errorf("libgd unavailable"); goto done; }
    void *(*decode)(int,void *)=dlsym(lib,decoder);
    void *(*create)(int,int)=dlsym(lib,"gdImageCreateTrueColor");
    void (*copy)(void *,void *,int,int,int,int,int,int,int,int)=dlsym(lib,"gdImageCopyResampled");
    void (*blend)(void *,int)=dlsym(lib,"gdImageAlphaBlending");
    void (*alpha)(void *,int)=dlsym(lib,"gdImageSaveAlpha");
    void *(*encode)(void *,int *)=dlsym(lib,"gdImagePngPtr");
    void (*destroy)(void *)=dlsym(lib,"gdImageDestroy");
    void (*release)(void *)=dlsym(lib,"gdFree");
    if (!decode || !create || !copy || !blend || !alpha || !encode || !destroy || !release) {
        err=toulmin_errorf("libgd missing codec"); goto done;
    }
    void *src=decode((int)len,(void *)bytes), *dst=src?create(width,height):NULL;
    if (!dst) err=toulmin_errorf("image decode failed");
    else {
        int cw=(int)w,ch=(int)h;
        if ((int64_t)w*height>(int64_t)h*width) cw=(int)((int64_t)h*width/height);
        else ch=(int)((int64_t)w*height/width);
        if (!ch) ch=1;
        blend(dst,0); alpha(dst,1);
        copy(dst,src,0,0,((int)w-cw)/2,((int)h-ch)/2,width,height,cw,ch);
        int size=0;
        void *png=encode(dst,&size);
        if (!png) err=toulmin_errorf("image encode failed");
        else {
            err=toulmin_specs_set(ctx,specs,n,"data",toulmin_value_bytes(png,size));
            release(png);
        }
        destroy(dst);
    }
    if (src) destroy(src);
done:
    if (lib) dlclose(lib);
    toulmin_value_release(data);
    return err;
}

toulmin_error *tangostd_image_thumbnail(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    return resize(ctx,specs,n_specs,200,200);
}

toulmin_error *tangostd_image_og_image(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    return resize(ctx,specs,n_specs,1200,630);
}
