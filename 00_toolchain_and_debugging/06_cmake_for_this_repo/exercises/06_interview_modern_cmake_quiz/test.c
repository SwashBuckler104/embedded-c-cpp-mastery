#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x8F321CC7u,
    0xA3072443u,
    0x8B90508Du,
    0x604A33DCu,
    0xB03CB9E8u,
    0xF6E6259Au,
    0x7DF3404Eu,
    0x0C2C0845u,
    0xA332F5CFu,
    0x5154413Fu,
    0xE48AA655u,
    0xF8FA6012u,
};

TEST(modern_cmake_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
