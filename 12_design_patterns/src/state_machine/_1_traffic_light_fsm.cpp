// 12_design_patterns / state_machine / _1_traffic_light_fsm
// The most-used pattern in embedded by far. Devices are reactive: they sit in
// a state, events arrive (button, timer, sensor), they transition.
//
// Implementation: enum class for states + a switch in a dispatch function.
// It's simple, uses no heap, is easy to read in a debugger, and the compiler
// warns (-Wswitch) if you forget to handle a state.

#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

enum class State : uint8_t { Red, Green, Yellow, PedestrianWalk, Fault };
enum class Event : uint8_t { Timer, PedestrianButton, LampFailure, Reset };

constexpr const char* name(State s) {
    switch (s) {
        case State::Red:            return "RED";
        case State::Green:          return "GREEN";
        case State::Yellow:         return "YELLOW";
        case State::PedestrianWalk: return "WALK";
        case State::Fault:          return "FAULT(flash yellow)";
    }
    return "?";
}

class TrafficLight {
public:
    State state() const { return state_; }
    bool walk_requested() const { return walk_requested_; }

    void dispatch(Event e) {
        // Global transitions first
        if (e == Event::LampFailure) {
            enter(State::Fault);
            return;
        }

        // >>> SOLUTION: implement the transition table:
        //   Red    --Timer--> (walk_requested_ ? PedestrianWalk : Green)
        //   Green  --Timer--> Yellow ;  Green --PedestrianButton--> remember walk_requested_
        //   Yellow --Timer--> Red
        //   PedestrianWalk --Timer--> Green (clear walk_requested_)
        //   Fault  --Reset--> Red ; ignore everything else
        //   PedestrianButton in any non-fault state sets walk_requested_
        switch (state_) {
            case State::Red:
                if (e == Event::Timer) {
                    enter(walk_requested_ ? State::PedestrianWalk : State::Green);
                } else if (e == Event::PedestrianButton) {
                    walk_requested_ = true;
                }
                break;
            case State::Green:
                if (e == Event::Timer) {
                    enter(State::Yellow);
                } else if (e == Event::PedestrianButton) {
                    walk_requested_ = true;
                }
                break;
            case State::Yellow:
                if (e == Event::Timer) {
                    enter(State::Red);
                } else if (e == Event::PedestrianButton) {
                    walk_requested_ = true;
                }
                break;
            case State::PedestrianWalk:
                if (e == Event::Timer) {
                    walk_requested_ = false;
                    enter(State::Green);
                }
                break;
            case State::Fault:
                if (e == Event::Reset) {
                    walk_requested_ = false;
                    enter(State::Red);
                }
                break;
        }
        // <<< SOLUTION
    }

    uint32_t transitions() const { return transitions_; }

private:
    void enter(State next) {
        std::printf("  %s -> %s\n", name(state_), name(next));
        state_ = next;
        ++transitions_;
        // Entry actions would go here (set lamp GPIOs, restart timer...)
    }

    State state_ = State::Red;
    bool walk_requested_ = false;
    uint32_t transitions_ = 0;
};

int main() {
    TrafficLight tl;
    tl.dispatch(Event::Timer);                // Red -> Green
    EMB_CHECK(tl.state() == State::Green);
    tl.dispatch(Event::PedestrianButton);     // remembered
    EMB_CHECK(tl.state() == State::Green && tl.walk_requested());
    tl.dispatch(Event::Timer);                // Green -> Yellow
    tl.dispatch(Event::Timer);                // Yellow -> Red
    tl.dispatch(Event::Timer);                // Red -> Walk (button was pressed)
    EMB_CHECK(tl.state() == State::PedestrianWalk);
    tl.dispatch(Event::Timer);                // Walk -> Green
    EMB_CHECK(tl.state() == State::Green && !tl.walk_requested());

    tl.dispatch(Event::LampFailure);
    EMB_CHECK(tl.state() == State::Fault);
    tl.dispatch(Event::Timer);                // ignored in Fault
    EMB_CHECK(tl.state() == State::Fault);
    tl.dispatch(Event::Reset);
    EMB_CHECK(tl.state() == State::Red);
    EMB_CHECK(tl.transitions() == 7);

    return emb::report("12_design_patterns/state_machine/_1_traffic_light_fsm");
}
