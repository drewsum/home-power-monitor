/*
 * File:   pic32mz_clocks.h
 *
 * System clock tree, PLL, peripheral bus clocks, reference clocks, and
 * Fail-Safe Clock Monitor helpers for PIC32MZ2048EFM100-I/GJX (U1301).
 *
 *   - 8 MHz active CMOS POSC (X1201, EC mode) -> SPLL -> 200 MHz SYSCLK
 *   - 32.768 kHz active CMOS osc (X1202) on RC14/SOSCO/T1CK (drives RTCC per
 *     device errata; keep FSOSCEN = OFF so the internal driver does not fight it)
 *   - PBCLK1..PBCLK5, PBCLK7, PBCLK8 (note: PBCLK6 does not exist on PIC32MZ EF)
 *   - REFCLKO1..REFCLKO4 (no REFCLKO5 on PIC32MZ EF)
 */

#ifndef _PIC32MZ_CLOCKS_H
#define _PIC32MZ_CLOCKS_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>

// System clock frequencies (Hz)
#define SYSCLK_HZ                   200000000u
#define POSC_HZ                     8000000u
#define SOSC_EXT_HZ                 32768u

// Peripheral bus clock dividers (actual divisor = PBDIV + 1)
#define PBCLK1_DIV                  2u      // 100 MHz (always ON; feeds REFCLKO1)
#define PBCLK2_DIV                  2u      // 100 MHz (UART3, I2C1, SPI, PMP)
#define PBCLK3_DIV                  4u      //  50 MHz (ADC, Timers 1-9, IC, OC, CMP)
#define PBCLK4_DIV                  2u      // 100 MHz (GPIO / Ports)
#define PBCLK5_DIV                  2u      // 100 MHz (ETH, SQI, USB, CAN, Crypto, RNG, Flash)
// PBCLK6 is not implemented on PIC32MZ EF devices (DA only).
#define PBCLK7_DIV                  1u      // 200 MHz (CPU, Deadman Timer)
#define PBCLK8_DIV                  2u      // 100 MHz (EBI - disabled on Rev A)

#define PBCLK1_HZ                   (SYSCLK_HZ / PBCLK1_DIV)
#define PBCLK2_HZ                   (SYSCLK_HZ / PBCLK2_DIV)
#define PBCLK3_HZ                   (SYSCLK_HZ / PBCLK3_DIV)
#define PBCLK4_HZ                   (SYSCLK_HZ / PBCLK4_DIV)
#define PBCLK5_HZ                   (SYSCLK_HZ / PBCLK5_DIV)
#define PBCLK7_HZ                   (SYSCLK_HZ / PBCLK7_DIV)
#define PBCLK8_HZ                   (SYSCLK_HZ / PBCLK8_DIV)

// Reference clock 1: RPB1 test/output clock, sourced from PBCLK1 (100 MHz)
// per issue #5 errata (REFCLKO1 cannot divide inputs > 100 MHz).
//   f_out = f_in / (2 * RODIV) = 100 MHz / (2 * 50) = 1 MHz
#define REFCLK1_ROSEL_PBCLK1        0b0001u
#define REFCLK1_RODIV               50u

// Reference clock 2: SQI reference clock (must be enabled before reading SQI
// SFRs per issue #5 errata). Sourced from PBCLK1 (100 MHz), undivided (RODIV = 0).
#define REFCLK2_ROSEL_PBCLK1        0b0001u
#define REFCLK2_RODIV               0u

// Initialize PLL, PBCLK1-PBCLK8 (excluding absent PBCLK6), and REFCLKO1-REFCLKO4.
// Returns true if SPLL is locked, COSC == SPLL, and OSCCONbits.CF == 0.
bool clockInitialize(void);

// Poll OSCCONbits.CF (Fail-Safe Clock Monitor). Latches clock failure flag
// and returns true if a clock failure has occurred.
bool clockFailCheck(void);
bool clockFailFlagGet(void);
void clockFailFlagClear(void);

// Formatting and diagnostic status printer
char *stringFromClockSetting(uint32_t clock_integer);
void printClockStatus(uint32_t input_sysclk);

#endif /* _PIC32MZ_CLOCKS_H */
