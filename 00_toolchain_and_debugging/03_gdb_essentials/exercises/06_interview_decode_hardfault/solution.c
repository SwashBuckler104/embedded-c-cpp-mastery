#include <string.h>

#include "api.h"

enum { REG_HFSR, REG_CFSR };

static const struct {
    uint8_t reg;
    uint8_t bit;
    const char *name;
} kBits[] = {
    {REG_HFSR, 30, "FORCED"},     {REG_HFSR, 1, "VECTTBL"},      {REG_CFSR, 0, "IACCVIOL"},
    {REG_CFSR, 1, "DACCVIOL"},    {REG_CFSR, 3, "MUNSTKERR"},    {REG_CFSR, 4, "MSTKERR"},
    {REG_CFSR, 8, "IBUSERR"},     {REG_CFSR, 9, "PRECISERR"},    {REG_CFSR, 10, "IMPRECISERR"},
    {REG_CFSR, 11, "UNSTKERR"},   {REG_CFSR, 12, "STKERR"},      {REG_CFSR, 16, "UNDEFINSTR"},
    {REG_CFSR, 17, "INVSTATE"},   {REG_CFSR, 18, "INVPC"},       {REG_CFSR, 19, "NOCP"},
    {REG_CFSR, 24, "UNALIGNED"},  {REG_CFSR, 25, "DIVBYZERO"},
};

#define CFSR_MMARVALID (1u << 7)
#define CFSR_BFARVALID (1u << 15)
#define XPSR_T (1u << 24)

void decode_fault(const fault_regs_t *regs, const exc_frame_t *frame, fault_report_t *out) {
    memset(out, 0, sizeof *out);
    for (size_t i = 0; i < sizeof kBits / sizeof kBits[0]; i++) {
        uint32_t value = kBits[i].reg == REG_HFSR ? regs->hfsr : regs->cfsr;
        if ((value & (1u << kBits[i].bit)) != 0u && out->count < FAULT_MAX_REASONS) {
            out->reasons[out->count++] = kBits[i].name;
        }
    }
    if (regs->cfsr & CFSR_MMARVALID) {
        out->has_fault_address = true;
        out->fault_address = regs->mmfar;
    } else if (regs->cfsr & CFSR_BFARVALID) {
        out->has_fault_address = true;
        out->fault_address = regs->bfar;
    }
    out->pc = frame->pc;
    out->lr = frame->lr;
    out->thumb_bit_clear = (frame->xpsr & XPSR_T) == 0u;
}
