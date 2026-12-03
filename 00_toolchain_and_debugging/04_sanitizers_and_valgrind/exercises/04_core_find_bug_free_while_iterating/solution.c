/*
 * Solution 04 - Find the bug: freeing list nodes while walking the list
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <sanitizer/asan_interface.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* HAVE_ASAN is 1 when AddressSanitizer is compiled in. */
#if defined(__SANITIZE_ADDRESS__)
#define HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAVE_ASAN 1
#endif
#endif

typedef struct vehicle {
    uint32_t id;
    uint32_t last_seen_ms;
    struct vehicle *next;
} vehicle_t;

/* ===================== SOLUTION ===================== */

#ifdef HAVE_ASAN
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

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_prune_none_and_one(void) {
    track_pool_reset();
    vehicle_t *head = NULL;
    track_add(&head, 1, 1000);
    track_add(&head, 2, 2000);
    track_add(&head, 3, 3000);
    check_eq((uintmax_t)prune_stale(&head, 500), 0, __LINE__);
    check_eq((uintmax_t)prune_stale(&head, 1500), 1, __LINE__);
    check_eq((uintmax_t)track_count(head), 2, __LINE__);
}

static void test_prune_consecutive_stale_nodes(void) {
    track_pool_reset();
    vehicle_t *head = NULL;
    /* the list is built at the front, so it reads 5 4 3 2 1 */
    track_add(&head, 1, 100);
    track_add(&head, 2, 9000);
    track_add(&head, 3, 200);
    track_add(&head, 4, 300);
    track_add(&head, 5, 400);
    check_eq((uintmax_t)prune_stale(&head, 1000), 4, __LINE__);
    if (!check(head != NULL, __LINE__)) return;
    check_eq((uintmax_t)head->id, 2, __LINE__);
    check(head->next == NULL, __LINE__);
}

static void test_prune_everything_and_reuse_the_pool(void) {
    track_pool_reset();
    vehicle_t *head = NULL;
    for (uint32_t i = 0; i < 8; i++) {
        check(track_add(&head, i, i) != NULL, __LINE__);
    }
    check(track_add(&head, 99, 99) == NULL, __LINE__); /* pool exhausted */
    check_eq((uintmax_t)prune_stale(&head, 100), 8, __LINE__);
    check(head == NULL, __LINE__);
    for (uint32_t i = 0; i < 8; i++) {
        check(track_add(&head, i, 500) != NULL, __LINE__); /* all blocks came back */
    }
    check_eq((uintmax_t)track_count(head), 8, __LINE__);
}

int main(void) {
    run("prune none and one", test_prune_none_and_one);
    run("prune consecutive stale nodes", test_prune_consecutive_stale_nodes);
    run("prune everything and reuse the pool", test_prune_everything_and_reuse_the_pool);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
