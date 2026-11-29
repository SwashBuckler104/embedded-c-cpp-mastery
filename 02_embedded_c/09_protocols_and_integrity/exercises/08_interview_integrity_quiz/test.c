#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x66BB8454u,
    0xA3072443u,
    0x8B90508Du,
    0x604A33DCu,
    0x00C860E3u,
    0xDC613137u,
    0x88A53EC9u,
    0x0C2C0845u,
    0xA332F5CFu,
    0x8DCCDE4Cu,
    0xE48AA655u,
    0xF8FA6012u,
};

TEST(integrity_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
