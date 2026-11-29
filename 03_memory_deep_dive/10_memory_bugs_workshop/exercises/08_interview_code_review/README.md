# 08 · Interview · Code review: find every memory bug

**Type:** quiz · **Time:** 15 min

An interviewer hands you this module and asks for every memory bug. There are five. For each, give
the line where the invalid access happens or the wrong size is computed.

```c
 1  #define NAME_LEN 8
 2  typedef struct { char name[NAME_LEN]; uint8_t *payload; size_t len; } record_t;
 3
 4  record_t *record_new(const char *name, const uint8_t *data, size_t len) {
 5      record_t *r = malloc(sizeof(record_t *));
 6      if (r == NULL) return NULL;
 7      strcpy(r->name, name);
 8      r->payload = malloc(len);
 9      memcpy(r->payload, data, len);
10      r->len = len;
11      return r;
12  }
13
14  void record_free(record_t *r) {
15      free(r);
16      free(r->payload);
17  }
18
19  uint8_t record_last(const record_t *r) {
20      return r->payload[r->len];
21  }
```

Write the five line numbers in [`answer.txt`](answer.txt), one per line, in increasing order.

<details><summary>Hint 1</summary>

Check every allocation's size, every copy's destination size, every allocation's result, the
order of the frees, and every index.
</details>
<details><summary>Hint 2</summary>

Fixes: `malloc(sizeof *r)`; a bounded copy that always terminates (and a decision about long
names); check the payload allocation (and free `r` if it fails); free `r->payload` before `r`;
`r->payload[r->len - 1]` with a check that `len > 0`.
</details>
