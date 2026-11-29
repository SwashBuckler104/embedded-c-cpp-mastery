#ifndef HANDOFF_API_H
#define HANDOFF_API_H
#include <stdint.h>

/* A UART receive path split into a top half (the ISR) and a bottom half (a task).
 * Every received byte must reach handle_byte() exactly once, in order, unless the hand-off
 * buffer is full, in which case the byte is dropped and counted. */
#define RX_QUEUE_LEN 16u

void uart_reset(void);
void uart_rx_isr(uint8_t byte);  /* the interrupt handler: called once per received byte */
void uart_task_poll(void);       /* one pass of the task's loop: handle everything pending */
uint32_t uart_overruns(void);

/* Provided by the application (the test). May be interrupted by uart_rx_isr. */
void handle_byte(uint8_t byte);
#endif
