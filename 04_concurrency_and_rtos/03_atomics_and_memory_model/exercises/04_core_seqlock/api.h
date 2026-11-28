#ifndef SEQLOCK_API_H
#define SEQLOCK_API_H
#include <stdatomic.h>
#include <stdint.h>
typedef struct {
    int32_t x_mm, y_mm, yaw_mrad;
    uint32_t stamp;
} pose_t;
typedef struct {
    atomic_uint seq;
    atomic_int x_mm, y_mm, yaw_mrad;
    atomic_uint stamp;
} seqlock_pose_t;
void seqlock_init(seqlock_pose_t *s);
void pose_write(seqlock_pose_t *s, const pose_t *p);
void pose_read(seqlock_pose_t *s, pose_t *out);
#endif
