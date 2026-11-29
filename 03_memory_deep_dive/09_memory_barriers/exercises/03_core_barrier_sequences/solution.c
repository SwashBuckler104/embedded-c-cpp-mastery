#include "api.h"

void fpu_enable(void) {
    reg_write(SCB_CPACR, reg_read(SCB_CPACR) | (0xFu << 20)); /* CP10, CP11: full access */
    cpu_dsb();                                                /* the write has completed... */
    cpu_isb();                                                /* ...and later instructions see it */
}

void mpu_enable(void) {
    reg_write(MPU_CTRL, MPU_CTRL_PRIVDEFENA | MPU_CTRL_ENABLE);
    cpu_dsb();
    cpu_isb();
}

void idle_sleep(void) {
    cpu_dsb(); /* finish outstanding accesses before the clocks stop */
    cpu_wfi();
}

void dma_kick(dma_desc_t *desc, uint32_t src, uint32_t dst, uint32_t len) {
    mem_write32(&desc->src, src);
    mem_write32(&desc->dst, dst);
    mem_write32(&desc->len, len);
    mem_write32(&desc->ctrl, 1u);
    cpu_dmb(); /* the descriptor is observable before the doorbell */
    reg_write(DMA_DOORBELL, 1u);
}

void enter_unprivileged_thread(uint32_t psp_top) {
    cpu_set_psp(psp_top);
    cpu_set_control(3u);
    cpu_isb(); /* instructions after MSR CONTROL use the new stack and privilege */
}

void run_from_ram(uint32_t *dst, const uint32_t *src, size_t words, uint32_t entry) {
    for (size_t i = 0; i < words; i++) {
        mem_write32(&dst[i], src[i]);
    }
    cpu_dsb(); /* the code is in RAM... */
    cpu_isb(); /* ...and nothing stale is left in the pipeline */
    cpu_jump(entry);
}
