#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0xCA9FBFDFu,
    0xAA48D82Cu,
    0x90A3CD1Au,
    0xD323E1EFu,
    0x08060B4Du,
    0x3D5D069Eu,
    0xFDEEFC56u,
    0x55D38435u,
    0x45D29D9Eu,
    0x995A6C4Eu,
};

TEST(which_barrier_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
