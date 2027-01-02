/*
 * File:   pmd.h
 *
 * Peripheral Module Disable (PMD) gating and status helpers for
 * PIC32MZ2048EFM100-I/GJX (U1301).
 */

#ifndef _PMD_H
#define _PMD_H

#include <xc.h>

// Disable unused peripheral clocks via PMD1..PMD7 (including USBMD = 1 per #5).
// Locks PMD when finished (PMDL1WAY = ON allows one unlock/lock sequence per reset).
void PMDInitialize(void);

// PMD lock/unlock helpers (one-way per reset with PMDL1WAY = ON)
void PMDUnlock(void);
void PMDLock(void);

// Print enable/disable status of all PMD1..PMD7 modules
void printPMDStatus(void);

#endif /* _PMD_H */
