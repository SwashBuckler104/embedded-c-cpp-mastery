#ifndef TRIPLE_BUF_API_H
#define TRIPLE_BUF_API_H
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    float waypoints[16];
    uint32_t seq;
} traj_t;
typedef struct {
    traj_t slot[3];
    atomic_uint middle;
    unsigned back;
    unsigned front;
} triple_buf_t;
void tb_init(triple_buf_t *t);
traj_t *tb_back(triple_buf_t *t);
void tb_publish(triple_buf_t *t);
const traj_t *tb_read(triple_buf_t *t, bool *fresh);
#endif
