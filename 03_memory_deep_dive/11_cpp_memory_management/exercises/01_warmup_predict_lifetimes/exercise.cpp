/*
 * Exercise 01 - warm-up (10 min) - Predict the output: when do objects live and die?
 *
 * TASK
 *   RAII is only as good as your knowledge of when destructors run.
 *   Do NOT run this program yet. Read run() and write down every line it
 *   prints, in order, in the GUESS list below. "+a" means a was constructed,
 *   "ma" means an object was move-constructed from one named a, "-a" means
 *   an object named a was destroyed. Then build, run, and compare.
 *
 * GUESS (12 lines; fill in before running)
 *    1:        5:        9:
 *    2:        6:       10:
 *    3:        7:       11:
 *    4:        8:       12:
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
 *
 *   solution.cpp has the answers with a reason for each line.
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

static Noisy make(char c) { return Noisy(c); }

static void run() {
    Noisy a('a');
    {
        Noisy b('b');
        Noisy c('c');
    }
    Noisy('t');
    Noisy d = make('d');
    Noisy e = move(a);
}

int main() {
    run();
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Locals are destroyed at the end of their scope in reverse order of
 *    construction. A temporary that isn't bound to anything dies at the end
 *    of its full expression (the ';').
 *
 * 2. Since C++17, returning a prvalue (return Noisy(c);) and initialising
 *    from one is guaranteed copy elision: the object is constructed directly
 *    in d, with no move.
 *
 * 3. std::move(a) only casts. The move constructor runs, and a survives in
 *    its moved-from state until the end of run().
 */
