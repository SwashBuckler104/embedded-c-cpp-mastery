/*
 * Exercise 07 - interview (40 min) - Write a `StaticVector<T, N>`
 *
 * A favourite embedded C++ question: "we can't use the heap; write a vector with a fixed
 * capacity". It tests whether you know the difference between storage and objects.
 * std::array<T, N> won't do: it constructs all N elements up front, and needs T to be
 * default-constructible.
 *
 *     template <typename T, std::size_t N>
 *     class StaticVector {
 *     public:
 *         ~StaticVector();                               // destroys the live elements
 *         template <typename... Args>
 *         T* emplace_back(Args&&... args);               // nullptr when full, nothing constructed
 *         bool push_back(const T& v);
 *         void pop_back() noexcept;                      // precondition: !empty()
 *         void clear() noexcept;                         // destroys in reverse order
 *         std::size_t size() const noexcept;
 *         T& operator[](std::size_t i) noexcept;
 *         T* begin() noexcept;  T* end() noexcept;
 *     private:
 *         // raw storage for N objects of type T
 *         std::size_t size_ = 0;
 *     };
 *
 * Complete StaticVector below. The checks use a type with no default constructor, 8-byte
 * alignment and counted constructors and destructors.
 *
 * Follow-ups an interviewer may ask:
 *
 * 1. Why alignas(T) std::byte storage_[N * sizeof(T)] and not T storage_[N]?
 * 2. When do you need std::launder?
 * 3. What should copy construction do, if you add it? And move?
 * 4. How would you make emplace_back exception-safe if T's constructor could throw?
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <new>
#include <utility>

/* ===================== YOUR CODE ===================== */

// A vector with a fixed capacity N and its storage inline: no heap, and no T constructed until
// it's added.
template <typename T, std::size_t N>
class StaticVector {
    static_assert(N > 0, "capacity must be positive");

public:
    StaticVector() noexcept = default;
    ~StaticVector() {
        // TODO
    }
    StaticVector(const StaticVector&) = delete;
    StaticVector& operator=(const StaticVector&) = delete;

    // Constructs a T in the next slot; nullptr (and nothing constructed) when full.
    template <typename... Args>
    T* emplace_back(Args&&... args) {
        // TODO
        ((void)args, ...);
        return nullptr;
    }
    bool push_back(const T& v) { return emplace_back(v) != nullptr; }

    void pop_back() noexcept {
        // TODO: precondition !empty()
    }
    void clear() noexcept {
        // TODO
    }

    std::size_t size() const noexcept { return size_; }
    static constexpr std::size_t capacity() noexcept { return N; }
    bool empty() const noexcept { return size_ == 0; }
    bool full() const noexcept { return size_ == N; }

    T& operator[](std::size_t i) noexcept { return *slot(i); }
    const T& operator[](std::size_t i) const noexcept { return *slot(i); }
    T* begin() noexcept { return slot(0); }
    T* end() noexcept { return slot(0) + size_; }

private:
    T* slot(std::size_t i) noexcept {
        // TODO: the address of element i, as a T*
        (void)i;
        return nullptr;
    }
    const T* slot(std::size_t i) const noexcept {
        (void)i;
        return nullptr;
    }

