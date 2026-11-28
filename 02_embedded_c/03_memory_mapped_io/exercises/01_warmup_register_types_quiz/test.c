#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x335A9230u,
    0x710F7724u,
    0xEF285A60u,
    0xFC07E781u,
    0x83C03CA8u,
    0xB9751504u,
    0x39EE9939u,
    0xE877A7C0u,
};

TEST(register_types_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
