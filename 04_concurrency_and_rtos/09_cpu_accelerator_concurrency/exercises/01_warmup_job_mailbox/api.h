#ifndef MAILBOX_API_H
#define MAILBOX_API_H
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

/* A one-job mailbox between the CPU and an accelerator.
 *
 *   EMPTY ──cpu_submit──► SUBMITTED ──dev_take──► RUNNING ──dev_complete──► DONE ──cpu_collect──► EMPTY
 *
 * Each transition is made by one side only, so a single atomic state field is enough. The job
 * fields are plain data: the state's release/acquire pairs order them. */
enum { MB_EMPTY, MB_SUBMITTED, MB_RUNNING, MB_DONE };

typedef struct {
    uint32_t arg[4];  /* written by the CPU before submitting */
    uint32_t result;  /* written by the device before completing */
    atomic_uint state;
} mailbox_t;

void mb_init(mailbox_t *m);
/* CPU side */
bool cpu_submit(mailbox_t *m, const uint32_t arg[4]); /* false unless EMPTY */
bool cpu_collect(mailbox_t *m, uint32_t *result);     /* false unless DONE; then EMPTY again */
/* device side */
bool dev_take(mailbox_t *m, uint32_t arg[4]);         /* false unless SUBMITTED; then RUNNING */
void dev_complete(mailbox_t *m, uint32_t result);     /* RUNNING -> DONE */
#endif
