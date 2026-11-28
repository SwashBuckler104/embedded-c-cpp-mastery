# 06 · Core · Find the bug: the configuration loader that leaks on bad input

**Type:** find the bug · **Time:** 15-20 min

A host-side tool loads mission waypoints from text, one `lat,lon,alt_m` triple per line, into a
heap-allocated list. Allocation goes through `mem_alloc`/`mem_free` (provided by the test, which
counts outstanding blocks the way LeakSanitizer or Valgrind would report them at exit).

```c
typedef struct { double lat_deg, lon_deg; float alt_m; } waypoint_t;   /* WGS84, altitude AMSL */
typedef struct { waypoint_t *items; size_t count; char *name; } mission_t;

/* Parse text; on success *out owns everything (free it with mission_free).
 * On any error return a negative code and leave nothing allocated. */
int  mission_load(const char *name, const char *text, mission_t **out);
void mission_free(mission_t *m);
```

Every valid mission loads and frees cleanly. But the test feeding it malformed files reports
blocks still allocated after `mission_load` returned an error. Under ASan, LeakSanitizer reports
the same at exit. Find every leaking path in [`exercise.c`](exercise.c).

<details><summary>Hint 1</summary>

List every allocation in `mission_load` and every `return` after it. Each return must release
what was allocated before it, unless it hands ownership to `*out`.
</details>
<details><summary>Hint 2</summary>

There are three allocations (the mission, the name and the items array) and several error
returns, including inside the parsing loop.
</details>
<details><summary>Hint 3</summary>

The idiomatic C fix is a single exit: `goto fail;` from every error, with `fail:` calling
`mission_free(m)`, written so that it copes with a partly built mission (`free(NULL)` is a
no-op).
</details>
