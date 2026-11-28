#include "api.h"

account_t g_accounts[NUM_ACCOUNTS];

void accounts_init(int64_t initial_each) {
    for (size_t i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_init(&g_accounts[i].lock, NULL);
        g_accounts[i].balance = initial_each;
    }
}

bool transfer(size_t from, size_t to, int64_t amount) {
    /* TODO: deadlocks when two threads transfer in opposite directions,
     * and self-deadlocks when from == to. */
    pthread_mutex_lock(&g_accounts[from].lock);
    pthread_mutex_lock(&g_accounts[to].lock);
    bool ok = false;
    if (g_accounts[from].balance >= amount) {
        g_accounts[from].balance -= amount;
        g_accounts[to].balance += amount;
        ok = true;
    }
    pthread_mutex_unlock(&g_accounts[to].lock);
    pthread_mutex_unlock(&g_accounts[from].lock);
    return ok;
}

int64_t total_balance(void) {
    int64_t sum = 0;
    for (size_t i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_lock(&g_accounts[i].lock);
    }
    for (size_t i = 0; i < NUM_ACCOUNTS; i++) {
        sum += g_accounts[i].balance;
    }
    for (size_t i = NUM_ACCOUNTS; i-- > 0;) {
        pthread_mutex_unlock(&g_accounts[i].lock);
    }
    return sum;
}
