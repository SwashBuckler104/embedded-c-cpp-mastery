#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x66BB8454u,
    0xA3072443u,
    0xA00B63BAu,
    0x604A33DCu,
    0x00C860E3u,
    0xF6E6259Au,
    0x88A53EC9u,
    0x0C2C0845u,
    0x4361843Cu,
    0x5154413Fu,
    0xE48AA655u,
    0xF8FA6012u,
};

TEST(exception_model_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
