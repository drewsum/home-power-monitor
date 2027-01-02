/*
 * File:   cause_of_reset.c
 *
 * RCON reset-cause capture, clearing, string lookup, and color-coded boot
 * reporting for PIC32MZ2048EFM100-I/GJX (U1301).
 */

#include <xc.h>

#include "core/cause_of_reset.h"
#include "core/debug_log.h"

static reset_cause_t s_last_reset_cause = RESET_CAUSE_UNDEFINED;
static uint32_t s_last_raw_rcon = 0u;

reset_cause_t resetCauseCapture(void) {
    uint32_t raw = RCON;
    s_last_raw_rcon = raw;

    reset_cause_t cause = RESET_CAUSE_UNDEFINED;

    if (RCONbits.POR) {
        cause = RESET_CAUSE_POR;
    } else if (RCONbits.BOR) {
        cause = RESET_CAUSE_BOR;
    } else if (RCONbits.DMTO) {
        cause = RESET_CAUSE_DMT;
    } else if (RCONbits.WDTO) {
        cause = RESET_CAUSE_WDT;
    } else if (RCONbits.CMR) {
        cause = RESET_CAUSE_CMR;
    } else if (RCONbits.SWR) {
        cause = RESET_CAUSE_SWR;
    } else if (RCONbits.EXTR) {
        cause = RESET_CAUSE_MCLR;
    } else if (RCONbits.SLEEP) {
        cause = RESET_CAUSE_SLEEP;
    } else if (RCONbits.IDLE) {
        cause = RESET_CAUSE_IDLE;
    }

    /*
     * Clear latched status flags in RCON so the next reset reports cleanly.
     * Note: BOR is often set alongside POR on initial power-up.
     */
    RCONbits.POR = 0;
    RCONbits.BOR = 0;
    RCONbits.DMTO = 0;
    RCONbits.WDTO = 0;
    RCONbits.CMR = 0;
    RCONbits.SWR = 0;
    RCONbits.EXTR = 0;
    RCONbits.SLEEP = 0;
    RCONbits.IDLE = 0;

    s_last_reset_cause = cause;

    /* TODO(#25): Forward fault reset causes (BOR, WDT, DMT, CMR) to error handler. */
    return cause;
}

reset_cause_t resetCauseGet(void) {
    return s_last_reset_cause;
}

uint32_t resetCauseGetRaw(void) {
    return s_last_raw_rcon;
}

bool resetCauseIsFault(reset_cause_t cause) {
    switch (cause) {
        case RESET_CAUSE_BOR:
        case RESET_CAUSE_CMR:
        case RESET_CAUSE_DMT:
        case RESET_CAUSE_WDT:
            return true;
        default:
            return false;
    }
}

const char *resetCauseToString(reset_cause_t cause) {
    switch (cause) {
        case RESET_CAUSE_POR:
            return "Power-On Reset (POR)";
        case RESET_CAUSE_BOR:
            return "Brown-Out Reset (BOR)";
        case RESET_CAUSE_MCLR:
            return "External Reset (MCLR)";
        case RESET_CAUSE_SWR:
            return "Software Reset (SWR)";
        case RESET_CAUSE_CMR:
            return "Configuration Mismatch Reset (CMR)";
        case RESET_CAUSE_DMT:
            return "Deadman Timer Reset (DMT)";
        case RESET_CAUSE_WDT:
            return "Watchdog Timer Reset (WDT)";
        case RESET_CAUSE_SLEEP:
            return "Wake from Sleep";
        case RESET_CAUSE_IDLE:
            return "Wake from Idle";
        default:
            return "Undefined";
    }
}

void resetCausePrint(void) {
    LOG_REG("RCON", s_last_raw_rcon);
    if (resetCauseIsFault(s_last_reset_cause)) {
        LOG_ERROR("Reset cause: %s (RCON=0x%08lX)\r\n", resetCauseToString(s_last_reset_cause),
                  (unsigned long)s_last_raw_rcon);
    } else {
        LOG_INFO("Reset cause: %s (RCON=0x%08lX)\r\n", resetCauseToString(s_last_reset_cause),
                 (unsigned long)s_last_raw_rcon);
    }
}
