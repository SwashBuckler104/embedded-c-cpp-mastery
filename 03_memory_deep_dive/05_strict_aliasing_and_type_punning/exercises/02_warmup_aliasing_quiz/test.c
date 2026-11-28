#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x94CBC579u,
    0x0CFB4B6Du,
    0x7D5ED3C7u,
    0x272242FEu,
    0x1CD29164u,
    0x0B7800FCu,
    0x5DC17E7Bu,
    0xB3B385E2u,
    0x4214FBB1u,
    0x5E938E28u,
};

TEST(aliasing_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
