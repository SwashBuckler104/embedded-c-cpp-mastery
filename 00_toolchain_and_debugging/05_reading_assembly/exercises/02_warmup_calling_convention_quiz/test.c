#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x894A1791u,
    0x77EA9B8Fu,
    0x0F18BD6Du,
    0x7EB84E93u,
    0xFB694302u,
    0xB26FFC58u,
    0x74FD68F2u,
    0xEE95C71Fu,
    0xB1359066u,
    0x9A6FE53Cu,
    0x62B2A62Eu,
    0x6BF4FF60u,
};

TEST(calling_convention_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
