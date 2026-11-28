#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x12B0095Eu,
    0x4BF7272Bu,
    0x60BAAF20u,
    0xA6510245u,
    0x32B0FCB2u,
    0x57F50210u,
    0x8CB36D94u,
    0x6B7A4669u,
    0xAA3C4126u,
    0xE3628B39u,
    0x0F4A6CBFu,
    0x770A5B18u,
};

TEST(isr_rules_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
