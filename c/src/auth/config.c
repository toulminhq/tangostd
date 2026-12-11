#define _POSIX_C_SOURCE 200809L
#include "auth_internal.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

/* Configure / currentConfig — 패키지 전역 설정(last-write-wins, 읽기·쓰기 잠금) */
static pthread_rwlock_t cfg_mu = PTHREAD_RWLOCK_INITIALIZER;
static tangostd__auth_config global_cfg; /* 문자열 소유, NULL = "" */

static char *dup_or_empty(const char *s) {
    char *d = strdup(s ? s : "");
    return d ? d : strdup("");
}

void tangostd_auth_configure(const tangostd_auth_config *cfg) {
    tangostd__auth_config next = {0};
    if (cfg) {
        next.secret_env = (cfg->secret_env && cfg->secret_env[0]) ? strdup(cfg->secret_env) : NULL;
        next.mode = (cfg->mode && cfg->mode[0]) ? strdup(cfg->mode) : NULL;
        next.access_ttl = cfg->access_ttl;
        next.refresh_ttl = cfg->refresh_ttl;
    }
    pthread_rwlock_wrlock(&cfg_mu);
    tangostd__auth_config old = global_cfg;
    global_cfg = next;
    pthread_rwlock_unlock(&cfg_mu);
    free(old.secret_env);
    free(old.mode);
}

void tangostd__auth_current_config(tangostd__auth_config *out) {
    pthread_rwlock_rdlock(&cfg_mu);
    out->secret_env = dup_or_empty(global_cfg.secret_env);
    out->mode = dup_or_empty(global_cfg.mode);
    out->access_ttl = global_cfg.access_ttl;
    out->refresh_ttl = global_cfg.refresh_ttl;
    pthread_rwlock_unlock(&cfg_mu);
}

void tangostd__auth_config_free(tangostd__auth_config *c) {
    if (!c) return;
    free(c->secret_env);
    free(c->mode);
    c->secret_env = NULL;
    c->mode = NULL;
}
