#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x395A9BA2u,
    0x710F7724u,
    0xF0285BF3u,
    0xF607DE0Fu,
    0x7FC0365Cu,
    0xAD750220u,
    0x40EEA43Eu,
    0xE877A7C0u,
    0xAEF19A27u,
    0x4C6F6A72u,
    0xCF5688C9u,
    0x489E3535u,
};

TEST(instruction_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
