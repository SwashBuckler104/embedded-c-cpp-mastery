#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x345A93C3u,
    0x6E0F726Bu,
    0xF6286565u,
    0xFE07EAA7u,
    0x7DC03336u,
    0xB5750EB8u,
    0x3BEE9C5Fu,
    0xF577BC37u,
    0xA6F18D8Fu,
    0x4C6F6A72u,
    0xDA569A1Au,
    0x439E2D56u,
};

TEST(gdb_command_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
