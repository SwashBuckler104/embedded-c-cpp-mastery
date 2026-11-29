#include "api.h"
#include "emb_test.h"

TEST(one_frame_through_the_pipeline) {
    frame_pool_t p;
    pool_init(&p);
    const int b = pool_camera_acquire(&p);
    REQUIRE_EQ(b, 0);
    CHECK_EQ(pool_cpu_take(&p), -1); /* nothing READY yet */
    REQUIRE(pool_camera_done(&p, b));
    REQUIRE_EQ(pool_cpu_take(&p), b);
    REQUIRE(pool_cpu_done(&p, b));
    CHECK_EQ(pool_count(&p, BUF_ACCEL), 1u);
    REQUIRE(pool_accel_done(&p, b));
    CHECK_EQ(pool_count(&p, BUF_FREE), (unsigned)NBUF);
}

TEST(illegal_transitions_change_nothing) {
    frame_pool_t p;
    pool_init(&p);
    const int b = pool_camera_acquire(&p);
    REQUIRE(b >= 0);
    CHECK(!pool_cpu_done(&p, b));   /* CAMERA, not CPU */
    CHECK(!pool_accel_done(&p, b)); /* not ACCEL */
    CHECK(!pool_camera_done(&p, -1));
    CHECK(!pool_camera_done(&p, NBUF));
    REQUIRE(pool_camera_done(&p, b));
    CHECK(!pool_camera_done(&p, b)); /* twice */
    CHECK_EQ(pool_count(&p, BUF_READY), 1u);
    CHECK_EQ(pool_count(&p, BUF_FREE), (unsigned)NBUF - 1u);
    const int c = pool_cpu_take(&p);
    REQUIRE_EQ(c, b);
    REQUIRE(pool_cpu_done(&p, c));
    REQUIRE(pool_accel_done(&p, c));
    CHECK(!pool_accel_done(&p, c)); /* double release */
    CHECK_EQ(pool_count(&p, BUF_FREE), (unsigned)NBUF);
}

TEST(cpu_takes_frames_oldest_first) {
    frame_pool_t p;
    pool_init(&p);
    const int a = pool_camera_acquire(&p);
    const int b = pool_camera_acquire(&p);
    const int c = pool_camera_acquire(&p);
    REQUIRE(a >= 0 && b >= 0 && c >= 0);
    REQUIRE(pool_camera_done(&p, b)); /* completion order: b, c, a */
    REQUIRE(pool_camera_done(&p, c));
    REQUIRE(pool_camera_done(&p, a));
    CHECK_EQ(pool_cpu_take(&p), b);
    CHECK_EQ(pool_cpu_take(&p), c);
    CHECK_EQ(pool_cpu_take(&p), a);
}

TEST(camera_never_waits_it_drops_the_oldest_ready_frame) {
    frame_pool_t p;
    pool_init(&p);
    int ids[NBUF];
    for (int i = 0; i < NBUF; i++) {
        ids[i] = pool_camera_acquire(&p);
        REQUIRE(ids[i] >= 0);
        REQUIRE(pool_camera_done(&p, ids[i])); /* all READY: the CPU is slow */
    }
    const int reused = pool_camera_acquire(&p);
    CHECK_EQ(reused, ids[0]); /* the oldest frame is recycled */
    CHECK_EQ(p.dropped, 1u);
    REQUIRE(pool_camera_done(&p, reused));
    CHECK_EQ(pool_cpu_take(&p), ids[1]); /* the CPU gets the oldest surviving frame */
}

TEST(nothing_to_give_when_every_buffer_is_busy) {
    frame_pool_t p;
    pool_init(&p);
    for (int i = 0; i < NBUF; i++) {
        const int b = pool_camera_acquire(&p);
        REQUIRE(b >= 0);
        REQUIRE(pool_camera_done(&p, b));
        REQUIRE_EQ(pool_cpu_take(&p), b);
        if (i % 2 == 0) {
            REQUIRE(pool_cpu_done(&p, b)); /* half in ACCEL, half in CPU */
        }
    }
    CHECK_EQ(pool_camera_acquire(&p), -1); /* nothing FREE, nothing READY */
    CHECK_EQ(p.dropped, 0u);
}
