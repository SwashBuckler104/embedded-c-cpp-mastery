/*
 * filter.h - a moving-average filter behind an opaque handle
 *
 * Callers see only "struct filter" by name, never its fields: they can hold
 * and pass a filter_t *, but can't read or change its state except through
 * these functions. The layout can change without recompiling any caller.
 * Instances come from a fixed pool inside filter.c, so there's no malloc.
 */
#ifndef FILTER_H
#define FILTER_H
#include <stdint.h>

typedef struct filter filter_t; /* incomplete type: defined only in filter.c */

#define FILTER_MAX_WINDOW 16u

/* A filter averaging the last `window` samples (1..FILTER_MAX_WINDOW), or NULL if the window is
 * invalid or every pool slot is in use. */
filter_t *filter_open(uint8_t window);
void filter_close(filter_t *f);

/* Add a sample and return the current average (over the samples seen so far, until the window
 * fills). */
int32_t filter_push(filter_t *f, int32_t x);
#endif
