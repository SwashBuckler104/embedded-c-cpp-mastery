#include <string.h>

#include "api.h"
#include "emb/compiler.h"

#ifdef EMB_HAVE_ASAN
#include <sanitizer/asan_interface.h>
#define POISON(p, n) ASAN_POISON_MEMORY_REGION((p), (n))
#define UNPOISON(p, n) ASAN_UNPOISON_MEMORY_REGION((p), (n))
#else
#define POISON(p, n) ((void)(p), (void)(n))
#define UNPOISON(p, n) ((void)(p), (void)(n))
#endif

/* --- provided: a fixed-block pool with debug fill and ASan poisoning --- */
#define POOL_BLOCKS 8
static vehicle_t g_blocks[POOL_BLOCKS];
static unsigned char g_used[POOL_BLOCKS];

void track_pool_reset(void) {
    memset(g_used, 0, sizeof g_used);
    UNPOISON(g_blocks, sizeof g_blocks); /* may still be poisoned from an earlier use */
    memset(g_blocks, 0xDD, sizeof g_blocks);
    POISON(g_blocks, sizeof g_blocks);
}

static vehicle_t *pool_alloc(void) {
    for (int i = 0; i < POOL_BLOCKS; i++) {
        if (!g_used[i]) {
            g_used[i] = 1;
            UNPOISON(&g_blocks[i], sizeof g_blocks[i]);
            return &g_blocks[i];
        }
    }
    return NULL;
}

static void pool_free(vehicle_t *v) {
    g_used[v - g_blocks] = 0;
    memset(v, 0xDD, sizeof *v); /* stale pointers now read 0xDDDDDDDD... */
    POISON(v, sizeof *v);       /* ...or trip ASan */
}

vehicle_t *track_add(vehicle_t **head, uint32_t id, uint32_t now_ms) {
    vehicle_t *v = pool_alloc();
    if (v != NULL) {
        *v = (vehicle_t){id, now_ms, *head};
        *head = v;
    }
    return v;
}

size_t track_count(const vehicle_t *head) {
    size_t n = 0;
    for (; head != NULL; head = head->next) {
        n++;
    }
    return n;
}

size_t prune_stale(vehicle_t **head, uint32_t cutoff_ms) {
    /* Bug was: the loop's n = n->next ran after pool_free(n), reading a freed
     * block. Unlink through a pointer to the link, and never touch a node
     * after freeing it. */
    size_t removed = 0;
    vehicle_t **link = head;
    while (*link != NULL) {
        vehicle_t *n = *link;
        if (n->last_seen_ms < cutoff_ms) {
            *link = n->next;
            pool_free(n);
            removed++;
        } else {
            link = &n->next;
        }
    }
    return removed;
}
