#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x28C71543u,
    0x063F787Cu,
    0x719606CFu,
    0x267D1BEFu,
    0x9F80BA37u,
    0x675A7B20u,
    0xE079B6C3u,
    0xAB764E02u,
};

TEST(const_placement_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
