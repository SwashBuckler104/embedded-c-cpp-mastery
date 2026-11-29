#include <cstddef>
#include <cstdio>
#include <utility>

#include "emb_test.h"

static char g_out[128];
static std::size_t g_len;

static void say(char what, char name) {
    if (g_len + 3 < sizeof g_out) {
        g_out[g_len++] = what;
        g_out[g_len++] = name;
        g_out[g_len++] = '\n';
        g_out[g_len] = '\0';
    }
}

struct Noisy {
    char name;
    explicit Noisy(char n) : name(n) { say('+', name); }
    Noisy(Noisy&& o) noexcept : name(o.name) {
        o.name = 'x';
        say('m', name);
    }
    ~Noisy() { say('-', name); }
};

static Noisy make(char c) { return Noisy(c); }

static void run() {
    Noisy a('a');
    {
        Noisy b('b');
        Noisy c('c');
    }
    Noisy('t');
    Noisy d = make('d');
    Noisy e = std::move(a);
}

TEST(predict_lifetimes) {
    g_len = 0;
    g_out[0] = '\0';
    run();
    CHECK_ANSWER_TEXT(g_out);
}
