/*
 * The barrier sequences a Cortex-M4 firmware needs, as they appear in real
 * code (CMSIS spells the barriers __DMB(), __DSB(), __ISB()). Built by the
 * arm-cross preset only; disassemble with
 *   arm-none-eabi-objdump -d build/arm-cross/.../barrier_demo_cm4.elf
 */
#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))
#define SCB_CPACR REG32(0xE000ED88u)
#define MPU_CTRL REG32(0xE000ED94u)
#define TIM2_SR REG32(0x40000010u)
#define TIM2_DIER REG32(0x4000000Cu)

static inline void dmb(void) { __asm__ volatile("dmb" ::: "memory"); }
static inline void dsb(void) { __asm__ volatile("dsb" ::: "memory"); }
static inline void isb(void) { __asm__ volatile("isb" ::: "memory"); }
static inline void wfi(void) { __asm__ volatile("wfi"); }

/* FPU on: the CPACR write must complete (DSB) and the pipeline refetch (ISB) before any
 * floating-point instruction. */
void fpu_enable(void) {
    SCB_CPACR |= 0xFu << 20; /* CP10 and CP11 full access */
    dsb();
    isb();
}

/* MPU on: the new permissions must apply to the very next instruction fetch and access. */
void mpu_enable(void) {
    MPU_CTRL = (1u << 2) | 1u; /* PRIVDEFENA | ENABLE */
    dsb();
    isb();
}

/* An interrupt handler: the flag clear must reach the peripheral before exception return,
 * or the still-pending flag re-triggers the handler. (On a real part this function sits in the
 * device part of the vector table; the minimal startup file used here lists only the 16 core
 * exceptions, so the handler is compiled to show its code but never called.) */
volatile uint32_t g_ticks;
void TIM2_IRQHandler(void) {
    g_ticks++;
    TIM2_SR = ~1u; /* clear UIF (write 0 to clear) */
    dsb();
}

/* DMA descriptor in normal memory, then the doorbell: the descriptor must be visible to the
 * DMA engine before it's told to start. */
typedef struct {
    uint32_t src, dst, len, ctrl;
} dma_desc_t;
static dma_desc_t s_desc;
void dma_kick(uint32_t src, uint32_t dst, uint32_t len) {
    s_desc = (dma_desc_t){src, dst, len, 1u};
    dmb();
    REG32(0x40026000u) = (uint32_t)(uintptr_t)&s_desc; /* doorbell (illustrative address) */
}

/* Idle: finish outstanding memory accesses before sleeping. */
void idle(void) {
    dsb();
    wfi();
}

int main(void) {
    fpu_enable();
    mpu_enable();
    TIM2_DIER = 1u;
    dma_kick(0x20000000u, 0x20001000u, 64u);
    for (;;) {
        idle();
    }
}
