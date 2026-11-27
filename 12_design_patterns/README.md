# 12 — Design Patterns for Firmware

Classic patterns, adapted to fixed memory and real hardware. The adapter and builder are
direct ports of the Java examples (banks → sensor vendors, Student → UART config).

> Java origin: `12_design_patterns` (adapter/ Axis–Yes Bank UPI, builder/ Student)

## Action Plan
- [x] Adapter — two vendors' temperature drivers behind `ITemperatureSensor`, injected into a thermostat (`src/adapter/_1_sensor_adapter.cpp`)
- [x] Builder — immutable `UartConfig`, validated at **compile time** via a `constexpr` builder (`src/builder/_1_uart_config_builder.cpp`)
- [x] Singleton — Meyers singleton for one-of-a-kind peripherals, per-index template variant (`src/singleton/_1_peripheral_singleton.cpp`)
- [x] State machine — traffic light with pedestrian request and fault state (`src/state_machine/_1_traffic_light_fsm.cpp`)
- [x] Observer — battery monitor with a fixed-size subscriber list and hysteresis (`src/observer/_1_static_observer.cpp`)
- [ ] Strategy — swappable control algorithms (PID vs bang-bang) via templates
- [ ] Command — queued commands from a UART shell executed by the main loop
- [ ] Hierarchical state machine (HSM) — states with sub-states (e.g. Boost.SML / QP)
- [ ] Factory — choosing a driver at boot by reading a board-ID pin
- [ ] Decorator — adding filtering/caching to a sensor driver without changing it

## Notes
- [`notes/_1_patterns_in_firmware.md`](notes/_1_patterns_in_firmware.md)

## Structure
- `notes/` — reference notes
- `worksheet/<pattern>/` — practice copies with `// TODO:` markers
- `src/<pattern>/` — reference solutions
