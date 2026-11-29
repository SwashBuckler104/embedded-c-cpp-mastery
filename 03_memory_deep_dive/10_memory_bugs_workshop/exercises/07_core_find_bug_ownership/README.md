# 07 · Core · Find the bug: who frees the packet?

**Type:** find the bug · **Time:** 15 min

Telemetry readings are sent through a radio driver using packets from a fixed pool. After a few
minutes of good link quality the pool's debug check reports double frees, and the packets that
were sent carry other packets' data.

```c
typedef struct { uint8_t len; uint8_t data[31]; } pkt_t;

/* provided */
pkt_t *pkt_alloc(void);   /* NULL if the pool is empty */
void pkt_free(pkt_t *p);
/* 0: queued, and the radio now OWNS the packet (it frees it after transmission);
 * < 0: refused (link down, queue full), and the caller still owns it. */
int radio_tx(pkt_t *p);

/* yours: 0 sent, -1 no packet available, -2 radio refused */
int send_reading(uint8_t sensor_id, int32_t value);
```

Find the bug in [`exercise.c`](exercise.c).

```sh
ctest --preset debug -L exercise -R find_bug_ownership --output-on-failure
```

<details><summary>Hint 1</summary>

On which path does `send_reading` still own the packet when it returns?
</details>
<details><summary>Hint 2</summary>

Ownership moves with a successful `radio_tx`. After that, the caller must neither free nor touch
the packet. Document ownership transfer in every API comment, as `radio_tx` does here.
</details>
