/*
 * register_map.c - a peripheral's registers as a C struct, the way CMSIS headers do it
 *
 * A struct whose layout matches the datasheet's offset table (reserved gaps
 * included), _Pos/_Msk macros for each field, and a cast of the base address.
 * _Static_asserts turn a wrong offset into a build error.
 *
 * On a PC there is no peripheral at 0x40000000, so this program points the
 * same struct type at a block of RAM.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g register_map.c -o register_map && ./register_map
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* A general-purpose timer, offsets from its datasheet:
 *   0x00 CR1   0x04 CR2   0x08-0x0F reserved   0x10 SR   0x14 EGR
 *   0x24 CNT   0x28 PSC   0x2C ARR   0x34-0x40 CCR1..CCR4 */
typedef struct {
    volatile uint32_t CR1;         /* 0x00 control 1 */
    volatile uint32_t CR2;         /* 0x04 control 2 */
    uint32_t RESERVED0[2];         /* 0x08-0x0F: keeps the following offsets right */
    volatile uint32_t SR;          /* 0x10 status, write 0 to clear (rc_w0) */
    volatile uint32_t EGR;         /* 0x14 event generation, write-only */
    uint32_t RESERVED1[3];         /* 0x18-0x23 */
    volatile uint32_t CNT;         /* 0x24 counter */
    volatile uint32_t PSC;         /* 0x28 prescaler */
    volatile uint32_t ARR;         /* 0x2C auto-reload */
    uint32_t RESERVED2;            /* 0x30 */
    volatile uint32_t CCR[4];      /* 0x34-0x40 capture/compare 1..4 */
} tim_regs_t;

_Static_assert(offsetof(tim_regs_t, SR) == 0x10, "SR offset");
_Static_assert(offsetof(tim_regs_t, CNT) == 0x24, "CNT offset");
_Static_assert(offsetof(tim_regs_t, CCR) == 0x34, "CCR offset");
_Static_assert(sizeof(tim_regs_t) == 0x44, "register block size");

/* Field macros in the CMSIS naming style: position and mask per field. */
#define TIM_CR1_CEN_Pos 0u
#define TIM_CR1_CEN_Msk (1u << TIM_CR1_CEN_Pos) /* counter enable */
#define TIM_CR1_DIR_Pos 4u
#define TIM_CR1_DIR_Msk (1u << TIM_CR1_DIR_Pos) /* 1 = count down */
#define TIM_CR1_CKD_Pos 8u
#define TIM_CR1_CKD_Msk (3u << TIM_CR1_CKD_Pos) /* clock division, 2 bits */
#define TIM_SR_UIF_Msk (1u << 0)                /* update interrupt flag */

/* On target:  #define TIM2 ((tim_regs_t *)0x40000000u)  */

static void tim_start_periodic(tim_regs_t *t, uint32_t psc, uint32_t arr) {
    t->CR1 &= ~TIM_CR1_CEN_Msk; /* stop before reconfiguring */
    t->PSC = psc;
    t->ARR = arr;
    t->CR1 = (t->CR1 & ~(TIM_CR1_DIR_Msk | TIM_CR1_CKD_Msk)) | (2u << TIM_CR1_CKD_Pos);
    t->SR = ~TIM_SR_UIF_Msk; /* rc_w0: writing 0 clears UIF, writing 1 leaves others alone */
    t->CR1 |= TIM_CR1_CEN_Msk; /* enable last */
}

int main(void) {
    static tim_regs_t fake; /* RAM standing in for the peripheral */
    memset((void *)&fake, 0, sizeof fake);
    fake.SR = TIM_SR_UIF_Msk | 0x2u;
    tim_start_periodic(&fake, 83, 999); /* 84 MHz / (83 + 1) / (999 + 1) = 1 kHz */
    printf("PSC = %u, ARR = %u   (84 MHz / 84 / 1000 = 1 kHz)\n", (unsigned)fake.PSC,
           (unsigned)fake.ARR);
    printf("CR1 = 0x%03X   (CKD = 2 in bits 9:8, CEN in bit 0)\n", (unsigned)fake.CR1);
    printf("SR & UIF = %u   (cleared by writing 0 to it)\n", (unsigned)(fake.SR & TIM_SR_UIF_Msk));
    printf("&CCR[2] is at offset 0x%02X   (0x34 + 2 * 4)\n",
           (unsigned)((uintptr_t)&fake.CCR[2] - (uintptr_t)&fake));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   PSC = 83, ARR = 999   (84 MHz / 84 / 1000 = 1 kHz)
 *   CR1 = 0x201   (CKD = 2 in bits 9:8, CEN in bit 0)
 *   SR & UIF = 0   (cleared by writing 0 to it)
 *   &CCR[2] is at offset 0x3C   (0x34 + 2 * 4)
 */
