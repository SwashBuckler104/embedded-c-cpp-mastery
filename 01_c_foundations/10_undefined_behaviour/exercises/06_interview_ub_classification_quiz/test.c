#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x2BF91D10u,
    0x79DEF168u,
    0xFA186664u,
    0x60261C68u,
    0x1CD29164u,
    0x49FA0EF1u,
    0xC671A776u,
    0x36B9DF0Fu,
    0x52B4BAB8u,
    0xFA28E4CEu,
    0xA91A7193u,
    0x3D3CE079u,
};

TEST(ub_classification_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
