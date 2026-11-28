#include <thread>
#include <vector>

#include "api.hpp"
#include "emb_test.h"

TEST(one_instance_across_threads) {
    std::vector<std::thread> threads;
    Logger* seen[8] = {};
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([t, &seen] {
            Logger& l = Logger::instance();
            seen[t] = &l;
            for (int i = 0; i < 1000; ++i) {
                l.log(i);
            }
        });
    }
    for (auto& th : threads) {
        th.join();
    }
    for (int t = 1; t < 8; ++t) {
        CHECK_EQ_PTR(seen[t], seen[0]);
    }
    CHECK_EQ(Logger::constructions(), 1);
    CHECK_EQ(Logger::instance().count(), 8000);
}
