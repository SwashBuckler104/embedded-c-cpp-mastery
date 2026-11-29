#ifndef RESET_CAUSE_API_H
#define RESET_CAUSE_API_H
#include <stdint.h>

#define CSR_LPWR (1u << 31)
#define CSR_WWDG (1u << 30)
#define CSR_IWDG (1u << 29)
#define CSR_SFT (1u << 28)
#define CSR_POR (1u << 27)
#define CSR_PIN (1u << 26)
#define CSR_BOR (1u << 25)
#define CSR_RMVF (1u << 24)

typedef enum {
    RST_UNKNOWN,
    RST_LOW_POWER,
    RST_WWDG,
    RST_IWDG,
    RST_SOFTWARE,
    RST_POWER_ON,
    RST_BROWNOUT,
    RST_PIN
} reset_cause_t;

reset_cause_t reset_cause_get(void);

/* Provided by the test: the simulated register. */
uint32_t csr_read(void);
void csr_write(uint32_t value);
#endif
