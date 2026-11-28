#ifndef ADC_REGS_H
#define ADC_REGS_H
#include <stdint.h>

/* TODO: this layout ignores the reserved gaps and the 16-bit registers. */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMPR;
    volatile uint16_t HTR;
    volatile uint16_t LTR;
    volatile uint32_t SQR[3];
    volatile const uint32_t DR;
} adc_regs_t;

#endif
