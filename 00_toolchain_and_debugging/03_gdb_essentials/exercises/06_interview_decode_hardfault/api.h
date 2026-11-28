#ifndef HARDFAULT_API_H
#define HARDFAULT_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
} exc_frame_t;
typedef struct {
    uint32_t cfsr, hfsr, mmfar, bfar;
} fault_regs_t;
#define FAULT_MAX_REASONS 20
typedef struct {
    const char *reasons[FAULT_MAX_REASONS];
    size_t count;
    bool has_fault_address;
    uint32_t fault_address;
    uint32_t pc, lr;
    bool thumb_bit_clear;
} fault_report_t;
void decode_fault(const fault_regs_t *regs, const exc_frame_t *frame, fault_report_t *out);
#endif
