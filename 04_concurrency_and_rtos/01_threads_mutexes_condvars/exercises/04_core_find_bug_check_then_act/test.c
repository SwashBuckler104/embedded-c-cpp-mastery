#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

#include "api.h"
#include "emb_test.h"

static void *client(void *arg) {
    (void)arg;
    for (uint32_t round = 0; round < 3; round++) {
        for (uint32_t id = 1; id <= 4; id++) {
            dev_handle_t *h = registry_get(id);
            if (h == NULL || h->id != id) {
                return (void *)1;
            }
        }
    }
    return NULL;
}

TEST(each_device_created_exactly_once) {
    registry_reset();
    pthread_t t[8];
    for (int i = 0; i < 8; i++) {
        pthread_create(&t[i], NULL, client, NULL);
    }
    int bad = 0;
    for (int i = 0; i < 8; i++) {
        void *r = NULL;
        pthread_join(t[i], &r);
        bad += (r != NULL);
    }
    CHECK_EQ(bad, 0);
    CHECK_EQ(registry_creations(), 4);
}
