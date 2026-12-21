#define _POSIX_C_SOURCE 200809L
#include <tangstd/mail.h>
#include "../internal/internal.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

static const char *env(const char *key, const char *fallback) {
    const char *s=getenv(key);
    return s && *s ? s : fallback;
}

static char *escape(const char *token) {
    tangstd__buf b={0};
    for (const unsigned char *s=(const unsigned char *)token; *s; s++) {
        if (isalnum(*s) || strchr("-_.~",*s)) tangstd__buf_putc(&b,*s);
        else if (*s==' ') tangstd__buf_putc(&b,'+');
        else tangstd__buf_printf(&b,"%%%02X",*s);
    }
    return tangstd__buf_take(&b);
}

/* Dot and field expressions; reject unsupported template control flow. */
static tangine_error *render(const char *src,tangine_value *data,tangstd__buf *body) {
    const char *a;
    while ((a=strstr(src,"{{"))) {
        tangstd__buf_putn(body,src,a-src);
        a+=2;
        const char *b=strstr(a,"}}");
        if (!b) return tangine_errorf("unterminated mail template");
        src=b+2;
        while (a<b && isspace((unsigned char)*a)) a++;
        while (b>a && isspace((unsigned char)b[-1])) b--;
        if (a==b || *a++!='.') return tangine_errorf("unsupported mail template");
        tangine_value *v=data;
        if (a<b) {
            char *key=strndup(a,b-a);
            if (!key) return tangine_errorf("out of memory");
            bool found=tangine_value_map_get(data,key,&v);
            free(key);
            if (!found) { tangstd__buf_puts(body,"<no value>"); continue; }
        }
        tangstd__fmt_v(body,v);
    }
    tangstd__buf_puts(body,src);
    return body->failed?tangine_errorf("out of memory"):NULL;
}

enum message { PLAIN, TEMPLATE, ACCOUNT, NOTICE };
static tangine_error *deliver(tangine_context *ctx,tangine_spec *const *specs,size_t n,
                              tangstd_mail_transport *transport,enum message kind) {
    bool optional=kind==ACCOUNT || kind==NOTICE;
    const char *names[]={"to","subject",kind==TEMPLATE?"template-name":"body","host","username","password","from",
                         "token","link-path","detail","default-from","default-base-url",kind==ACCOUNT?"purpose":"kind"};
    char *s[13]={0};
    tangine_error *err=NULL;
    int64_t port=0;
    tangine_value *data=NULL;
    tangstd__buf body={0};
    for (int i=0;!err && i<13;i++) {
        if (i>=3 && i<=6 && kind!=PLAIN) continue;
        if ((i>=7 && !optional) || ((i==7 || i==8) && kind!=ACCOUNT) || (i==9 && kind!=NOTICE)) continue;
        bool opt=(i==0 && optional) || i==4 || i==5 || i==7 || i>=9;
        err=(opt?tangstd__opt_string:tangstd__arg_string)(ctx,specs,n,names[i],s+i);
    }
    if (!err && kind==PLAIN) err=tangstd__arg_int(ctx,specs,n,"port",&port);
    if (err) goto done;
    const char *host=kind==PLAIN?s[3]:env("SMTP_HOST","");
    const char *user=kind==PLAIN?s[4]:env("SMTP_USERNAME","");
    const char *password=kind==PLAIN?s[5]:env("SMTP_PASSWORD","");
    const char *from=kind==PLAIN?s[6]:optional?env("MAIL_FROM",s[10]):env("SMTP_FROM","");
    if (kind!=PLAIN) port=strtol(env("SMTP_PORT","0"),NULL,10);
    if (optional && port<=0) port=587;
    if (optional) {
        data=tangine_value_map();
        const char *base=env("APP_BASE_URL",s[11]);
        size_t len=strlen(base);
        while (len && base[len-1]=='/') len--;
        if (kind==ACCOUNT) {
            char *token=escape(s[7]);
            char *link=tangstd__sprintf("%.*s%s?token=%s",(int)len,base,s[8],token?token:"");
            tangine_value_map_set(data,"link",tangine_value_string(link));
            tangine_value_map_set(data,"token",tangine_value_string(s[7]));
            free(token); free(link);
        } else {
            tangine_value_map_set(data,"base",tangine_value_string_n(base,len));
            tangine_value_map_set(data,"detail",tangine_value_string(s[9]));
        }
    } else if (kind==TEMPLATE) tangine_specs_get(ctx,specs,n,"data",&data);
    if (kind!=PLAIN) err=render(s[2],data,&body);
    if (err) goto done;
    if (optional && !*host) fprintf(stderr, "mail delivery disabled: SMTP_HOST is not set\n");
    if (!optional || (*host && *s[0] && (kind!=ACCOUNT || *s[7]))) {
        if (!transport || !transport->send) err=tangine_errorf("missing SMTP transport");
        else err=transport->send(transport->self,host,port,user,password,from,s[0],s[1],
                                 kind==PLAIN?s[2]:body.data?body.data:"",kind==TEMPLATE);
        if (optional && err) {
            fprintf(stderr, "mail delivery failed (%s)\n", kind == ACCOUNT ? "account" : "notice");
            tangine_error_free(err);
            err = NULL;
        }
    }
    if (kind==ACCOUNT) err=tangine_specs_set(ctx,specs,n,"accepted",tangine_value_bool(true));
done:
    for (int i=0;i<13;i++) free(s[i]);
    tangine_value_release(data);
    tangstd__buf_free(&body);
    return err;
}

tangine_error *tangstd_mail_send_email(tangine_context *ctx,tangine_spec *const *specs,size_t n_specs,void *user_data) {
    return deliver(ctx,specs,n_specs,user_data,PLAIN);
}
tangine_error *tangstd_mail_send_template_email(tangine_context *ctx,tangine_spec *const *specs,size_t n_specs,void *user_data) {
    return deliver(ctx,specs,n_specs,user_data,TEMPLATE);
}
tangine_error *tangstd_mail_send_account_mail(tangine_context *ctx,tangine_spec *const *specs,size_t n_specs,void *user_data) {
    return deliver(ctx,specs,n_specs,user_data,ACCOUNT);
}
tangine_error *tangstd_mail_send_security_notice(tangine_context *ctx,tangine_spec *const *specs,size_t n_specs,void *user_data) {
    return deliver(ctx,specs,n_specs,user_data,NOTICE);
}
