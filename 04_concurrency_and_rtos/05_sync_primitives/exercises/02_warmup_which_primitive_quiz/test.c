#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x395A9BA2u,
    0x710F7724u,
    0xF6286565u,
    0xFE07EAA7u,
    0x80C037EFu,
    0xBA751697u,
    0x3BEE9C5Fu,
    0xF577BC37u,
    0xAEF19A27u,
    0x4A6F674Cu,
};

TEST(which_primitive_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
