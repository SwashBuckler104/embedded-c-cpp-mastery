#ifndef BARRIER_SEQ_API_H
#define BARRIER_SEQ_API_H
#include <stddef.h>
#include <stdint.h>

#define SCB_CPACR 0xE000ED88u
#define MPU_CTRL 0xE000ED94u
#define MPU_CTRL_ENABLE 0x1u
#define MPU_CTRL_PRIVDEFENA 0x4u
#define DMA_DOORBELL 0x40026000u

typedef struct {
    uint32_t src, dst, len, ctrl;
} dma_desc_t;

void fpu_enable(void);
void mpu_enable(void);
void idle_sleep(void);
void dma_kick(dma_desc_t *desc, uint32_t src, uint32_t dst, uint32_t len);
void enter_unprivileged_thread(uint32_t psp_top);
void run_from_ram(uint32_t *dst, const uint32_t *src, size_t words, uint32_t entry);

/* Provided by the platform (mocked by the test). */
uint32_t reg_read(uint32_t addr);
void reg_write(uint32_t addr, uint32_t value);
void mem_write32(uint32_t *p, uint32_t value);
void cpu_dmb(void);
void cpu_dsb(void);
void cpu_isb(void);
void cpu_wfi(void);
void cpu_set_psp(uint32_t value);
void cpu_set_control(uint32_t value);
void cpu_jump(uint32_t address);
#endif
