/*
 * File:   prefetch.c
 *
 * Prefetch cache and flash wait-state initialization for PIC32MZ2048EFM100
 * (ported from Thermal_Camera core/prefetch.c).
 */

#include <xc.h>
#include <stdio.h>

#include "core/prefetch.h"
#include "core/debug_log.h"

static volatile bool prefetch_sec_event_latched = false;

bool prefetchInitialize(void) {
    LOG_VERBOSE("prefetchInitialize: start\r\n");

    // Configure prefetch module SEC interrupt (vector 168: IFS5/IEC5/IPC42)
    IEC5bits.PREIE = 0;
    IPC42bits.PREIP = 4;
    IPC42bits.PREIS = 2;
    IFS5bits.PREIF = 0;

    // Set prefetch module access time to 2 wait states for 200 MHz SYSCLK
    PRECONbits.PFMWS = PREFETCH_WAIT_STATES_200MHZ;

    // Enable predictive prefetch for CPU instructions only
    PRECONbits.PREFEN = PREFETCH_MODE_CPU_INST;

    // Enable prefetch SEC event interrupt
    PRECONbits.PFMSECEN = 1;
    IEC5bits.PREIE = 1;

    LOG_REG("PRECON", PRECON);
    LOG_REG("IPC42", IPC42);
    LOG_REG("IEC5", IEC5);
    LOG_REG("IFS5", IFS5);

    bool ok = (PRECONbits.PREFEN == PREFETCH_MODE_CPU_INST) &&
              (PRECONbits.PFMWS == PREFETCH_WAIT_STATES_200MHZ);
    if (ok) {
        LOG_INFO("Prefetch initialized: PREFEN=%u, PFMWS=%u\r\n", (unsigned)PRECONbits.PREFEN,
                 (unsigned)PRECONbits.PFMWS);
    } else {
        LOG_ERROR("Prefetch init mismatch: PREFEN=%u, PFMWS=%u\r\n", (unsigned)PRECONbits.PREFEN,
                  (unsigned)PRECONbits.PFMWS);
    }
    return ok;
}

bool prefetchSECFlagGet(void) {
    return prefetch_sec_event_latched;
}

void prefetchSECFlagClear(void) {
    prefetch_sec_event_latched = false;
}

void __ISR(_PREFETCH_VECTOR, ipl4SRS) prefetchSECEventISR(void) {

    // Reset SEC event counter
    PRESTATbits.PFMSECCNT = 0;

    // TODO(#25): Forward latched SEC flag to error_handler.
    prefetch_sec_event_latched = true;

    // Clear interrupt flag
    IFS5bits.PREIF = 0;
}

void printPrefetchStatus(void) {

    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    LOG_INFO("Prefetch Module Status:\r\n");
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    Prefetch Module Enable Status: ");

    switch (PRECONbits.PREFEN) {
        case PREFETCH_MODE_DISABLED:
            terminalTextAttributes(RED_COLOR, BLACK_COLOR, NORMAL_FONT);
            printf("Predictive prefetch disabled\r\n");
            break;
        case PREFETCH_MODE_CPU_INST:
            terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
            printf("Predictive prefetch enabled for CPU instructions only\r\n");
            break;
        case PREFETCH_MODE_CPU_INST_DATA:
            terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
            printf("Predictive prefetch enabled for CPU instructions and CPU data\r\n");
            break;
        case PREFETCH_MODE_ANY_ADDR:
            terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
            printf("Predictive prefetch enabled for any address\r\n");
            break;
    }

    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    PFM Access Time: %u wait states\r\n", (unsigned)PRECONbits.PFMWS);
    terminalTextAttributes(PRECONbits.PFMSECEN ? GREEN_COLOR : RED_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    Prefetch SEC Interrupt: %s\r\n", PRECONbits.PFMSECEN ? "Enabled" : "Disabled");
    terminalTextAttributes(PRESTATbits.PFMDED ? RED_COLOR : GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    Prefetch Double-bit Error (DED): %s\r\n",
           PRESTATbits.PFMDED ? "Detected" : "Not Detected");
    terminalTextAttributes(PRESTATbits.PFMSEC ? YELLOW_COLOR : GREEN_COLOR, BLACK_COLOR,
                           NORMAL_FONT);
    printf("    Prefetch Single-bit Error (SEC): %s (count: %u)\r\n",
           PRESTATbits.PFMSEC ? "Corrected" : "Not Detected", (unsigned)PRESTATbits.PFMSECCNT);
    terminalTextAttributesReset();
}
