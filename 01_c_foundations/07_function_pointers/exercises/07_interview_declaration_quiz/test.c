#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x345A93C3u,
    0x710F7724u,
    0xF32860ACu,
    0x0007EDCDu,
    0x83C03CA8u,
    0xB9751504u,
    0x39EE9939u,
    0xE977A953u,
};

TEST(declaration_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
