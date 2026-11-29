# 03 · Core · Write the barrier sequences

**Type:** implement · **Time:** 30 min

Write the system-level routines below with the barriers the architecture requires. They run
against a mock of the CMSIS layer that records every register access and barrier, so the test can
check the order. Use only the provided operations.

```c
/* provided (mocked by the test) */
uint32_t reg_read(uint32_t addr);
void reg_write(uint32_t addr, uint32_t value);
void mem_write32(uint32_t *p, uint32_t value); /* a store to normal RAM */
void cpu_dmb(void);
void cpu_dsb(void);
void cpu_isb(void);
void cpu_wfi(void);
void cpu_set_psp(uint32_t value);
void cpu_set_control(uint32_t value);
void cpu_jump(uint32_t address);
```

| Function | What it must do |
|---|---|
| `fpu_enable()` | set bits 20-23 of `SCB_CPACR` (read-modify-write); then the FPU must be usable by the very next instruction |
| `mpu_enable()` | write `MPU_CTRL = MPU_CTRL_PRIVDEFENA \| MPU_CTRL_ENABLE`; then the new permissions must apply to the next instruction |
| `idle_sleep()` | complete all outstanding memory accesses, then `WFI` |
| `dma_kick(desc, src, dst, len)` | write `desc->src`, `desc->dst`, `desc->len` and `desc->ctrl = 1` (in that order, with `mem_write32`), make them visible to the DMA engine, then write 1 to `DMA_DOORBELL` |
| `enter_unprivileged_thread(psp_top)` | set PSP, then `CONTROL = 3` (use PSP, unprivileged), then make sure the next instruction runs with the new CONTROL |
| `run_from_ram(dst, src, words, entry)` | copy `words` words with `mem_write32`, make the new code visible to instruction fetch, then `cpu_jump(entry)` |

Use the weakest barrier that's correct; the test accepts a DSB where a DMB is enough, but no
missing barriers and no barriers in the wrong place.

```sh
ctest --preset debug -L exercise -R barrier_sequences --output-on-failure
```

<details><summary>Hint 1</summary>

Context changes that affect instruction execution (MPU, FPU enable, CONTROL, new code) need the
write to complete and the pipeline to refetch: DSB then ISB, or just ISB after `MSR CONTROL`.
</details>
<details><summary>Hint 2</summary>

The DMA doorbell only needs the descriptor stores to be ordered before it: a DMB between the last
descriptor store and the doorbell write.
</details>
