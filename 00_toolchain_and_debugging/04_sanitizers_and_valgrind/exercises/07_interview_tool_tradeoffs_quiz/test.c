#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x8F321CC7u,
    0xA3072443u,
    0xA00B63BAu,
    0x604A33DCu,
    0xB03CB9E8u,
    0xF6E6259Au,
    0x88A53EC9u,
    0x3F7A1138u,
    0xA332F5CFu,
    0x8DCCDE4Cu,
    0xE48AA655u,
    0xF8FA6012u,
};

TEST(tool_tradeoffs_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
