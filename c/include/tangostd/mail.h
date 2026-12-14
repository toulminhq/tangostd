#ifndef TANGOSTD_MAIL_H
#define TANGOSTD_MAIL_H
#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Transport passed as user_data. All arguments are borrowed during send. */
typedef struct tangostd_mail_transport {
    void *self;
    toulmin_error *(*send)(void *self, const char *host, int64_t port, const char *user, const char *password,
                           const char *from, const char *to, const char *subject, const char *body, bool html);
} tangostd_mail_transport;

toulmin_error *tangostd_mail_send_email(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
toulmin_error *tangostd_mail_send_template_email(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
toulmin_error *tangostd_mail_send_account_mail(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
toulmin_error *tangostd_mail_send_security_notice(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);

extern const toulmin_registry tangostd_mail_funcs;

#ifdef __cplusplus
}
#endif
#endif
