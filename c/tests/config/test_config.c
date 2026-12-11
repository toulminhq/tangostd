#define _POSIX_C_SOURCE 200809L
#include <tangostd/config.h>

#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "test.h"

/* must_get(key)를 자식 프로세스에서 불러 abort(SIGABRT)로 끝나는지 보고, stderr 첫 줄을 msg에 담는다
   (Go의 recover() != nil 확인 대응) */
static bool must_get_aborts(const char *key, char *msg, size_t cap) {
    int fd[2];
    if (pipe(fd) != 0) return false;
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) return false;
    if (pid == 0) {
        close(fd[0]);
        dup2(fd[1], 2);
        tangostd_config_must_get(key);
        _exit(0);
    }
    close(fd[1]);
    size_t n = 0;
    ssize_t r;
    while (n + 1 < cap && (r = read(fd[0], msg + n, cap - 1 - n)) > 0) n += (size_t)r;
    msg[n] = '\0';
    close(fd[0]);
    int st = 0;
    if (waitpid(pid, &st, 0) != pid) return false;
    return WIFSIGNALED(st) && WTERMSIG(st) == SIGABRT;
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_config_funcs, "src/config");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestGetEnv */
static void test_get_env(void) {
    setenv("TEST_CONFIG_GET_ENV", "hello", 1);
    ASSERT_STR_EQ(tangostd_config_get("TEST_CONFIG_GET_ENV"), "hello");
    ASSERT_STR_EQ(tangostd_config_get("TEST_CONFIG_GET_ENV_UNSET"), "");
    unsetenv("TEST_CONFIG_GET_ENV");
}

/* TestMustGetEnv */
static void test_must_get_env(void) {
    char msg[128];
    setenv("TEST_CONFIG_MUST_ENV", "value", 1);
    ASSERT_STR_EQ(tangostd_config_must_get("TEST_CONFIG_MUST_ENV"), "value");
    setenv("TEST_CONFIG_MUST_ENV", "", 1);
    ASSERT_TRUE(must_get_aborts("TEST_CONFIG_MUST_ENV", msg, sizeof msg));
    ASSERT_STR_EQ(msg, "required env var not set: TEST_CONFIG_MUST_ENV\n");
    unsetenv("TEST_CONFIG_MUST_ENV");
}

/* TestGetEmpty */
static void test_get_empty(void) {
    unsetenv("TEST_CONFIG_MISSING");
    ASSERT_STR_EQ(tangostd_config_get("TEST_CONFIG_MISSING"), "");
}

/* TestGet */
static void test_get(void) {
    setenv("TEST_CONFIG_KEY", "hello", 1);
    ASSERT_STR_EQ(tangostd_config_get("TEST_CONFIG_KEY"), "hello");
    unsetenv("TEST_CONFIG_KEY");
}

/* TestMustGetPanics */
static void test_must_get_panics(void) {
    char msg[128];
    unsetenv("TEST_CONFIG_PANIC");
    ASSERT_TRUE(must_get_aborts("TEST_CONFIG_PANIC", msg, sizeof msg));
    ASSERT_STR_EQ(msg, "required env var not set: TEST_CONFIG_PANIC\n");
}

/* TestMustGet */
static void test_must_get(void) {
    setenv("TEST_CONFIG_MUST", "value", 1);
    ASSERT_STR_EQ(tangostd_config_must_get("TEST_CONFIG_MUST"), "value");
    unsetenv("TEST_CONFIG_MUST");
}

void run_tests(void) {
    test_funcs();
    test_get_env();
    test_must_get_env();
    test_get_empty();
    test_get();
    test_must_get_panics();
    test_must_get();
}
