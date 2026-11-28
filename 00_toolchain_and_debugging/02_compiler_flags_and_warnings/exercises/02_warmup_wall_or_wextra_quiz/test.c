#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x4E3BC8A3u,
    0xB6519306u,
    0x34C14F9Fu,
    0x0770CF91u,
    0x02302889u,
    0xFEAB88AFu,
    0x943E5F7Au,
    0x69FDE788u,
    0x524FCCBDu,
    0xBF8BE3ADu,
    0x4966F685u,
    0x098B6B79u,
    0x04F398D0u,
};

TEST(wall_or_wextra_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
