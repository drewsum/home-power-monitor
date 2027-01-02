#ifndef _PIC32MZEF_CONFIGURATION_H
#define _PIC32MZEF_CONFIGURATION_H

// PIC32MZ2048EFM100 Configuration Bit Settings
// Board clocks: 8 MHz external oscillator on OSC1 (X1201, PIC32MZ_POSC_EC, pad K1)
//               32.768 kHz external oscillator on SOSCO (X1202, PIC32MZ_SOSC_EC, pad K10)
//                 -> Drives RTCC per PIC32MZ EF errata (FSOSCEN = OFF keeps the internal
//                    crystal driver disabled so it does not fight the CMOS oscillator).
// ICSP pins:    RB6/PGEC2 (pad B1), RB7/PGED2 (pad C1) -> ICESEL = ICS_PGx2

// DEVCFG3
#pragma config USERID = 0xFFFF
#pragma config FMIIEN = OFF             // Ethernet RMII/MII Enable (RMII Enabled)
#pragma config FETHIO = ON              // Ethernet I/O Pin Select (Default Ethernet I/O)
// One-way lock decisions (Rev A):
//   PGL1WAY  = ON  -> Allow one permission group lock reconfiguration per reset.
//   PMDL1WAY = ON  -> Allow one PMD lock reconfiguration per reset (all PMD gating
//                     is done once during startup in PMDInitialize()).
//   IOL1WAY  = ON  -> Allow one PPS lock reconfiguration per reset (all PPS routing
//                     is done once during startup).
#pragma config PGL1WAY = ON             // Permission Group Lock One Way Configuration
#pragma config PMDL1WAY = ON            // Peripheral Module Disable Configuration
#pragma config IOL1WAY = ON             // Peripheral Pin Select Configuration
#pragma config FUSBIDIO = OFF           // USB USBID Selection (Controlled by Port Function)

// DEVCFG2 (8 MHz POSC / 1 * 50 / 2 = 200 MHz SYSCLK)
#pragma config FPLLIDIV = DIV_1         // System PLL Input Divider (1x Divider -> 8 MHz)
#pragma config FPLLRNG = RANGE_5_10_MHZ // System PLL Input Range (5-10 MHz Input)
#pragma config FPLLICLK = PLL_POSC      // System PLL Input Clock Selection (POSC)
#pragma config FPLLMULT = MUL_50        // System PLL Multiplier (50x -> 400 MHz VCO)
#pragma config FPLLODIV = DIV_2         // System PLL Output Clock Divider (2x -> 200 MHz SYSCLK)
#pragma config UPLLFSEL = FREQ_24MHZ    // USB PLL Input Frequency Selection

// DEVCFG1
#pragma config FNOSC = SPLL             // Oscillator Selection Bits (System PLL)
#pragma config DMTINTV = WIN_127_128    // DMT Count Window Interval
#pragma config FSOSCEN = OFF            // Secondary Oscillator Enable (OFF: external CMOS osc X1202 drives SOSCO for RTCC per errata)
#pragma config IESO = OFF               // Internal/External Switch Over (OFF: X1201 is active CMOS EC osc; FSCM handles faults)
#pragma config POSCMOD = EC             // Primary Oscillator Configuration (External clock mode)
#pragma config OSCIOFNC = OFF           // CLKO Output Signal Active on OSCO Pin (Disabled)
#pragma config FCKSM = CSECME           // Clock Switching and Monitor Selection (Clock switching + FSCM enabled for fallback/monitoring)
#pragma config WDTPS = PS1048576        // Watchdog Timer Postscaler
#pragma config WDTSPGM = STOP           // Watchdog Timer Stop During Flash Programming
#pragma config WINDIS = NORMAL          // Watchdog Timer Window Mode
#pragma config FWDTEN = OFF             // Watchdog Timer Enable (Disabled for bring-up)
#pragma config FWDTWINSZ = WINSZ_75     // Watchdog Timer Window Size
#pragma config DMTCNT = DMT31           // Deadman Timer Count Selection
#pragma config FDMTEN = OFF             // Deadman Timer Enable (Disabled for bring-up)

// DEVCFG0
#pragma config DEBUG = OFF              // Background Debugger Enable (Managed by MPLAB/PICkit 4)
#pragma config JTAGEN = OFF             // JTAG Enable (Disabled)
#pragma config ICESEL = ICS_PGx2        // ICE/ICD Comm Channel Select (PGEC2/PGED2: RB6/RB7)
#pragma config TRCEN = OFF              // Trace Enable (Disabled)
#pragma config BOOTISA = MIPS32         // Boot ISA Selection (MIPS32)
#pragma config FECCCON = OFF_LOCKED     // Dynamic Flash ECC Configuration
#pragma config FSLEEP = OFF             // Flash Sleep Mode
#pragma config DBGPER = PG_ALL          // Debug Mode CPU Access Permission
#pragma config SMCLR = MCLR_NORM        // Soft Master Clear Enable
#pragma config SOSCGAIN = GAIN_2X       // Secondary Oscillator Gain Control
#pragma config SOSCBOOST = ON           // Secondary Oscillator Boost Kick Start Enable
#pragma config POSCGAIN = GAIN_2X       // Primary Oscillator Gain Control
#pragma config POSCBOOST = ON           // Primary Oscillator Boost Kick Start Enable
#pragma config EJTAGBEN = NORMAL        // EJTAG Boot Enable

// DEVCP0
#pragma config CP = OFF                 // Code Protect (Disabled)

// SEQ3
#pragma config TSEQ = 0xFFFF            // Boot Flash True Sequence Number
#pragma config CSEQ = 0x0               // Boot Flash Complement Sequence Number

#endif /* _PIC32MZEF_CONFIGURATION_H */
