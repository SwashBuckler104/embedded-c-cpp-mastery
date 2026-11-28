#ifndef BANK_API_H
#define BANK_API_H
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define NUM_ACCOUNTS 8
typedef struct {
    pthread_mutex_t lock;
    int64_t balance;
} account_t;
extern account_t g_accounts[NUM_ACCOUNTS];
void accounts_init(int64_t initial_each);
bool transfer(size_t from, size_t to, int64_t amount);
int64_t total_balance(void);
#endif
