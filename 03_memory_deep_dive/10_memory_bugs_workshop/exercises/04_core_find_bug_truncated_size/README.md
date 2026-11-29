# 04 · Core · Find the bug: the IMU log that tramples the heap

**Type:** find the bug · **Time:** 15 min

An IMU logger allocates a buffer that a DMA engine later streams to flash. The DMA length
register is 16 bits, so a buffer can be at most 65535 bytes. Small logs work. A test with 3300
samples corrupted memory far away from the logger.

```c
typedef struct { uint32_t t_us; int16_t accel[3], gyro[3]; uint16_t flags; } imu_sample_t;
#define IMU_DMA_MAX_BYTES 65535u

/* A zeroed buffer for count samples, from log_alloc(). NULL if count is 0 or the buffer would
 * exceed IMU_DMA_MAX_BYTES. */
imu_sample_t *imu_log_alloc(uint16_t count);

void *log_alloc(size_t n); /* provided */
void log_free(void *p);    /* provided */
```

Find the bug in [`exercise.c`](exercise.c).

```sh
ctest --preset asan-ubsan -L exercise -R truncated_size --output-on-failure
```

<details><summary>Hint 1</summary>

What is `(uint16_t)(3300 * sizeof(imu_sample_t))`? The cast silenced `-Wconversion`, but it didn't
make the value fit.
</details>
<details><summary>Hint 2</summary>

Compute sizes in `size_t`, check them against the limit, and refuse instead of truncating. A cast
that narrows a size is a red flag in review.
</details>
