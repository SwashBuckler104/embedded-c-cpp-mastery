#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0xA3DF4BDEu,
    0x95829575u,
    0xA69F8804u,
    0xFD717DE2u,
    0xB3C08838u,
    0xFEE4632Cu,
    0x426165CDu,
    0xB26CBCF6u,
    0xD5F1D78Cu,
    0xA83E5D24u,
};

TEST(abi_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
