/*
 * emb/compiler.h - tiny compiler helpers shared by examples and tests.
 * Nothing here is lesson material; lessons explain these where they matter.
 */
#ifndef EMB_COMPILER_H
#define EMB_COMPILER_H

/* Silence "unused" warnings for intentionally ignored values. */
#define EMB_UNUSED(x) ((void)(x))

/* Keep a function out of line so its behaviour is visible in a demo. */
#define EMB_NOINLINE __attribute__((noinline))

/* Compiler-only barrier: the optimiser may not move memory accesses across it
 * and must assume any memory may have changed. Emits no instruction. */
#define EMB_COMPILER_BARRIER() __asm__ __volatile__("" ::: "memory")

/* Make the optimiser forget what it knows about a value (defeats constant
 * folding in demos without changing the value). */
#define EMB_LAUNDER_VALUE(v) __asm__ __volatile__("" : "+r"(v))

/* EMB_HAVE_ASAN is defined when AddressSanitizer is compiled in (GCC sets
 * __SANITIZE_ADDRESS__, Clang reports it through __has_feature). Tests use it
 * to allocate exact-size buffers under ASan and guard regions otherwise. */
#if defined(__SANITIZE_ADDRESS__)
#define EMB_HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define EMB_HAVE_ASAN 1
#endif
#endif

#endif /* EMB_COMPILER_H */
