#ifndef TANGSTD_MAIL_H
#define TANGSTD_MAIL_H
#include <tangine/tangine.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Transport passed as user_data. All arguments are borrowed during send. */
typedef struct tangstd_mail_transport {
    void *self;
    tangine_error *(*send)(void *self, const char *host, int64_t port, const char *user, const char *password,
                           const char *from, const char *to, const char *subject, const char *body, bool html);
} tangstd_mail_transport;

tangine_error *tangstd_mail_send_email(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);
tangine_error *tangstd_mail_send_template_email(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);
tangine_error *tangstd_mail_send_account_mail(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);
tangine_error *tangstd_mail_send_security_notice(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);

extern const tangine_registry tangstd_mail_funcs;

#ifdef __cplusplus
}
#endif
#endif
