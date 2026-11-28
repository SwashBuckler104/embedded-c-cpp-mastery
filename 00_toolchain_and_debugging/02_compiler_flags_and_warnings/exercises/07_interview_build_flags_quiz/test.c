#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x335A9230u,
    0x6B0F6DB2u,
    0xF72866F8u,
    0xF907E2C8u,
    0x80C037EFu,
    0xB5750EB8u,
    0x3FEEA2ABu,
    0xEB77AC79u,
    0xA1F185B0u,
    0x516F7251u,
    0xD45690A8u,
    0x4D9E3D14u,
    0x9484FCF7u,
    0x8E372E20u,
};

TEST(build_flags_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }
