#ifndef OWNERSHIP_API_H
#define OWNERSHIP_API_H
#include <stdbool.h>
#include <stdint.h>

/* Zero-copy frame pipeline: frames are never copied; ownership of each buffer moves instead.
 *
 *   FREE ──camera_acquire──► CAMERA ──camera_done──► READY ──cpu_take──► CPU ──cpu_done──► ACCEL
 *    ▲                                                 │                                     │
 *    │                              (camera_acquire drops the oldest READY frame             │
 *    │                               if no buffer is FREE: the camera never waits)           │
 *    └──────────────────────────────────── accel_done ◄──────────────────────────────────────┘
 */
#define NBUF 4

typedef enum { BUF_FREE, BUF_CAMERA, BUF_READY, BUF_CPU, BUF_ACCEL } buf_state_t;

typedef struct {
    buf_state_t state[NBUF];
    uint32_t seq[NBUF];  /* order in which READY frames were completed */
    uint32_t next_seq;
    uint32_t dropped;    /* READY frames recycled because the camera needed a buffer */
} frame_pool_t;

void pool_init(frame_pool_t *p);
/* A buffer for the camera to fill: a FREE one (lowest index first), else the OLDEST READY frame
 * (counted as dropped). -1 if every buffer is in CAMERA, CPU or ACCEL. */
int pool_camera_acquire(frame_pool_t *p);
/* Each of these moves buffer `id` along one arrow. If `id` is out of range or not in the state
 * the arrow starts from, they return false and change nothing. */
bool pool_camera_done(frame_pool_t *p, int id); /* CAMERA -> READY */
bool pool_cpu_done(frame_pool_t *p, int id);    /* CPU -> ACCEL */
bool pool_accel_done(frame_pool_t *p, int id);  /* ACCEL -> FREE */
/* The oldest READY frame, moved to CPU; -1 if none. */
int pool_cpu_take(frame_pool_t *p);
unsigned pool_count(const frame_pool_t *p, buf_state_t s);
#endif
