#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x275A7F4Cu,
    0x710F7724u,
    0xF9286A1Eu,
    0xF607DE0Fu,
    0x7EC034C9u,
    0xB77511DEu,
    0x48EEB0D6u,
    0xF177B5EBu,
    0x9FF1828Au,
    0x556F789Du,
    0xD556923Bu,
    0x3F9E270Au,
};

TEST(which_stage_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
