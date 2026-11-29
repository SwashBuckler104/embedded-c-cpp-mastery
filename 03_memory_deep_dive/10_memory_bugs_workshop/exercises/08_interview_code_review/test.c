#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x300CA0D0u,
    0x320CA3F6u,
    0x3C0CB3B4u,
    0x19EB271Eu,
    0x8DF2997Fu,
};

TEST(code_review) { CHECK_ANSWER_HASHES(kAnswerHashes); }
