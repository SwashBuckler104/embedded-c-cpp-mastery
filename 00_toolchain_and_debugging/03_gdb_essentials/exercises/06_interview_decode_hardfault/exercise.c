#include <string.h>

#include "api.h"

void decode_fault(const fault_regs_t *regs, const exc_frame_t *frame, fault_report_t *out) {
    /* TODO */
    (void)regs;
    (void)frame;
    memset(out, 0, sizeof *out);
}
