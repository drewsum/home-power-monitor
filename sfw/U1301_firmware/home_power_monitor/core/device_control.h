/*
 * File:   device_control.h
 *
 * System unlock/lock/reset, delay, and device ID helpers for
 * PIC32MZ2048EFM100-I/GJX (U1301).
 *
 * Extracted modules:
 *   - Clock tree / PLL / PBCLK / REFCLK / FSCM: core/pic32mz_clocks.h (#8)
 *   - PMD gating and status:                    core/pmd.h
 *   - DMA status:                               core/dma.h (#15)
 *
 * Planned extractions (tracked in GitHub issues):
 *   - PPSUnlock/PPSLock -> GPIO/PPS module (#10)
 *   - printTimerStatus  -> timers module (#11)
 *   - RNGInitialize     -> crypto module (#20)
 */

#ifndef _DEVICE_CONTROL_H
#define _DEVICE_CONTROL_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>

// Logic level macros
#define HIGH                        1
#define LOW                         0

// System unlock / lock / reset
void deviceUnlock(void);
void deviceLock(void);
void deviceReset(void);

// Blocking software delay loop
void softwareDelay(uint32_t inputDelay);

// TODO(#10): Move PPS lock/unlock helpers to GPIO/PPS module.
void PPSUnlock(void);
void PPSLock(void);

// Device identification helpers
char *getStringSerialNumber(void);
uint32_t getDeviceID(void);
const char *getDeviceIDString(uint32_t device_ID);
uint8_t getRevisionID(void);
const char *getRevisionIDString(uint8_t revision_ID);

// TODO(#11): Move timer diagnostic printer to timers module.
void printTimerStatus(uint8_t timer_number);

// TODO(#20): Move hardware random number generator init to crypto module.
void RNGInitialize(void);

#endif /* _DEVICE_CONTROL_H */
