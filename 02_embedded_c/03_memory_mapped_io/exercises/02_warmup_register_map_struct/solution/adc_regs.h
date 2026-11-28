#ifndef ADC_REGS_H
#define ADC_REGS_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    volatile uint32_t SR;       /* 0x00 status (rc_w0) */
    volatile uint32_t CR1;      /* 0x04 */
    volatile uint32_t CR2;      /* 0x08 */
    volatile uint32_t SMPR;     /* 0x0C */
    uint32_t RESERVED0[4];      /* 0x10-0x1F */
    volatile uint16_t HTR;      /* 0x20 */
    uint16_t RESERVED1;         /* 0x22 */
    volatile uint16_t LTR;      /* 0x24 */
    uint16_t RESERVED2;         /* 0x26 */
    volatile uint32_t SQR[3];   /* 0x28-0x33 */
    uint32_t RESERVED3[6];      /* 0x34-0x4B */
    volatile const uint32_t DR; /* 0x4C read-only */
} adc_regs_t;

_Static_assert(offsetof(adc_regs_t, HTR) == 0x20, "HTR");
_Static_assert(offsetof(adc_regs_t, LTR) == 0x24, "LTR");
_Static_assert(offsetof(adc_regs_t, SQR) == 0x28, "SQR");
_Static_assert(offsetof(adc_regs_t, DR) == 0x4C, "DR");
_Static_assert(sizeof(adc_regs_t) == 0x50, "size");

#endif
