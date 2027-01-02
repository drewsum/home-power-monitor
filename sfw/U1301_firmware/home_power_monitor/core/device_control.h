/*
 * File:   device_control.h
 *
 * System unlock/lock/reset, PMD gating, PPS lock helpers, device ID helpers,
 * and peripheral diagnostic printers for PIC32MZ2048EFM100-I/GJX (U1301).
 *
 * Clock tree, PLL, PBCLK, REFCLK, and FSCM code lives in core/pic32mz_clocks.h.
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

// Disable unused peripheral clocks via PMD1..PMD7 (including USBMD = 1 per #5).
// Locks PMD when finished (PMDL1WAY = ON allows one unlock/lock sequence per reset).
void PMDInitialize(void);

// PPS and PMD lock/unlock helpers (one-way per reset with IOL1WAY/PMDL1WAY = ON)
void PPSUnlock(void);
void PPSLock(void);
void PMDUnlock(void);
void PMDLock(void);

// Device identification helpers
char *getStringSerialNumber(void);
uint32_t getDeviceID(void);
const char *getDeviceIDString(uint32_t device_ID);
uint8_t getRevisionID(void);
const char *getRevisionIDString(uint8_t revision_ID);

// Diagnostic status printers
void printPMDStatus(void);
void printTimerStatus(uint8_t timer_number);
void printDMAStatus(void);

// Initialize the hardware random number generator
void RNGInitialize(void);

#endif /* _DEVICE_CONTROL_H */
