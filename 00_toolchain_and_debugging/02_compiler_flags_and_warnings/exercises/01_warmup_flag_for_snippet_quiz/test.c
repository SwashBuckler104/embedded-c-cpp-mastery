#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x415AA83Au,
    0x6C0F6F45u,
    0xF32860ACu,
    0xF907E2C8u,
    0x86C04161u,
    0xB4750D25u,
    0x37EE9613u,
    0xF477BAA4u,
    0xABF1956Eu,
    0x4E6F6D98u,
    0xCC568410u,
    0x4A9E385Bu,
};

TEST(flag_for_snippet_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
