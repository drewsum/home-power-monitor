/*
 * File:   prefetch.c
 *
 * Prefetch cache and flash wait-state initialization for PIC32MZ2048EFM100
 * (ported from Thermal_Camera core/prefetch.c).
 */

#include <xc.h>
#include <stdio.h>

#include "core/prefetch.h"

static volatile bool prefetch_sec_event_latched = false;

bool prefetchInitialize(void) {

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

    return (PRECONbits.PREFEN == PREFETCH_MODE_CPU_INST) &&
           (PRECONbits.PFMWS == PREFETCH_WAIT_STATES_200MHZ);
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

    // Latch SEC flag (to be forwarded to error_handler when issue #25 lands)
    prefetch_sec_event_latched = true;

    // Clear interrupt flag
    IFS5bits.PREIF = 0;
}

void printPrefetchStatus(void) {

    printf("Prefetch Module Status:\r\n");
    printf("    Prefetch Module Enable Status: ");

    switch (PRECONbits.PREFEN) {
        case PREFETCH_MODE_DISABLED:
            printf("Predictive prefetch disabled\r\n");
            break;
        case PREFETCH_MODE_CPU_INST:
            printf("Predictive prefetch enabled for CPU instructions only\r\n");
            break;
        case PREFETCH_MODE_CPU_INST_DATA:
            printf("Predictive prefetch enabled for CPU instructions and CPU data\r\n");
            break;
        case PREFETCH_MODE_ANY_ADDR:
            printf("Predictive prefetch enabled for any address\r\n");
            break;
    }

    printf("    PFM Access Time: %u wait states\r\n", (unsigned)PRECONbits.PFMWS);
    printf("    Prefetch SEC Interrupt: %s\r\n", PRECONbits.PFMSECEN ? "Enabled" : "Disabled");
    printf("    Prefetch Double-bit Error (DED): %s\r\n", PRESTATbits.PFMDED ? "Detected" : "Not Detected");
    printf("    Prefetch Single-bit Error (SEC): %s (count: %u)\r\n",
           PRESTATbits.PFMSEC ? "Corrected" : "Not Detected",
           (unsigned)PRESTATbits.PFMSECCNT);
}
