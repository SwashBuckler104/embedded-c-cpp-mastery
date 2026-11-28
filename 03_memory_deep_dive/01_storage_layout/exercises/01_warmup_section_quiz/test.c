#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x3140CB0Fu,
    0x52318737u,
    0x4678B35Au,
    0x6EAAC45Fu,
    0xB27E13A7u,
    0x8389F493u,
    0x7E65FDADu,
    0x9448DFDFu,
    0x08E82CC8u,
    0x3B86056Au,
    0xE908E22Bu,
};

TEST(section_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
