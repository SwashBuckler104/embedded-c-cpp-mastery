#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x385A9A0Fu,
    0x720F78B7u,
    0xF32860ACu,
    0xFB07E5EEu,
    0x80C037EFu,
    0xBC7519BDu,
    0x3AEE9ACCu,
    0xEA77AAE6u,
};

TEST(what_goes_where_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
