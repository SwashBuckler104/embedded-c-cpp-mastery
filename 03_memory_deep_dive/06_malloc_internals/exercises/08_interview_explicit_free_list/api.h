#ifndef MM_API_H
#define MM_API_H
#include <stdbool.h>
#include <stddef.h>
/* mem: 8-byte aligned, len: multiple of 8, 32 <= len <= 4 GiB. false otherwise. */
bool mm_init(void *mem, size_t len);
void *mm_malloc(size_t size);   /* 8-byte aligned payload, NULL for 0 or no fit */
void mm_free(void *p);          /* NULL is a no-op */
size_t mm_largest_free(void);   /* largest payload a single mm_malloc could return now */
size_t mm_free_list_length(void);
size_t mm_free_block_count(void);
#endif
