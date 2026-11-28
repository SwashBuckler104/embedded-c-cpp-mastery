#ifndef PI_Q16_API_H
#define PI_Q16_API_H
#include <stdint.h>
#define Q16(x) ((int32_t)((x) * 65536.0))
typedef struct {
    int32_t kp, ki;
    int32_t out_min, out_max;
    int32_t integ;
} pi_q16_t;
void pi_init(pi_q16_t *c, int32_t kp, int32_t ki, int32_t out_min, int32_t out_max);
int32_t pi_step(pi_q16_t *c, int32_t setpoint, int32_t measured);
void pi_reset(pi_q16_t *c);
#endif
