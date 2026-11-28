#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x45C416B1u,
    0xCE084CF8u,
    0x2D95FD26u,
    0x87F42969u,
    0xB154E6CBu,
    0xB3C306BCu,
    0x3E274EF0u,
    0xEB688C1Du,
    0x764F0125u,
};

TEST(read_asan_report) { CHECK_ANSWER_HASHES(kAnswerHashes); }
