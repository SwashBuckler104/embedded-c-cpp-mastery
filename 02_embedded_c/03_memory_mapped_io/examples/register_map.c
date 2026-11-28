/*
 * register_map.c - describing a peripheral's registers in C the way CMSIS
 * device headers do: a struct whose layout matches the datasheet's offset
 * table (reserved gaps included), _Pos/_Msk field macros, and a base address
 * cast. Static asserts turn a wrong offset into a build error.
 *
 * On the host there is no peripheral at 0x40000000, so the tests point the
 * same struct type at a block of RAM.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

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

TEST(layout_matches_the_datasheet) {
    static tim_regs_t fake; /* RAM standing in for the peripheral */
    memset((void *)&fake, 0, sizeof fake);
    fake.SR = TIM_SR_UIF_Msk | 0x2u;
    tim_start_periodic(&fake, 83, 999); /* 84 MHz / 84 / 1000 = 1 kHz */
    CHECK_EQ(fake.PSC, 83);
    CHECK_EQ(fake.ARR, 999);
    CHECK_EQ(fake.CR1, TIM_CR1_CEN_Msk | (2u << TIM_CR1_CKD_Pos));
    CHECK_EQ(fake.SR & TIM_SR_UIF_Msk, 0); /* plain RAM: we see what was written */
    CHECK_EQ((uintptr_t)&fake.CCR[2] - (uintptr_t)&fake, 0x3C);
}
