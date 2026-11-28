/*
 * emb/nested_cmake.h - helpers for tests that configure, build and run a
 * small stand-alone CMake project (the CMake topic of module 00).
 *
 * Define _POSIX_C_SOURCE 200809L before including any header in the test
 * file: these helpers use mkdtemp() and popen().
 */
#ifndef EMB_NESTED_CMAKE_H
#define EMB_NESTED_CMAKE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Directory containing the given source file (pass __FILE__). */
static inline void emb_dir_of(const char *file, char *out, size_t cap) {
    if ((size_t)snprintf(out, cap, "%s", file) >= cap) {
        out[0] = '\0'; /* too long: the caller's checks will fail visibly */
        return;
    }
    char *slash = strrchr(out, '/');
    if (slash != NULL) {
        *slash = '\0';
    }
}

/* A fresh temporary build directory, or "" on failure. */
static inline void emb_make_build_dir(char *out, size_t cap) {
    const char *base = getenv("TMPDIR");
    snprintf(out, cap, "%s/emb_cmake_XXXXXX", base != NULL && base[0] != '\0' ? base : "/tmp");
    if (mkdtemp(out) == NULL) {
        out[0] = '\0';
    }
}

/* Run a shell command; capture up to cap-1 bytes of combined output.
 * Returns the exit status (0 = success), or -1 if it could not run. */
static inline int emb_run(const char *cmd, char *out, size_t cap) {
    char full[4200];
    int len = snprintf(full, sizeof full, "%s 2>&1", cmd);
    if (len < 0 || (size_t)len >= sizeof full) {
        return -1; /* command too long: refuse rather than run a truncated one */
    }
    FILE *p = popen(full, "r");
    if (p == NULL) {
        return -1;
    }
    size_t n = 0;
    if (cap > 0) {
        n = fread(out, 1, cap - 1, p);
        out[n] = '\0';
    }
    char sink[256];
    while (fread(sink, 1, sizeof sink, p) > 0) {
    }
    int status = pclose(p);
    return status == 0 ? 0 : (status < 0 ? -1 : 1);
}

/* Configure (with extra -D options), build, and leave the build tree in
 * build_dir. Prints the tool output on failure. Returns 0 on success. */
static inline int emb_cmake_build(const char *src_dir, const char *build_dir, const char *defs) {
    char cmd[4096];
    char log[16384];
    int len = snprintf(cmd, sizeof cmd, "cmake -S '%s' -B '%s' %s && cmake --build '%s'", src_dir,
                       build_dir, defs != NULL ? defs : "", build_dir);
    if (len < 0 || (size_t)len >= sizeof cmd) {
        return -1;
    }
    int rc = emb_run(cmd, log, sizeof log);
    if (rc != 0) {
        fprintf(stderr, "---- cmake output ----\n%s\n----------------------\n", log);
    }
    return rc;
}

#endif /* EMB_NESTED_CMAKE_H */
