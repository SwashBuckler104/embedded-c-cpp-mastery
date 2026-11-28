#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x68497573u,
    0x03E2C556u,
    0x01CFBBDCu,
    0xE0919E2Eu,
    0x5C0CA8A6u,
    0x9F287C0Au,
    0x2DA5F799u,
    0x8C39BCCAu,
    0x45D29D9Eu,
    0xB42483CFu,
    0xE908E22Bu,
    0xEFF9C6DDu,
};

TEST(which_tool_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
