#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x3F20F682u,
    0x19E8343Au,
    0x3D47B60Cu,
    0x23B44F12u,
    0x488ABED3u,
    0x84A3A38Cu,
    0x1BD1E7ABu,
    0x4BF672D8u,
    0x73D34CB6u,
    0x9DD3C766u,
    0x469D4BE1u,
    0x8C25C874u,
};

TEST(compiler_emits_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
