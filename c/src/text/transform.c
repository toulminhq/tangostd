#define _POSIX_C_SOURCE 200809L
#include <tangstd/text.h>
#include "../internal/internal.h"
#include <ctype.h>
#include <iconv.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* A conservative subset of UGC formatting. Emit only constant tag names,
   never raw attributes, URIs, script/style content or unknown markup. */
static void sanitize(char *html, tangstd__buf *buf) {
    const char *safe[]={"p","b","strong","i","em","u","br","blockquote","ol","ul","li","code","pre","h1","h2","h3","a","s",NULL};
    const char *skip=NULL;
    for (char *s=html; *s;) {
        if (*s!='<') {
            if (!skip) tangstd__buf_putc(buf,*s);
            s++;
            continue;
        }
        char *end=strchr(++s,'>');
        if (!end) break;
        bool close=*s=='/';
        if (close) s++;
        char *q=s;
        while (isalnum((unsigned char)*q)) q++;
        size_t n=q-s;
        if (skip) {
            if (close && n==strlen(skip) && !strncasecmp(skip,s,n)) skip=NULL;
        } else if (!close && n==6 && !strncasecmp(s,"script",6)) skip="script";
        else if (!close && n==5 && !strncasecmp(s,"style",5)) skip="style";
        else for (int i=0;safe[i];i++) if (n==strlen(safe[i]) && !strncasecmp(s,safe[i],n)) {
            tangstd__buf_printf(buf,"<%s%s>",close?"/":"",safe[i]);
            break;
        }
        s=end+1;
    }
}

tangine_error *tangstd_text_sanitize_html(tangine_context *ctx,tangine_spec *const *specs,size_t n_specs,void *user_data) {
    (void)user_data;
    char *html=NULL;
    tangine_error *err=tangstd__arg_string(ctx,specs,n_specs,"html",&html);
    if (err) return err;
    tangstd__buf b={0};
    sanitize(html,&b);
    free(html);
    err=b.failed?tangine_errorf("out of memory"):tangine_specs_set(ctx,specs,n_specs,"sanitized",tangine_value_string(b.data));
    tangstd__buf_free(&b);
    return err;
}

tangine_error *tangstd_text_generate_slug(tangine_context *ctx,tangine_spec *const *specs,size_t n_specs,void *user_data) {
    (void)user_data;
    char *text=NULL;
    tangine_error *err=tangstd__arg_string(ctx,specs,n_specs,"text",&text);
    if (err) return err;
    size_t len=strlen(text),cap=len*4+1;
    char *ascii=calloc(cap+1,1), *src=text, *dst=ascii;
    iconv_t cd=iconv_open("ASCII//TRANSLIT","UTF-8");
    if (!ascii || cd==(iconv_t)-1 || iconv(cd,&src,&len,&dst,&cap)==(size_t)-1)
        err=tangine_errorf("cannot transliterate text");
    else {
        char *d=ascii;
        bool sep=false;
        for (unsigned char *a=(unsigned char *)ascii;*a;a++) {
            if (!isalnum(*a)) { sep=d>ascii; continue; }
            if (sep) *d++='-';
            *d++=(char)tolower(*a);
            sep=false;
        }
        *d=0;
        err=tangine_specs_set(ctx,specs,n_specs,"slug",tangine_value_string(ascii));
    }
    if (cd!=(iconv_t)-1) iconv_close(cd);
    free(ascii); free(text);
    return err;
}
