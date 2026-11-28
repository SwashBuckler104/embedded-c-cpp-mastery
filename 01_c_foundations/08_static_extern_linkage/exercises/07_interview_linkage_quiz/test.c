#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x97EDC15Fu,
    0xFC956310u,
    0x44ECF375u,
    0x075A89C0u,
    0xBC4809E9u,
    0xE1F42BD2u,
    0x55AAF6DEu,
    0xA22D49CCu,
};

TEST(linkage_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
