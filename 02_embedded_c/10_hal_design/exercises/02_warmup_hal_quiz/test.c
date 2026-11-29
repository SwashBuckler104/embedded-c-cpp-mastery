#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x8F321CC7u,
    0xA3072443u,
    0xA00B63BAu,
    0xB26BF621u,
    0x00C860E3u,
    0xDC613137u,
    0x7DF3404Eu,
    0x3F7A1138u,
    0x4361843Cu,
    0x5154413Fu,
};

TEST(hal_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
