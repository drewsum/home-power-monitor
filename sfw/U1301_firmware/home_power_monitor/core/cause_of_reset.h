/*
 * File:   cause_of_reset.h
 *
 * RCON reset-cause capture, clearing, string lookup, and color-coded boot
 * reporting for PIC32MZ2048EFM100-I/GJX (U1301).
 */

#ifndef _CAUSE_OF_RESET_H
#define _CAUSE_OF_RESET_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    RESET_CAUSE_UNDEFINED = 0,
    RESET_CAUSE_POR,
    RESET_CAUSE_BOR,
    RESET_CAUSE_MCLR,
    RESET_CAUSE_SWR,
    RESET_CAUSE_CMR,
    RESET_CAUSE_DMT,
    RESET_CAUSE_WDT,
    RESET_CAUSE_SLEEP,
    RESET_CAUSE_IDLE
} reset_cause_t;

/* Capture and clear RCON reset flags at boot (call once during startup) */
reset_cause_t resetCauseCapture(void);

/* Read cached reset cause and raw RCON register value captured at boot */
reset_cause_t resetCauseGet(void);
uint32_t resetCauseGetRaw(void);

/* Helper classification and human-readable description */
bool resetCauseIsFault(reset_cause_t cause);
const char *resetCauseToString(reset_cause_t cause);

/* Emit color-coded boot log line for the captured reset cause */
void resetCausePrint(void);

#endif /* _CAUSE_OF_RESET_H */
