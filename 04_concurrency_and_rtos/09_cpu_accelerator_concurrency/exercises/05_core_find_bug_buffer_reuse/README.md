# 05 · Core · Find the bug: the accelerator that processes the wrong frame

**Type:** find the bug · **Time:** 25 min

A camera task hands frames to an image accelerator. The driver is asynchronous: `accel_submit`
queues a job and returns a fence at once; the accelerator reads the input buffer later, when the
job actually runs. To let the camera reuse its own buffer immediately, `send_frame` copies each
frame into a staging buffer in DMA-able memory first.

At 10 frames per second everything matches. At 30, the accelerator's output for some frames is
the result for the *next* frame, and occasionally a mix of two.

```c
static uint8_t s_staging[FRAME_LEN];

void send_frame(const uint8_t *frame) {
    memcpy(s_staging, frame, FRAME_LEN);
    s_last = accel_submit(s_staging, FRAME_LEN);
}
```

Find the bug in [`exercise.c`](exercise.c) and fix it, using the two staging buffers that
[`api.h`](api.h) allows. `send_frame` must block only when the buffer it needs is still owned by
the accelerator: the test checks that it doesn't wait for jobs it doesn't have to.

```sh
ctest --preset debug -L exercise -R buffer_reuse --output-on-failure
```

<details><summary>Hint 1</summary>

When does the accelerator read `s_staging`? What has `send_frame` done to it by then, if two
frames are sent before the first job runs?
</details>
<details><summary>Hint 2</summary>

A buffer handed to an asynchronous engine belongs to the engine until the job's fence completes.
Remember, for each staging buffer, the fence of the job reading it.
</details>
<details><summary>Hint 3</summary>

Rotate through the buffers. Before overwriting one, wait for its fence, but only if
`accel_is_done` says it's still in flight.
</details>
