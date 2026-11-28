#ifndef HOISTED_POLL_API_H
#define HOISTED_POLL_API_H
#include <stdbool.h>
#include <stdint.h>
/* Arms a 5 ms one-shot timer whose "interrupt" (SIGALRM handler) sets a done
 * flag, then spins until the flag is set or max_spins iterations pass.
 * Returns true if the flag was seen; *spins_used reports the iterations. */
bool wait_for_timer(uint64_t max_spins, uint64_t *spins_used);
#endif
