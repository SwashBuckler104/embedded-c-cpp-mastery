# 03 · Core · Click, double-click and long-press from one button

**Type:** implement · **Time:** 30-40 min

One button, three commands: a **click** cycles the flight mode, a **double-click** arms the
camera trigger, and a **long press** (held 800 ms) starts calibration. Build the state machine that
turns debounced edges and the passage of time into gestures.

```c
typedef enum { G_NONE, G_CLICK, G_DOUBLE_CLICK, G_LONG_PRESS } gesture_t;

void      gesture_init(gesture_fsm_t *g);
gesture_t gesture_on_edge(gesture_fsm_t *g, bool pressed, uint32_t now_ms);  /* debounced edges */
gesture_t gesture_on_tick(gesture_fsm_t *g, uint32_t now_ms);                /* called every few ms */
```

## Rules (times in ms, use wrap-safe `now - t` comparisons)
- **Long press:** the button has been held for `LONG_MS` (800). Reported by `gesture_on_tick` while
  it's still held. The release that follows reports nothing.
- **Click:** a press shorter than `LONG_MS`, released, and *no* new press within `DOUBLE_MS` (300)
  of the release. Reported by `gesture_on_tick` once `DOUBLE_MS` has passed since the release.
- **Double-click:** a second press within `DOUBLE_MS` of the first release, released before
  `LONG_MS`. Reported by `gesture_on_edge` on the second release. If the second press is held
  until `LONG_MS`, that's a long press instead (and no click).

```
 IDLE --press--> PRESSED --release(<800)--> WAIT_SECOND --300 ms--> report CLICK, IDLE
                  |                               |
                  +--held 800--> LONG (report)    +--press--> PRESSED2 --release--> report DOUBLE, IDLE
                                  |                              |
                        release --> IDLE                         +--held 800--> LONG (report)
```

<details><summary>Hint 1</summary>

Keep an explicit `enum` state plus one timestamp (when the current press started, or when the
first release happened).
</details>
<details><summary>Hint 2</summary>

Make each handler a `switch (g->state)`, so every (state, event) pair is decided deliberately.
</details>
<details><summary>Hint 3</summary>

In `WAIT_SECOND` the tick handler checks `now - t_release >= DOUBLE_MS`. In `PRESSED` and `PRESSED2`
it checks `now - t_press >= LONG_MS`.
</details>
