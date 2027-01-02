/*
 * File:   prefetch.h
 *
 * Prefetch cache and flash wait-state initialization for PIC32MZ2048EFM100
 * running at 200 MHz SYSCLK.
 */

#ifndef _PREFETCH_H
#define _PREFETCH_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/attribs.h>

// Flash wait states for 200 MHz SYSCLK (ECC disabled/locked).
// Per PIC32MZ EF datasheet (DS60001320) Table 37-13:
//   0 WS:   0 < SYSCLK <=  66 MHz
//   1 WS:  66 < SYSCLK <= 133 MHz
//   2 WS: 133 < SYSCLK <= 200 MHz
#define PREFETCH_WAIT_STATES_200MHZ     0b010u

// Predictive prefetch mode (PRECON.PREFEN)
#define PREFETCH_MODE_DISABLED          0b00u
#define PREFETCH_MODE_CPU_INST          0b01u
#define PREFETCH_MODE_CPU_INST_DATA     0b10u
#define PREFETCH_MODE_ANY_ADDR          0b11u

// Initialize the prefetch module and flash wait states for 200 MHz operation.
// Returns true if predictive prefetch is enabled with the expected wait states.
bool prefetchInitialize(void);

// Returns true if a prefetch SEC (Single-bit Error Correction) event was latched.
// Hook into error_handler (issue #25) once implemented.
bool prefetchSECFlagGet(void);

// Clears the latched prefetch SEC event flag.
void prefetchSECFlagClear(void);

// Prints the status of the prefetch module.
void printPrefetchStatus(void);

#endif /* _PREFETCH_H */
