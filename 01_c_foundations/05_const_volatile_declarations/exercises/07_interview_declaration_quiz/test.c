#include "emb_test.h"

/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x395A9BA2u,
    0x6F0F73FEu,
    0xF1285D86u,
    0xFF07EC3Au,
    0x83C03CA8u,
    0xB77511DEu,
    0x3AEE9ACCu,
    0xEE77B132u,
};

TEST(declaration_quiz) { CHECK_ANSWER_HASHES(kAnswerHashes); }

/* The answer key itself is checked by the compiler. The quiz declarations are
 * repeated below as declarations only (never defined, never evaluated), and
 * each one's type must match the type the chosen meaning spells out. */
#include <stdint.h>
extern int *q1[8];
extern int (*q2)[8];
extern int (*q3)(void);
int *q4(void);
extern void (*q5[4])(uint32_t);
uint8_t (*q6(void))[64];
void (*q7(int sig, void (*fn)(int)))(int);
extern const char *const q8[3];

typedef void handler_t(uint32_t);
typedef void sig_fn_t(int);
_Static_assert(_Generic(&q1, int *(*)[8]: 1, default: 0), "1 = b: array of 8 int*");
_Static_assert(_Generic(&q2, int (**)[8]: 1, default: 0), "2 = e: pointer to int[8]");
_Static_assert(_Generic(&q3, int (**)(void): 1, default: 0), "3 = d: pointer to function");
_Static_assert(_Generic(&q4, int *(*)(void): 1, default: 0), "4 = g: function returning int*");
_Static_assert(_Generic(&q5, handler_t *(*)[4]: 1, default: 0), "5 = h: array of 4 fn ptrs");
_Static_assert(_Generic(&q6, uint8_t (*(*)(void))[64]: 1, default: 0), "6 = a");
_Static_assert(_Generic(&q7, sig_fn_t *(*)(int, sig_fn_t *): 1, default: 0), "7 = f");
_Static_assert(_Generic(&q8, const char *const (*)[3]: 1, default: 0), "8 = c");
