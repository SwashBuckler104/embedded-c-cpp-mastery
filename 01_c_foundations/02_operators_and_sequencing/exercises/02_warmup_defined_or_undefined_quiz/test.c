#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x94CBC579u,
    0x0CFB4B6Du,
    0xA931AE22u,
    0x60261C68u,
    0xE42E41DDu,
    0x0B7800FCu,
    0xC671A776u,
    0xB3B385E2u,
    0x52B4BAB8u,
    0x96242601u,
    0xC5276132u,
    0x42E943AFu,
};

TEST(defined_or_undefined_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
