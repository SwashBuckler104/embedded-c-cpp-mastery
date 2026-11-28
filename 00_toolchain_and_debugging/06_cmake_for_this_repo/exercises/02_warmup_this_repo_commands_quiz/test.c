#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x3F5AA514u,
    0x6B0F6DB2u,
    0xEF285A60u,
    0xFD07E914u,
    0x85C03FCEu,
    0xB5750EB8u,
    0x3CEE9DF2u,
    0xEC77AE0Cu,
    0xAFF19BBAu,
    0x516F7251u,
};

TEST(this_repo_commands_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
