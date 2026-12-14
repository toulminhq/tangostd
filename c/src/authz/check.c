#define _POSIX_C_SOURCE 200809L
#include <tangostd/authz.h>
#include "../internal/internal.h"
#include <errno.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;

/* Keep both input and owners out of the process arguments. Compare against
   a boolean inside OPA: --format raw must not accept the string "true". */
static toulmin_error *evaluate(const char *policy, toulmin_value *doc) {
    tangostd__buf b = {0};
    toulmin_error *err = tangostd__json_encode(&b, doc, NULL);
    FILE *in = tmpfile(), *out = tmpfile();
    if (err) goto done;
    if (b.failed || !in || !out || fwrite(b.data,1,b.len,in) != b.len || fseek(in,0,SEEK_SET)) {
        err = toulmin_errorf("OPA input failure");
        goto done;
    }
    char *args[] = {"opa","eval","--timeout","10s","--format","raw","--stdin-input","--data",(char *)policy,
                    "data.authz.allow == true with data.owners as input.owners with input as input.request",NULL};
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions)) { err = toulmin_errorf("OPA setup failed"); goto done; }
    pid_t pid;
    int rc = posix_spawn_file_actions_adddup2(&actions, fileno(in), STDIN_FILENO);
    if (!rc) rc = posix_spawn_file_actions_adddup2(&actions, fileno(out), STDOUT_FILENO);
    if (!rc) rc = posix_spawnp(&pid,"opa",&actions,NULL,args,environ);
    posix_spawn_file_actions_destroy(&actions);
    if (rc) { err = toulmin_errorf("OPA unavailable: %s",strerror(rc)); goto done; }
    int status;
    do { rc = waitpid(pid,&status,0); } while (rc < 0 && errno == EINTR);
    char result[8] = {0};
    if (rc < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0 || fseek(out,0,SEEK_SET))
        err = toulmin_errorf("OPA eval failed");
    else if (fread(result,1,sizeof result,out) != 5 || memcmp(result,"true\n",5))
        err = toulmin_errorf("forbidden");
done:
    if (in) fclose(in);
    if (out) fclose(out);
    tangostd__buf_free(&b);
    return err;
}

toulmin_status tangostd_authz_check(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    const char *disabled = getenv("DISABLE_AUTHZ"), *path = getenv("OPA_POLICY_PATH");
    *out_verdict = 1;
    *out_evidence = NULL;
    if (disabled && !strcmp(disabled,"1")) return TOULMIN_OK;
    toulmin_error *err = path && *path ? NULL : toulmin_errorf("authz not initialized");
    toulmin_value *doc = toulmin_value_map(), *request = toulmin_value_map();
    toulmin_value *action = NULL, *resource = NULL, *id = NULL, *owners = NULL, *claims = NULL;
    if (!err) err = toulmin_arg(ctx,specs,n_specs,"action",TOULMIN_VALUE_STRING,&action);
    if (!err) err = toulmin_arg(ctx,specs,n_specs,"resource",TOULMIN_VALUE_STRING,&resource);
    if (!err) err = toulmin_opt_arg(ctx,specs,n_specs,"resource-id",TOULMIN_VALUE_STRING,&id);
    if (!err) err = toulmin_opt_arg(ctx,specs,n_specs,"owners",TOULMIN_VALUE_MAP,&owners);
    for (size_t i=0; !err && i<toulmin_value_len(owners); i++)
        if (toulmin_value_kind_of(toulmin_value_map_value_at(owners,i)) != TOULMIN_VALUE_MAP)
            err = toulmin_errorf("invalid owner map");
    toulmin_specs_get(ctx,specs,n_specs,"claim",&claims);
    if (toulmin_value_is_nil(claims)) { toulmin_value_release(claims); claims=toulmin_value_map(); }
    bool failed = !doc || !request || !claims;
    failed |= toulmin_value_map_set(request,"action",action) != TOULMIN_OK;
    failed |= toulmin_value_map_set(request,"resource",resource) != TOULMIN_OK;
    failed |= toulmin_value_map_set(request,"resource_id",id?id:toulmin_value_string("")) != TOULMIN_OK;
    failed |= toulmin_value_map_set(request,"claims",claims) != TOULMIN_OK;
    failed |= toulmin_value_map_set(doc,"request",request) != TOULMIN_OK;
    failed |= toulmin_value_map_set(doc,"owners",owners?owners:toulmin_value_map()) != TOULMIN_OK;
    if (!err && failed) err=toulmin_errorf("OPA input failure");
    if (!err) err=evaluate(path,doc);
    toulmin_value_release(doc);
    if (err || failed) { *out_verdict=-1; *out_evidence=toulmin_value_error(err); }
    return TOULMIN_OK;
}
