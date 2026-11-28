#include "api.h"

account_t g_accounts[NUM_ACCOUNTS];

void accounts_init(int64_t initial_each) {
    for (size_t i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_init(&g_accounts[i].lock, NULL);
        g_accounts[i].balance = initial_each;
    }
}

bool transfer(size_t from, size_t to, int64_t amount) {
    if (from == to) {
        return true; /* never lock the same mutex twice */
    }
    /* One global order (lower index first) makes a wait-for cycle impossible. */
    const size_t first = (from < to) ? from : to;
    const size_t second = (from < to) ? to : from;
    pthread_mutex_lock(&g_accounts[first].lock);
    pthread_mutex_lock(&g_accounts[second].lock);
    bool ok = false;
    if (g_accounts[from].balance >= amount) {
        g_accounts[from].balance -= amount;
        g_accounts[to].balance += amount;
        ok = true;
    }
    pthread_mutex_unlock(&g_accounts[second].lock);
    pthread_mutex_unlock(&g_accounts[first].lock);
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
