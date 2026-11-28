#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x345A93C3u,
    0x710F7724u,
    0xFC286ED7u,
    0xF107D630u,
    0x7CC031A3u,
    0xB07506D9u,
    0x3AEE9ACCu,
    0xF177B5EBu,
    0xA7F18F22u,
    0x4E6F6D98u,
    0xCE568736u,
    0x4D9E3D14u,
};

TEST(cmake_concepts_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
