/* Runs the snippet from the README. The constructors run before the test
 * harness's main; the rest runs in a forked child, which exits so that the
 * atexit handlers and destructors run, and sends every line through a pipe. */
#define _POSIX_C_SOURCE 200809L
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "emb_test.h"

static char g_early_out[128]; /* lines printed before the pipe exists */
static size_t g_early_len;
static int g_pipe_fd = -1;

__attribute__((format(printf, 1, 2))) static void out(const char *fmt, ...);
static void out(const char *fmt, ...) {
    char line[64];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n <= 0 || (size_t)n >= sizeof line) {
        return;
    }
    if (g_pipe_fd >= 0) {
        ssize_t w = write(g_pipe_fd, line, (size_t)n);
        (void)w;
    } else if (g_early_len + (size_t)n < sizeof g_early_out) {
        memcpy(g_early_out + g_early_len, line, (size_t)n);
        g_early_len += (size_t)n;
    }
}

/* ---- the snippet, with printf replaced by out ---- */
static int g_value = 5;

__attribute__((constructor(200))) static void late(void) { out("late %d\n", g_value); g_value += 1; }
__attribute__((constructor(101))) static void early(void) { out("early %d\n", g_value); g_value *= 2; }
__attribute__((constructor)) static void plain(void) { out("plain %d\n", g_value); }
__attribute__((destructor(101))) static void d101(void) { out("d101\n"); }
__attribute__((destructor(200))) static void d200(void) { out("d200\n"); }

static void bye1(void) { out("bye1\n"); }
static void bye2(void) { out("bye2\n"); }

static int snippet_main(void) {
    out("main %d\n", g_value);
    atexit(bye1);
    atexit(bye2);
    return 0;
}
/* ---- end of snippet ---- */

TEST(predict_init_order) {
    int fds[2];
    REQUIRE(pipe(fds) == 0);
    fflush(NULL);
    pid_t pid = fork();
    REQUIRE(pid >= 0);
    if (pid == 0) {
        close(fds[0]);
        g_pipe_fd = fds[1];
        ssize_t w = write(g_pipe_fd, g_early_out, g_early_len);
        (void)w;
        exit(snippet_main());
    }
    close(fds[1]);
    char buf[256];
    size_t len = 0;
    ssize_t r;
    while ((r = read(fds[0], buf + len, sizeof buf - 1 - len)) > 0) {
        len += (size_t)r;
    }
    close(fds[0]);
    buf[len] = '\0';
    int status = 0;
    REQUIRE(waitpid(pid, &status, 0) == pid);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    CHECK_ANSWER_TEXT(buf);
}
