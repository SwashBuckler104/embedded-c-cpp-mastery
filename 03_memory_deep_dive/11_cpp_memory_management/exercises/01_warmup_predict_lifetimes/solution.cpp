/*
 * Solution 01 - Predict the output: when do objects live and die?
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
 *
 * Output:
 *   +a    a constructed
 *   +b    b constructed (inner scope)
 *   +c    c constructed
 *   -c    end of inner scope: reverse order, c first
 *   -b    then b
 *   +t    the temporary Noisy('t') is constructed...
 *   -t    ...and destroyed at the ';' of its full expression
 *   +d    guaranteed copy elision (C++17): built directly in d, no move
 *   ma    e is move-constructed from a; a's name becomes 'x'
 *   -a    end of run(), reverse order: e (which holds the name 'a')
 *   -d    then d
 *   -x    then a, moved-from but still alive until here
 */
#include <cstdio>
#include <utility>

using namespace std;

struct Noisy {
    char name;
    explicit Noisy(char n) : name(n) { printf("+%c\n", name); }
    Noisy(Noisy &&o) noexcept : name(o.name) {
        o.name = 'x';
        printf("m%c\n", name);
    }
    ~Noisy() { printf("-%c\n", name); }
};

// Returns a prvalue: since C++17 no move happens at the call site.
static Noisy make(char c) { return Noisy(c); }

static void run() {
    Noisy a('a');
    {
        Noisy b('b');
        Noisy c('c');
    }
    // A temporary not bound to any name.
    Noisy('t');
    Noisy d = make('d');
    // std::move only casts; the move constructor does the work.
    Noisy e = move(a);
}

int main() {
    run();
    return 0;
}
