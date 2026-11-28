#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x66BB8454u,
    0x159831EEu,
    0xA00B63BAu,
    0xB26BF621u,
    0x00C860E3u,
    0xF6E6259Au,
    0x7DF3404Eu,
    0x3F7A1138u,
    0xA332F5CFu,
    0x5154413Fu,
    0xE48AA655u,
    0x8E628605u,
};

TEST(struct_union_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
