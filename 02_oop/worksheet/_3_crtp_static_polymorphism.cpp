// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 02_oop / _3_crtp_static_polymorphism
// No Java equivalent — this is a C++ superpower for embedded.
//
// CRTP ("Curiously Recurring Template Pattern") gives you the *shape* of an
// interface with ZERO runtime cost: no vtable, calls are resolved at compile
// time and can be inlined. Great when the concrete driver is known at build time.

#include <cstdint>
#include <cstdio>
#include <type_traits>

#include "emb/check.hpp"

template <typename Derived>
class GpioPin {
public:
    void set_high() { self().write(true); }
    void set_low() { self().write(false); }
    void toggle() { self().write(!self().read()); }

private:
    Derived& self() { return static_cast<Derived&>(*this); }
};

// A fake pin backed by a variable (on real HW this would poke a register).
class SimPin : public GpioPin<SimPin> {
public:
    void write(bool level) {
        level_ = level;
        ++writes_;
    }
    bool read() const { return level_; }
    uint32_t writes() const { return writes_; }

private:
    bool level_ = false;
    uint32_t writes_ = 0;
};

// An inverted (active-low) pin, e.g. an LED wired to VCC.
class ActiveLowPin : public GpioPin<ActiveLowPin> {
public:
    void write(bool level) {
        // TODO: store the inverted level in raw_
    }
    bool read() const { return !raw_; }
    bool raw() const { return raw_; }

private:
    bool raw_ = true;
};

// Generic code works with any GpioPin<T> — like an interface, but resolved at compile time.
template <typename Pin>
void blink(GpioPin<Pin>& pin, int times) {
    for (int i = 0; i < times; ++i) {
        pin.toggle();
        pin.toggle();
    }
}

int main() {
    SimPin led;
    led.set_high();
    EMB_CHECK(led.read());
    blink(led, 3);
    EMB_CHECK(led.writes() == 7);  // 1 set_high + 3*2 toggles

    ActiveLowPin status;
    status.set_high();
    EMB_CHECK(status.read());
    EMB_CHECK(!status.raw());       // physically low = LED on

    std::printf("sizeof(SimPin)=%zu (no vtable pointer)\n", sizeof(SimPin));
    static_assert(!std::is_polymorphic_v<SimPin>, "CRTP adds no vtable");

    return emb::report("02_oop/_3_crtp_static_polymorphism");
}