    unsigned char storage_[N * sizeof(T)];  // TODO: is this storage usable for a T?
    std::size_t size_ = 0;
};

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_near(double got, double want, double tol, int line) {
    const double diff = got > want ? got - want : want - got;
    if (!(diff <= tol)) {
        printf("      line %d: got %g, expected %g (+/- %g)\n", line, got, want, tol);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static int g_live, g_ctors;
static char g_dtor_order[8];
static int g_dtors;

// No default constructor, 8-byte alignment, observable lifetime.
struct Sample {
    double value;
    char tag;
    Sample(double v, char t) : value(v), tag(t) {
        ++g_live;
        ++g_ctors;
    }
    Sample(const Sample& o) : value(o.value), tag(o.tag) {
        ++g_live;
        ++g_ctors;
    }
    Sample& operator=(const Sample&) = delete;
    ~Sample() {
        --g_live;
        if (g_dtors < 8) {
            g_dtor_order[g_dtors] = tag;
        }
        ++g_dtors;
    }
};
static void reset_counts() { g_live = g_ctors = g_dtors = 0; }

static void test_empty_vector_constructs_nothing(void) {
    reset_counts();
    {
        StaticVector<Sample, 4> v;
        check(v.empty(), __LINE__);
        check_eq((uintmax_t)v.capacity(), 4u, __LINE__);
    }
    check_eq((uintmax_t)g_ctors, 0, __LINE__);
    check_eq((uintmax_t)g_dtors, 0, __LINE__);
}

static void test_emplace_until_full(void) {
    reset_counts();
    StaticVector<Sample, 3> v;
    for (int i = 0; i < 3; ++i) {
        Sample* p = v.emplace_back(i * 1.5, static_cast<char>('a' + i));
        if (!check(p != nullptr, __LINE__)) return;
        check_eq((uintmax_t)(reinterpret_cast<std::uintptr_t>(p) % alignof(Sample)), 0u, __LINE__);
    }
    check(v.full(), __LINE__);
    check(v.emplace_back(9.0, 'z') == nullptr, __LINE__);
    check_eq((uintmax_t)g_ctors, 3, __LINE__);  // the failed emplace constructed nothing
    if (!check_eq((uintmax_t)v.size(), 3u, __LINE__)) return;
    check_near(v[2].value, 3.0, 1e-12, __LINE__);
    check_eq((uintmax_t)v[1].tag, 'b', __LINE__);
}

static void test_push_back_copies(void) {
    reset_counts();
    StaticVector<Sample, 2> v;
    const Sample s(2.5, 's');
    check(v.push_back(s), __LINE__);
    check(v.push_back(s), __LINE__);
    check(!v.push_back(s), __LINE__);
    check_eq((uintmax_t)g_live, 3, __LINE__);
    if (!check_eq((uintmax_t)v.size(), 2u, __LINE__)) return;
    check_near(v[0].value, 2.5, 1e-12, __LINE__);
}

static void test_pop_back_and_clear_destroy(void) {
    reset_counts();
    StaticVector<Sample, 4> v;
    v.emplace_back(1.0, 'a');
    v.emplace_back(2.0, 'b');
    v.emplace_back(3.0, 'c');
    if (!check_eq((uintmax_t)v.size(), 3u, __LINE__)) return;
    v.pop_back();
    check_eq((uintmax_t)g_live, 2, __LINE__);
    check_eq((uintmax_t)g_dtor_order[0], 'c', __LINE__);
    v.clear();
    check(v.empty(), __LINE__);
    check_eq((uintmax_t)g_live, 0, __LINE__);
    check_eq((uintmax_t)g_dtor_order[1], 'b', __LINE__);  // reverse order of construction
    check_eq((uintmax_t)g_dtor_order[2], 'a', __LINE__);
    if (!check(v.emplace_back(4.0, 'd') != nullptr, __LINE__)) return;  // the slots are reusable
    check_eq((uintmax_t)v[0].tag, 'd', __LINE__);
}

static void test_destructor_destroys_the_live_elements(void) {
    reset_counts();
    {
        StaticVector<Sample, 4> v;
        v.emplace_back(1.0, 'x');
        v.emplace_back(2.0, 'y');
    }
    check_eq((uintmax_t)g_live, 0, __LINE__);
    check_eq((uintmax_t)g_dtors, 2, __LINE__);
}

static void test_iteration(void) {
    reset_counts();
    StaticVector<Sample, 8> v;
    for (int i = 1; i <= 5; ++i) {
        v.emplace_back(static_cast<double>(i), 'i');
    }
    double sum = 0.0;
    for (const Sample& s : v) {
        sum += s.value;
    }
    check_near(sum, 15.0, 1e-12, __LINE__);
}

static void test_inline_storage_no_heap(void) {
    // Capacity is part of the object: sizeof covers N elements plus the count.
    check(sizeof(StaticVector<Sample, 4>) >= 4 * sizeof(Sample) + sizeof(std::size_t), __LINE__);
    check_eq((uintmax_t)(alignof(StaticVector<Sample, 4>) % alignof(Sample)), 0u, __LINE__);
}

int main(void) {
    run("empty vector constructs nothing", test_empty_vector_constructs_nothing);
    run("emplace until full", test_emplace_until_full);
    run("push back copies", test_push_back_copies);
    run("pop back and clear destroy", test_pop_back_and_clear_destroy);
    run("destructor destroys the live elements", test_destructor_destroys_the_live_elements);
    run("iteration", test_iteration);
    run("inline storage no heap", test_inline_storage_no_heap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. std::construct_at(p, args...) starts a lifetime in raw storage; std::destroy_at(p) ends it.
 *    Increment size_ only after construction.
 *
 * 2. The address of slot i is storage_ + i * sizeof(T), reinterpreted as T*. To access the object
 *    living there through that pointer, pass it through std::launder.
 *
 * 3. 1. T storage_[N] would construct N objects up front (and require a default constructor). Raw
 *       bytes hold no objects until you create them; alignas(T) gives the bytes T's alignment.
 *    2. When you reach an object created by placement new through a pointer that was derived from
 *       the storage rather than from the value placement new returned. In practice: always, for a
 *       pointer computed from storage_. (C++20 relaxed this for some cases, through implicit
 *       object creation, but launder keeps the code correct under C++17 too.)
 *    3. Copy: construct each live element of the source into this vector's slots
 *       (construct_at(raw(i), other[i])), never memcpy unless T is trivially copyable. Move:
 *       move-construct each element and leave the source's elements in their moved-from state
 *       (still alive, still counted).
 *    4. Construct first, increment size_ after: if the constructor throws, size_ is unchanged and
 *       the invariant holds. For copy construction of the whole container, destroy the elements
 *       already copied before letting the exception propagate.
 */
