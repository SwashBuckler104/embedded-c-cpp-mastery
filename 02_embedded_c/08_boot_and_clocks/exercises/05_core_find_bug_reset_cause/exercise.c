#include "api.h"

reset_cause_t reset_cause_get(void) {
    const uint32_t csr = csr_read();
    if (csr & CSR_PIN) {
        return RST_PIN;
    }
    if (csr & CSR_POR) {
        return RST_POWER_ON;
    }
    if (csr & CSR_BOR) {
        return RST_BROWNOUT;
    }
    if (csr & CSR_SFT) {
        return RST_SOFTWARE;
    }
    if (csr & CSR_IWDG) {
        return RST_IWDG;
    }
    if (csr & CSR_WWDG) {
        return RST_WWDG;
    }
    if (csr & CSR_LPWR) {
        return RST_LOW_POWER;
    }
    return RST_UNKNOWN;
}
