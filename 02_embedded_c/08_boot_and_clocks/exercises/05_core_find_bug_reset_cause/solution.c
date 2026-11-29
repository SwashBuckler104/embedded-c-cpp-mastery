#include "api.h"

static reset_cause_t decode(uint32_t csr) {
    /* Most specific first: PIN accompanies every internal reset, and POR also sets BOR. */
    if (csr & CSR_LPWR) {
        return RST_LOW_POWER;
    }
    if (csr & CSR_WWDG) {
        return RST_WWDG;
    }
    if (csr & CSR_IWDG) {
        return RST_IWDG;
    }
    if (csr & CSR_SFT) {
        return RST_SOFTWARE;
    }
    if (csr & CSR_POR) {
        return RST_POWER_ON;
    }
    if (csr & CSR_BOR) {
        return RST_BROWNOUT;
    }
    if (csr & CSR_PIN) {
        return RST_PIN;
    }
    return RST_UNKNOWN;
}

reset_cause_t reset_cause_get(void) {
    const reset_cause_t cause = decode(csr_read());
    csr_write(CSR_RMVF); /* the flags are sticky: clear them for the next reset */
    return cause;
}
