// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 02_oop / _1_inheritance_polymorphism
// Java equivalent: _1InheritancePolymorphism.java
//
// In Java every non-static method is virtual. In C++ you opt in with `virtual`,
// and you pay for it: each object gets a hidden vtable pointer (4 bytes on
// Cortex-M) and each call is an indirect jump. Often fine — just know the cost.

#include <array>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

// Interface (Java: `interface Sensor`) = class with only pure virtual functions.
class Sensor {
public:
    virtual ~Sensor() = default;                 // always virtual dtor in a base class
    virtual int32_t read_milli() = 0;            // pure virtual -> abstract
    virtual const char* name() const = 0;
};

class TemperatureSensor final : public Sensor {  // `final` = no further subclassing
public:
    explicit TemperatureSensor(int32_t fixed) : value_(fixed) {}
    int32_t read_milli() override { return value_; }       // `override` catches typos
    const char* name() const override { return "temp"; }

private:
    int32_t value_;
};

class PressureSensor final : public Sensor {
public:
    int32_t read_milli() override {
        // TODO: return a simulated reading that increases by 10 each call, starting at 101300
    }
    const char* name() const override { return "pressure"; }

private:
    int32_t reading_ = 101290;
};

// A non-virtual class for comparison.
struct PlainCounter {
    uint32_t count;
    void tick() { ++count; }
};

struct VirtualCounter {
    uint32_t count;
    virtual ~VirtualCounter() = default;
    virtual void tick() { ++count; }
};

// Polls every sensor through the base-class interface (dynamic dispatch).
int32_t sum_all(Sensor* const* sensors, std::size_t n) {
    // TODO: loop and accumulate read_milli()
}

int main() {
    // Objects live in static/stack storage — no `new`, no heap.
    static TemperatureSensor temp{25'000};
    static PressureSensor pressure;
    std::array<Sensor*, 2> sensors{&temp, &pressure};

    for (Sensor* s : sensors) {
        std::printf("%-8s -> %ld\n", s->name(), static_cast<long>(s->read_milli()));
    }

    EMB_CHECK(temp.read_milli() == 25'000);
    // pressure was already read once in the printf loop (101300), so this read gives 101310.
    EMB_CHECK(sum_all(sensors.data(), sensors.size()) == 25'000 + 101'310);

    // The hidden cost of `virtual`: a vtable pointer in every object.
    std::printf("sizeof(PlainCounter)=%zu sizeof(VirtualCounter)=%zu\n",
                sizeof(PlainCounter), sizeof(VirtualCounter));
    EMB_CHECK(sizeof(VirtualCounter) > sizeof(PlainCounter));

    return emb::report("02_oop/_1_inheritance_polymorphism");
}
