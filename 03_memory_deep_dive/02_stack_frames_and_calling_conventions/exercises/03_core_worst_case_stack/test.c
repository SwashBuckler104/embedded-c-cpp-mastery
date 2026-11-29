#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(parse_su_lines) {
    su_entry_t e;
    REQUIRE(su_parse_line("src/motor.c:42:6:motor_update\t48\tstatic", &e));
    CHECK_STR(e.name, "motor_update");
    CHECK_EQ(e.bytes, 48u);
    CHECK(!e.unbounded);
    REQUIRE(su_parse_line("C:\\fw\\log.c:7:5:log_printf\t160\tdynamic,bounded\n", &e));
    CHECK_STR(e.name, "log_printf");
    CHECK_EQ(e.bytes, 160u);
    CHECK(!e.unbounded);
    REQUIRE(su_parse_line("parse.c:88:13:parse_frame\t32\tdynamic", &e));
    CHECK(e.unbounded);
    CHECK(!su_parse_line("parse.c:88:13:parse_frame\t32", &e));
    CHECK(!su_parse_line("parse.c:88:13:parse_frame\t3x2\tstatic", &e));
    CHECK(!su_parse_line("parse.c:88:13:parse_frame\t32\tweird", &e));
    CHECK(!su_parse_line("no_location\t32\tstatic", &e));
    CHECK(!su_parse_line("a.c:1:1:a_function_name_that_is_far_too_long_to_fit\t8\tstatic", &e));
    CHECK(!su_parse_line("a.c:1:1:f\t\tstatic", &e));
}

static const su_entry_t kFuncs[] = {
    {"main", 16, false},       {"control_loop", 64, false}, {"read_sensors", 40, false},
    {"i2c_read", 24, false},   {"filter", 96, false},       {"log_printf", 160, false},
    {"uart_write", 8, false},  {"recursive_a", 16, false},  {"recursive_b", 16, false},
    {"parse_any", 32, true},
};
#define NFUNCS (sizeof kFuncs / sizeof kFuncs[0])

TEST(deepest_path) {
    static const call_edge_t edges[] = {
        {"main", "control_loop"},        {"main", "log_printf"},       {"control_loop", "read_sensors"},
        {"control_loop", "filter"},      {"read_sensors", "i2c_read"}, {"log_printf", "uart_write"},
        {"filter", "log_printf"},
    };
    /* main 16 + control_loop 64 + filter 96 + log_printf 160 + uart_write 8 = 344 */
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, edges, sizeof edges / sizeof edges[0], "main"), 344);
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, edges, sizeof edges / sizeof edges[0], "read_sensors"), 64);
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, edges, sizeof edges / sizeof edges[0], "uart_write"), 8);
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, edges, sizeof edges / sizeof edges[0], "nobody"), -1);
}

TEST(no_static_bound) {
    static const call_edge_t recursion[] = {
        {"main", "recursive_a"}, {"recursive_a", "recursive_b"}, {"recursive_b", "recursive_a"},
    };
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, recursion, 3, "main"), -1);
    static const call_edge_t self[] = {{"main", "filter"}, {"filter", "filter"}};
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, self, 2, "main"), -1);
    static const call_edge_t unbounded[] = {{"main", "control_loop"}, {"control_loop", "parse_any"}};
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, unbounded, 2, "main"), -1);
    static const call_edge_t unknown[] = {{"main", "memcpy"}};
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, unknown, 1, "main"), -1);
}

TEST(shared_callees_are_not_recursion) {
    /* a diamond: main -> {control_loop, read_sensors}, both -> i2c_read */
    static const call_edge_t diamond[] = {
        {"main", "control_loop"}, {"main", "read_sensors"}, {"control_loop", "i2c_read"},
        {"read_sensors", "i2c_read"},
    };
    CHECK_EQ(stack_worst_case(kFuncs, NFUNCS, diamond, 4, "main"), 16 + 64 + 24);
}

TEST(system_bound_with_nested_interrupts) {
    const int64_t isr[] = {120, 80};
    CHECK_EQ(system_worst_case(344, isr, 2, false), 344 + (120 + 36) + (80 + 36));
    CHECK_EQ(system_worst_case(344, isr, 2, true), 344 + (120 + 108) + (80 + 108));
    CHECK_EQ(system_worst_case(344, isr, 0, true), 344);
    const int64_t unknown[] = {120, -1};
    CHECK_EQ(system_worst_case(344, unknown, 2, false), -1);
    CHECK_EQ(system_worst_case(-1, isr, 2, false), -1);
}
