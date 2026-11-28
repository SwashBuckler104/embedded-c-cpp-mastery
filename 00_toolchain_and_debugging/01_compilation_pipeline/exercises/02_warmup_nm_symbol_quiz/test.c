#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0xB6E64761u,
    0x42952058u,
    0x57370C6Fu,
    0x35A0F5C8u,
    0x3AB1170Du,
    0xC81B98F4u,
    0xBE3C02CDu,
    0x9118F584u,
    0x87F97EEFu,
    0x63C2FDF3u,
    0x49443C62u,
    0x765DC645u,
    0xA9B083B0u,
};

TEST(nm_symbol_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
