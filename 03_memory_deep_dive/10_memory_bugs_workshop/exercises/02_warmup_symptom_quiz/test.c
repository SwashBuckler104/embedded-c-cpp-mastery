#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x8FD5A952u,
    0x82C13C8Cu,
    0x3B0DCADBu,
    0x2551D99Fu,
    0x14C16EDEu,
    0xA8B1C7F6u,
    0x2C6EB837u,
    0x8B96AEF0u,
    0x17D5A64Au,
    0x7C1A0053u,
};

TEST(symptom_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
