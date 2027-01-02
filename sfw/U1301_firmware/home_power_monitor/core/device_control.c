/*
 * File:   device_control.c
 *
 * System clock tree, peripheral bus clocks, reference clocks, PMD gating,
 * and device diagnostic helpers for PIC32MZ2048EFM100-I/GJX (U1301).
 *
 * Ported from Thermal_Camera core/device_control.c and application/power_saving.c,
 * adapted for PIC32MZ EF registers and Rev A home-power-monitor hardware.
 *
 * NOTE on X1202 (32.768 kHz CMOS oscillator on RC14/SOSCO/T1CK):
 *   Per owner verification against PIC32MZ EF errata, driving SOSCO from an
 *   external CMOS oscillator with SOSCI unconnected and FSOSCEN = OFF properly
 *   clocks the RTCC (and can also clock Timer1 on T1CK).
 */

#include <xc.h>
#include <stdio.h>
#include <sys/attribs.h>

#include "core/device_control.h"

// Private prototypes
static void PLLInitialize(void);
static void PBCLK1Initialize(void);
static void PBCLK2Initialize(void);
static void PBCLK3Initialize(void);
static void PBCLK4Initialize(void);
static void PBCLK5Initialize(void);
static void PBCLK7Initialize(void);
static void PBCLK8Initialize(void);
static void REFCLK1Initialize(void);
static void REFCLK2Initialize(void);
static void REFCLK3Initialize(void);
static void REFCLK4Initialize(void);
static uint32_t refclkSourceHz(uint32_t rosel, uint32_t input_sysclk);
static void printDMAChannel(uint8_t ch, uint32_t con, uint32_t ssa, uint32_t ssiz,
                            uint32_t sptr, uint32_t dsa, uint32_t dsiz, uint32_t dptr,
                            uint32_t csiz, uint32_t cptr, uint32_t dat);

// Latched clock failure flag (to be forwarded to error_handler when issue #25 lands)
static volatile bool clock_failure_latched = false;

void deviceUnlock(void) {
    SYSKEY = 0x00000000;
    SYSKEY = 0xAA996655;
    SYSKEY = 0x556699AA;
}

void deviceLock(void) {
    SYSKEY = 0x00000000;
}

void deviceReset(void) {
    __builtin_disable_interrupts();
    deviceUnlock();
    RSWRSTSET = 1;
    (void)RSWRST;
    while (true) {
        Nop();
    }
}

void softwareDelay(uint32_t inputDelay) {
    while (inputDelay > 0u) {
        Nop();
        inputDelay--;
    }
}

bool clockInitialize(void) {

    deviceUnlock();

    // Allow clock and PLL reconfiguration
    OSCCONbits.CLKLOCK = 0;

    // Configure peripheral bus clocks first (PBCLK1 feeds REFCLKO1 and REFCLKO2)
    PBCLK1Initialize();
    PBCLK2Initialize();
    PBCLK3Initialize();
    PBCLK4Initialize();
    PBCLK5Initialize();
    // PBCLK6 does not exist on PIC32MZ EF
    PBCLK7Initialize();
    PBCLK8Initialize();

    // Configure System PLL: 8 MHz POSC / 1 * 50 / 2 = 200 MHz SYSCLK
    PLLInitialize();

    // Wait for PLL lock (DIVSPLLRDY / SPDIVRDY on PIC32MZ EF)
    while (CLKSTATbits.DIVSPLLRDY == 0) {
        Nop();
    }

    // Ensure system clock source is SPLL (0b001)
    if (OSCCONbits.COSC != 0b001) {
        OSCCONbits.NOSC = 0b001;
        OSCCONbits.OSWEN = 1;
        while (OSCCONbits.OSWEN == 1) {
            Nop();
        }
    }

    // Configure reference clocks after PBCLK1 is stable
    REFCLK1Initialize();
    REFCLK2Initialize();
    REFCLK3Initialize();
    REFCLK4Initialize();

    // Lock clock and PLL settings
    OSCCONbits.CLKLOCK = 1;

    deviceLock();

    return (CLKSTATbits.DIVSPLLRDY != 0) &&
           (OSCCONbits.COSC == 0b001) &&
           (OSCCONbits.CF == 0);
}

static void PLLInitialize(void) {
    // 8 MHz EC POSC -> 5-10 MHz PLL input range
    SPLLCONbits.PLLRANGE = 0b001;   // 5-10 MHz
    SPLLCONbits.PLLICLK  = 0;       // POSC
    SPLLCONbits.PLLIDIV  = 0b000;   // Divide by 1 -> 8 MHz
    SPLLCONbits.PLLMULT  = 49u;     // Multiply by 50 -> 400 MHz VCO
    SPLLCONbits.PLLODIV  = 0b001;   // Divide by 2 -> 200 MHz SYSCLK
}

static void PBCLK1Initialize(void) {
    // PBCLK1 cannot be disabled (always ON); divider = 2 -> 100 MHz
    while (PB1DIVbits.PBDIVRDY == 0) { Nop(); }
    PB1DIVbits.PBDIV = PBCLK1_DIV - 1u;
    while (PB1DIVbits.PBDIVRDY == 0) { Nop(); }
}

static void PBCLK2Initialize(void) {
    // UART3, I2C1, SPI, PMP; divider = 2 -> 100 MHz
    while (PB2DIVbits.PBDIVRDY == 0) { Nop(); }
    PB2DIVbits.PBDIV = PBCLK2_DIV - 1u;
    while (PB2DIVbits.PBDIVRDY == 0) { Nop(); }
    PB2DIVbits.ON = 1;
}

static void PBCLK3Initialize(void) {
    // ADC, Timers 1-9, IC, OC, Comparators; divider = 4 -> 50 MHz
    while (PB3DIVbits.PBDIVRDY == 0) { Nop(); }
    PB3DIVbits.PBDIV = PBCLK3_DIV - 1u;
    while (PB3DIVbits.PBDIVRDY == 0) { Nop(); }
    PB3DIVbits.ON = 1;
}

static void PBCLK4Initialize(void) {
    // Ports / GPIO; divider = 2 -> 100 MHz
    while (PB4DIVbits.PBDIVRDY == 0) { Nop(); }
    PB4DIVbits.PBDIV = PBCLK4_DIV - 1u;
    while (PB4DIVbits.PBDIVRDY == 0) { Nop(); }
    PB4DIVbits.ON = 1;
}

static void PBCLK5Initialize(void) {
    // Flash, Crypto, RNG, USB, CAN, Ethernet MAC, SQI; divider = 2 -> 100 MHz
    while (PB5DIVbits.PBDIVRDY == 0) { Nop(); }
    PB5DIVbits.PBDIV = PBCLK5_DIV - 1u;
    while (PB5DIVbits.PBDIVRDY == 0) { Nop(); }
    PB5DIVbits.ON = 1;
}

static void PBCLK7Initialize(void) {
    // CPU, Deadman Timer; divider = 1 -> 200 MHz
    while (PB7DIVbits.PBDIVRDY == 0) { Nop(); }
    PB7DIVbits.PBDIV = PBCLK7_DIV - 1u;
    while (PB7DIVbits.PBDIVRDY == 0) { Nop(); }
    PB7DIVbits.ON = 1;
}

static void PBCLK8Initialize(void) {
    // EBI (unused on Rev A); configure divider = 2 and gate OFF
    while (PB8DIVbits.PBDIVRDY == 0) { Nop(); }
    PB8DIVbits.PBDIV = PBCLK8_DIV - 1u;
    while (PB8DIVbits.PBDIVRDY == 0) { Nop(); }
    PB8DIVbits.ON = 0;
}

static void REFCLK1Initialize(void) {
    // REFCLKO1 on RPB1 (PPS RPB1R = 0b1111 configured in GPIO/PPS init, issue #10).
    // Sourced from PBCLK1 (100 MHz) per issue #5 errata: REFCLKO1 cannot divide
    // inputs above 100 MHz. Output = 100 MHz / (2 * 50) = 1 MHz.
    REFO1CONbits.ON = 0;
    while (REFO1CONbits.ACTIVE != 0) { Nop(); }
    REFO1CONbits.ROSEL = REFCLK1_ROSEL_PBCLK1;
    REFO1CONbits.RODIV = REFCLK1_RODIV;
    REFO1TRIM = 0;
    REFO1CONbits.SIDL = 1;
    REFO1CONbits.RSLP = 0;
    REFO1CONbits.OE   = 1;
    REFO1CONbits.ON   = 1;
}

static void REFCLK2Initialize(void) {
    // REFCLKO2 feeds SQI1 (W25Q128JVP). Must be enabled before reading SQI SFRs
    // per issue #5 errata to prevent a CPU stall.
    // Sourced from PBCLK1 (100 MHz), undivided (RODIV = 0).
    REFO2CONbits.ON = 0;
    while (REFO2CONbits.ACTIVE != 0) { Nop(); }
    REFO2CONbits.ROSEL = REFCLK2_ROSEL_PBCLK1;
    REFO2CONbits.RODIV = REFCLK2_RODIV;
    REFO2TRIM = 0;
    REFO2CONbits.SIDL = 0;  // Keep running in Idle for in-flight SQI transfers
    REFO2CONbits.RSLP = 0;
    REFO2CONbits.OE   = 0;
    REFO2CONbits.ON   = 1;
}

static void REFCLK3Initialize(void) {
    REFO3CONbits.ON    = 0;
    REFO3CONbits.RODIV = 0;
    REFO3CONbits.SIDL  = 1;
    REFO3CONbits.OE    = 0;
    REFO3CONbits.RSLP  = 0;
}

static void REFCLK4Initialize(void) {
    REFO4CONbits.ON    = 0;
    REFO4CONbits.RODIV = 0;
    REFO4CONbits.SIDL  = 1;
    REFO4CONbits.OE    = 0;
    REFO4CONbits.RSLP  = 0;
}

void PMDInitialize(void) {
    // Unlock PMD (PMDL1WAY = ON allows one unlock/lock sequence per reset)
    PMDUnlock();

    // PMD1: Keep ADC enabled; disable CVREF
    PMD1bits.ADCMD = 0;
    PMD1bits.CVRMD = 1;

    // PMD2: Disable analog comparators
    PMD2bits.CMP1MD = 1;
    PMD2bits.CMP2MD = 1;

    // PMD3: Disable all Input Capture and Output Compare modules
    PMD3bits.IC1MD = 1;
    PMD3bits.IC2MD = 1;
    PMD3bits.IC3MD = 1;
    PMD3bits.IC4MD = 1;
    PMD3bits.IC5MD = 1;
    PMD3bits.IC6MD = 1;
    PMD3bits.IC7MD = 1;
    PMD3bits.IC8MD = 1;
    PMD3bits.IC9MD = 1;
    PMD3bits.OC1MD = 1;
    PMD3bits.OC2MD = 1;
    PMD3bits.OC3MD = 1;
    PMD3bits.OC4MD = 1;
    PMD3bits.OC5MD = 1;
    PMD3bits.OC6MD = 1;
    PMD3bits.OC7MD = 1;
    PMD3bits.OC8MD = 1;
    PMD3bits.OC9MD = 1;

    // PMD4: Keep Timers 1-9 enabled for system tick, sampling, and diagnostics
    PMD4bits.T1MD = 0;
    PMD4bits.T2MD = 0;
    PMD4bits.T3MD = 0;
    PMD4bits.T4MD = 0;
    PMD4bits.T5MD = 0;
    PMD4bits.T6MD = 0;
    PMD4bits.T7MD = 0;
    PMD4bits.T8MD = 0;
    PMD4bits.T9MD = 0;

    // PMD5: Keep UART3 and I2C1 enabled; disable unused serial, CAN, and USB
    // (USBMD = 1 per issue #5: VUSB3V3 is tied to ground, VBUS/USBID are NC)
    PMD5bits.U1MD   = 1;
    PMD5bits.U2MD   = 1;
    PMD5bits.U3MD   = 0;
    PMD5bits.U4MD   = 1;
    PMD5bits.U5MD   = 1;
    PMD5bits.U6MD   = 1;
    PMD5bits.SPI1MD = 1;
    PMD5bits.SPI2MD = 1;
    PMD5bits.SPI3MD = 1;
    PMD5bits.SPI4MD = 1;
    PMD5bits.SPI5MD = 1;
    PMD5bits.SPI6MD = 1;
    PMD5bits.I2C1MD = 0;
    PMD5bits.I2C2MD = 1;
    PMD5bits.I2C3MD = 1;
    PMD5bits.I2C4MD = 1;
    PMD5bits.I2C5MD = 1;
    PMD5bits.USBMD  = 1;
    PMD5bits.CAN1MD = 1;
    PMD5bits.CAN2MD = 1;

    // PMD6: Keep RTCC, REFCLKO1, REFCLKO2, SQI1, and ETH enabled;
    // disable REFCLKO3, REFCLKO4, PMP, and EBI
    PMD6bits.RTCCMD  = 0;
    PMD6bits.REFO1MD = 0;
    PMD6bits.REFO2MD = 0;
    PMD6bits.REFO3MD = 1;
    PMD6bits.REFO4MD = 1;
    PMD6bits.PMPMD   = 1;
    PMD6bits.EBIMD   = 1;
    PMD6bits.SQI1MD  = 0;
    PMD6bits.ETHMD   = 0;

    // PMD7: Keep DMA and RNG enabled; disable Crypto engine
    PMD7bits.DMAMD   = 0;
    PMD7bits.RNGMD   = 0;
    PMD7bits.CRYPTMD = 1;

    PMDLock();
}

bool clockFailCheck(void) {
    if (OSCCONbits.CF != 0) {
        clock_failure_latched = true;
        return true;
    }
    return false;
}

bool clockFailFlagGet(void) {
    return clock_failure_latched;
}

void clockFailFlagClear(void) {
    clock_failure_latched = false;
}

void PPSUnlock(void) {
    deviceUnlock();
    CFGCONbits.IOLOCK = 0;
    deviceLock();
}

void PPSLock(void) {
    deviceUnlock();
    CFGCONbits.IOLOCK = 1;
    deviceLock();
}

void PMDUnlock(void) {
    deviceUnlock();
    CFGCONbits.PMDLOCK = 0;
    deviceLock();
}

void PMDLock(void) {
    deviceUnlock();
    CFGCONbits.PMDLOCK = 1;
    deviceLock();
}

char *getStringSerialNumber(void) {
    static char return_string[20];
    sprintf(return_string, "0x%08lX%08lX",
            (unsigned long)(*((volatile uint32_t *)0xBFC54024u)),
            (unsigned long)(*((volatile uint32_t *)0xBFC54020u)));
    return return_string;
}

uint32_t getDeviceID(void) {
    return (*((volatile uint32_t *)0xBF800020u)) & 0x0FFFFFFFu;
}

const char *getDeviceIDString(uint32_t device_ID) {
    switch (device_ID) {
        case 0x720B053u: return "PIC32MZ0512EFE100";
        case 0x7210053u: return "PIC32MZ0512EFF100";
        case 0x7238053u: return "PIC32MZ0512EFK100";
        case 0x720C053u: return "PIC32MZ1024EFE100";
        case 0x7211053u: return "PIC32MZ1024EFF100";
        case 0x7239053u: return "PIC32MZ1024EFK100";
        case 0x720D053u: return "PIC32MZ1024EFG100";
        case 0x7212053u: return "PIC32MZ1024EFH100";
        case 0x723A053u: return "PIC32MZ1024EFM100";
        case 0x720E053u: return "PIC32MZ2048EFG100";
        case 0x7213053u: return "PIC32MZ2048EFH100";
        case 0x723B053u: return "PIC32MZ2048EFM100";
        default:         return "Undefined";
    }
}

uint8_t getRevisionID(void) {
    return (uint8_t)(((*((volatile uint32_t *)0xBF800020u)) & 0xF0000000u) >> 28);
}

const char *getRevisionIDString(uint8_t revision_ID) {
    switch (revision_ID) {
        case 0x1u: return "A1";
        case 0x3u: return "A3";
        case 0x6u: return "B2";
        default:   return "Undefined";
    }
}

char *stringFromClockSetting(uint32_t clock_integer) {
    static char return_string[20];
    if (clock_integer >= 1000000u) {
        sprintf(return_string, "%.2f MHz", (double)clock_integer / 1000000.0);
    } else if (clock_integer >= 1000u) {
        sprintf(return_string, "%.2f kHz", (double)clock_integer / 1000.0);
    } else if (clock_integer > 0u) {
        sprintf(return_string, "%lu Hz", (unsigned long)clock_integer);
    } else {
        sprintf(return_string, "Disabled");
    }
    return return_string;
}

static uint32_t refclkSourceHz(uint32_t rosel, uint32_t input_sysclk) {
    switch (rosel) {
        case 0b0000u: return input_sysclk;
        case 0b0001u: return input_sysclk / (PB1DIVbits.PBDIV + 1u);
        case 0b0010u: return POSC_HZ;
        case 0b0011u: return 8000000u;      // FRC
        case 0b0100u: return 32768u;        // LPRC (nominal ~32.768 kHz)
        case 0b0101u: return SOSC_EXT_HZ;   // SOSC
        case 0b0111u: return input_sysclk;  // SPLL
        default:      return 0u;
    }
}

void printClockStatus(uint32_t input_sysclk) {
    printf("System Clock Settings:\r\n");
    printf("    SYSCLK: %s\r\n", stringFromClockSetting(input_sysclk));

    printf("    Current Oscillator (COSC): ");
    switch (OSCCONbits.COSC) {
        case 0b000u: printf("FRC (FRCDIV)\r\n"); break;
        case 0b001u: printf("System PLL (SPLL)\r\n"); break;
        case 0b010u: printf("Primary Oscillator (POSC)\r\n"); break;
        case 0b100u: printf("Secondary Oscillator (SOSC)\r\n"); break;
        case 0b101u: printf("Internal Low-Power RC (LPRC)\r\n"); break;
        case 0b110u: printf("Back-up Fast RC (BFRC - FSCM fallback!)\r\n"); break;
        case 0b111u: printf("FRC (FRCDIV)\r\n"); break;
        default:     printf("Reserved (%u)\r\n", (unsigned)OSCCONbits.COSC); break;
    }

    printf("    Dream Mode: %s\r\n", OSCCONbits.DRMEN ? "Enabled" : "Disabled");

    printf("    Boot PLL: IDIV=%u, MULT=%u, ODIV=%u\r\n",
           (unsigned)(DEVCFG2bits.FPLLIDIV + 1u),
           (unsigned)(DEVCFG2bits.FPLLMULT + 1u),
           (unsigned)(1u << DEVCFG2bits.FPLLODIV));
    printf("    Operational PLL: IDIV=%u, MULT=%u, ODIV=%u\r\n",
           (unsigned)(SPLLCONbits.PLLIDIV + 1u),
           (unsigned)(SPLLCONbits.PLLMULT + 1u),
           (unsigned)(1u << SPLLCONbits.PLLODIV));
    printf("    SPLL Clock Source: %s\r\n", SPLLCONbits.PLLICLK ? "FRC" : "POSC");
    printf("    SPLL Input Range: ");
    switch (SPLLCONbits.PLLRANGE) {
        case 0b000u: printf("Bypass\r\n"); break;
        case 0b001u: printf("5-10 MHz\r\n"); break;
        case 0b010u: printf("8-16 MHz\r\n"); break;
        case 0b011u: printf("13-26 MHz\r\n"); break;
        case 0b100u: printf("21-42 MHz\r\n"); break;
        case 0b101u: printf("34-64 MHz\r\n"); break;
        default:     printf("Reserved (%u)\r\n", (unsigned)SPLLCONbits.PLLRANGE); break;
    }

    // Reference clocks (REFCLKO1..REFCLKO4)
    const struct {
        uint8_t num;
        uint32_t on;
        uint32_t rosel;
        uint32_t rodiv;
    } refos[4] = {
        { 1u, REFO1CONbits.ON, REFO1CONbits.ROSEL, REFO1CONbits.RODIV },
        { 2u, REFO2CONbits.ON, REFO2CONbits.ROSEL, REFO2CONbits.RODIV },
        { 3u, REFO3CONbits.ON, REFO3CONbits.ROSEL, REFO3CONbits.RODIV },
        { 4u, REFO4CONbits.ON, REFO4CONbits.ROSEL, REFO4CONbits.RODIV },
    };
    for (uint8_t i = 0u; i < 4u; i++) {
        if (!refos[i].on) {
            printf("    REFCLK%u: Disabled\r\n", (unsigned)refos[i].num);
        } else {
            uint32_t src = refclkSourceHz(refos[i].rosel, input_sysclk);
            uint32_t out = refos[i].rodiv ? (src / (2u * refos[i].rodiv)) : src;
            printf("    REFCLK%u: %s (ROSEL=%u, RODIV=%lu)\r\n",
                   (unsigned)refos[i].num,
                   stringFromClockSetting(out),
                   (unsigned)refos[i].rosel,
                   (unsigned long)refos[i].rodiv);
        }
    }

    // Peripheral bus clocks (PBCLK6 does not exist on PIC32MZ EF)
    printf("    PBCLK1: %s (always ON)\r\n",
           stringFromClockSetting(input_sysclk / (PB1DIVbits.PBDIV + 1u)));
    printf("    PBCLK2: %s\r\n", PB2DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB2DIVbits.PBDIV + 1u)) : "Disabled");
    printf("    PBCLK3: %s\r\n", PB3DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB3DIVbits.PBDIV + 1u)) : "Disabled");
    printf("    PBCLK4: %s\r\n", PB4DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB4DIVbits.PBDIV + 1u)) : "Disabled");
    printf("    PBCLK5: %s\r\n", PB5DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB5DIVbits.PBDIV + 1u)) : "Disabled");
    printf("    PBCLK7: %s\r\n", PB7DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB7DIVbits.PBDIV + 1u)) : "Disabled");
    printf("    PBCLK8: %s\r\n", PB8DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB8DIVbits.PBDIV + 1u)) : "Disabled");

    printf("    Clock Settings: %s\r\n", OSCCONbits.CLKLOCK ? "Locked" : "Unlocked");
    printf("    Clock Fail (OSCCON.CF): %s (latched: %s)\r\n",
           OSCCONbits.CF ? "Detected" : "Not Detected",
           clock_failure_latched ? "Yes" : "No");
    printf("    WAIT instruction enters: %s Mode\r\n", OSCCONbits.SLPEN ? "Sleep" : "Idle");

    printf("    Oscillator Ready Status:\r\n");
    printf("        LPRC: %s\r\n", CLKSTATbits.LPRCRDY ? "Ready" : "Not Ready");
    printf("        SOSC: %s\r\n", CLKSTATbits.SOSCRDY ? "Ready" : "Not Ready");
    printf("        POSC: %s\r\n", CLKSTATbits.POSCRDY ? "Ready" : "Not Ready");
    printf("        SPLL: %s\r\n", CLKSTATbits.DIVSPLLRDY ? "Ready" : "Not Ready");
    printf("        FRC:  %s\r\n", CLKSTATbits.FRCRDY ? "Ready" : "Not Ready");
}

void printPMDStatus(void) {
    printf("Peripheral Module Disable Status:\r\n");

    // PMD1
    printf("    ADC Enabled:                %s\r\n", PMD1bits.ADCMD ? "F" : "T");
    printf("    Comparator VREF Enabled:    %s\r\n", PMD1bits.CVRMD ? "F" : "T");

    // PMD2
    printf("    Comparator 1 Enabled:       %s\r\n", PMD2bits.CMP1MD ? "F" : "T");
    printf("    Comparator 2 Enabled:       %s\r\n", PMD2bits.CMP2MD ? "F" : "T");

    // PMD3
    printf("    IC1..IC9 Enabled:           %s %s %s %s %s %s %s %s %s\r\n",
           PMD3bits.IC1MD ? "F" : "T", PMD3bits.IC2MD ? "F" : "T", PMD3bits.IC3MD ? "F" : "T",
           PMD3bits.IC4MD ? "F" : "T", PMD3bits.IC5MD ? "F" : "T", PMD3bits.IC6MD ? "F" : "T",
           PMD3bits.IC7MD ? "F" : "T", PMD3bits.IC8MD ? "F" : "T", PMD3bits.IC9MD ? "F" : "T");
    printf("    OC1..OC9 Enabled:           %s %s %s %s %s %s %s %s %s\r\n",
           PMD3bits.OC1MD ? "F" : "T", PMD3bits.OC2MD ? "F" : "T", PMD3bits.OC3MD ? "F" : "T",
           PMD3bits.OC4MD ? "F" : "T", PMD3bits.OC5MD ? "F" : "T", PMD3bits.OC6MD ? "F" : "T",
           PMD3bits.OC7MD ? "F" : "T", PMD3bits.OC8MD ? "F" : "T", PMD3bits.OC9MD ? "F" : "T");

    // PMD4
    printf("    T1..T9 Enabled:             %s %s %s %s %s %s %s %s %s\r\n",
           PMD4bits.T1MD ? "F" : "T", PMD4bits.T2MD ? "F" : "T", PMD4bits.T3MD ? "F" : "T",
           PMD4bits.T4MD ? "F" : "T", PMD4bits.T5MD ? "F" : "T", PMD4bits.T6MD ? "F" : "T",
           PMD4bits.T7MD ? "F" : "T", PMD4bits.T8MD ? "F" : "T", PMD4bits.T9MD ? "F" : "T");

    // PMD5
    printf("    UART1..UART6 Enabled:       %s %s %s %s %s %s\r\n",
           PMD5bits.U1MD ? "F" : "T", PMD5bits.U2MD ? "F" : "T", PMD5bits.U3MD ? "F" : "T",
           PMD5bits.U4MD ? "F" : "T", PMD5bits.U5MD ? "F" : "T", PMD5bits.U6MD ? "F" : "T");
    printf("    SPI1..SPI6 Enabled:         %s %s %s %s %s %s\r\n",
           PMD5bits.SPI1MD ? "F" : "T", PMD5bits.SPI2MD ? "F" : "T", PMD5bits.SPI3MD ? "F" : "T",
           PMD5bits.SPI4MD ? "F" : "T", PMD5bits.SPI5MD ? "F" : "T", PMD5bits.SPI6MD ? "F" : "T");
    printf("    I2C1..I2C5 Enabled:         %s %s %s %s %s\r\n",
           PMD5bits.I2C1MD ? "F" : "T", PMD5bits.I2C2MD ? "F" : "T", PMD5bits.I2C3MD ? "F" : "T",
           PMD5bits.I2C4MD ? "F" : "T", PMD5bits.I2C5MD ? "F" : "T");
    printf("    USB Enabled:                %s\r\n", PMD5bits.USBMD ? "F" : "T");
    printf("    CAN1..CAN2 Enabled:         %s %s\r\n",
           PMD5bits.CAN1MD ? "F" : "T", PMD5bits.CAN2MD ? "F" : "T");

    // PMD6
    printf("    RTCC Enabled:               %s\r\n", PMD6bits.RTCCMD ? "F" : "T");
    printf("    REFCLK1..REFCLK4 Enabled:   %s %s %s %s\r\n",
           PMD6bits.REFO1MD ? "F" : "T", PMD6bits.REFO2MD ? "F" : "T",
           PMD6bits.REFO3MD ? "F" : "T", PMD6bits.REFO4MD ? "F" : "T");
    printf("    PMP Enabled:                %s\r\n", PMD6bits.PMPMD ? "F" : "T");
    printf("    EBI Enabled:                %s\r\n", PMD6bits.EBIMD ? "F" : "T");
    printf("    SQI1 Enabled:               %s\r\n", PMD6bits.SQI1MD ? "F" : "T");
    printf("    Ethernet Enabled:           %s\r\n", PMD6bits.ETHMD ? "F" : "T");

    // PMD7
    printf("    DMA Enabled:                %s\r\n", PMD7bits.DMAMD ? "F" : "T");
    printf("    RNG Enabled:                %s\r\n", PMD7bits.RNGMD ? "F" : "T");
    printf("    Crypto Enabled:             %s\r\n", PMD7bits.CRYPTMD ? "F" : "T");
}

void printTimerStatus(uint8_t timer_number) {
    static const char *const prescale_type_b[8] = {
        "1:1", "1:2", "1:4", "1:8", "1:16", "1:32", "1:64", "1:256"
    };
    static const char *const prescale_type_a[4] = {
        "1:1", "1:8", "1:64", "1:256"
    };

    if (timer_number < 1u || timer_number > 9u) {
        return;
    }

    printf("Timer %u Status:\r\n", (unsigned)timer_number);

    if (timer_number == 1u) {
        printf("    Enable: %s, Stop in Idle: %s, Async Write Disable: %s\r\n",
               T1CONbits.ON ? "On" : "Off",
               T1CONbits.SIDL ? "True" : "False",
               T1CONbits.TWDIS ? "Enabled" : "Disabled");
        printf("    Gating: %s, Sync: %s, Source: %s\r\n",
               T1CONbits.TGATE ? "Enabled" : "Disabled",
               T1CONbits.TSYNC ? "Enabled" : "Disabled",
               T1CONbits.TCS ? "External (T1CK)" : "PBCLK3");
        printf("    TMR1: %u, PR1: %u, Prescaler: %s\r\n",
               (unsigned)TMR1, (unsigned)PR1, prescale_type_a[T1CONbits.TCKPS]);
        return;
    }

    // Type B timers (T2..T9)
    uint32_t on = 0u, sidl = 0u, tgate = 0u, t32 = 0u, tcs = 0u, tckps = 0u;
    uint32_t tmr = 0u, pr = 0u;
    bool has_t32 = false;

    switch (timer_number) {
        case 2u: on = T2CONbits.ON; sidl = T2CONbits.SIDL; tgate = T2CONbits.TGATE; t32 = T2CONbits.T32; has_t32 = true; tcs = T2CONbits.TCS; tckps = T2CONbits.TCKPS; tmr = TMR2; pr = PR2; break;
        case 3u: on = T3CONbits.ON; sidl = T3CONbits.SIDL; tgate = T3CONbits.TGATE; tcs = T3CONbits.TCS; tckps = T3CONbits.TCKPS; tmr = TMR3; pr = PR3; break;
        case 4u: on = T4CONbits.ON; sidl = T4CONbits.SIDL; tgate = T4CONbits.TGATE; t32 = T4CONbits.T32; has_t32 = true; tcs = T4CONbits.TCS; tckps = T4CONbits.TCKPS; tmr = TMR4; pr = PR4; break;
        case 5u: on = T5CONbits.ON; sidl = T5CONbits.SIDL; tgate = T5CONbits.TGATE; tcs = T5CONbits.TCS; tckps = T5CONbits.TCKPS; tmr = TMR5; pr = PR5; break;
        case 6u: on = T6CONbits.ON; sidl = T6CONbits.SIDL; tgate = T6CONbits.TGATE; t32 = T6CONbits.T32; has_t32 = true; tcs = T6CONbits.TCS; tckps = T6CONbits.TCKPS; tmr = TMR6; pr = PR6; break;
        case 7u: on = T7CONbits.ON; sidl = T7CONbits.SIDL; tgate = T7CONbits.TGATE; tcs = T7CONbits.TCS; tckps = T7CONbits.TCKPS; tmr = TMR7; pr = PR7; break;
        case 8u: on = T8CONbits.ON; sidl = T8CONbits.SIDL; tgate = T8CONbits.TGATE; t32 = T8CONbits.T32; has_t32 = true; tcs = T8CONbits.TCS; tckps = T8CONbits.TCKPS; tmr = TMR8; pr = PR8; break;
        case 9u: on = T9CONbits.ON; sidl = T9CONbits.SIDL; tgate = T9CONbits.TGATE; tcs = T9CONbits.TCS; tckps = T9CONbits.TCKPS; tmr = TMR9; pr = PR9; break;
        default: return;
    }

    printf("    Enable: %s, Stop in Idle: %s, Gating: %s\r\n",
           on ? "On" : "Off", sidl ? "True" : "False", tgate ? "Enabled" : "Disabled");
    if (has_t32) {
        printf("    32-bit Mode: %s\r\n", t32 ? "Enabled" : "Disabled");
    }
    printf("    Source: %s, TMR: %lu, PR: %lu, Prescaler: %s\r\n",
           tcs ? "External" : "PBCLK3",
           (unsigned long)tmr, (unsigned long)pr, prescale_type_b[tckps & 0x7u]);
}

static void printDMAChannel(uint8_t ch, uint32_t con, uint32_t ssa, uint32_t ssiz,
                            uint32_t sptr, uint32_t dsa, uint32_t dsiz, uint32_t dptr,
                            uint32_t csiz, uint32_t cptr, uint32_t dat) {
    printf("DMA Channel %u Status:\r\n", (unsigned)ch);
    printf("    Enabled: %s, Busy: %s, Pattern Match: %s (CHPIGN=0x%02lX)\r\n",
           (con & _DCH0CON_CHEN_MASK) ? "Yes" : "No",
           (con & _DCH0CON_CHBUSY_MASK) ? "Yes" : "No",
           (con & _DCH0CON_CHPIGNEN_MASK) ? "Enabled" : "Disabled",
           (unsigned long)((con & _DCH0CON_CHPIGN_MASK) >> _DCH0CON_CHPIGN_POSITION));
    printf("    SSA=0x%08lX SSIZ=0x%08lX SPTR=0x%08lX\r\n",
           (unsigned long)ssa, (unsigned long)ssiz, (unsigned long)sptr);
    printf("    DSA=0x%08lX DSIZ=0x%08lX DPTR=0x%08lX\r\n",
           (unsigned long)dsa, (unsigned long)dsiz, (unsigned long)dptr);
    printf("    CSIZ=0x%08lX CPTR=0x%08lX DAT=0x%04lX\r\n",
           (unsigned long)csiz, (unsigned long)cptr, (unsigned long)dat);
}

void printDMAStatus(void) {
    printf("Direct Memory Access Controller Status:\r\n");
    printf("    DMA Controller: %s, Suspended: %s, Busy: %s\r\n",
           DMACONbits.ON ? "On" : "Off",
           DMACONbits.SUSPEND ? "Yes" : "No",
           DMACONbits.DMABUSY ? "Yes" : "No");
    printf("    Last Error: %s on Ch %u at 0x%08lX\r\n",
           DMASTATbits.RDWR ? "Read" : "Write",
           (unsigned)DMASTATbits.DMACH,
           (unsigned long)DMAADDR);
    printf("    DMA CRC: %s\r\n", DCRCCONbits.CRCEN ? "Enabled" : "Disabled");

    printDMAChannel(0u, DCH0CON, DCH0SSA, DCH0SSIZ, DCH0SPTR, DCH0DSA, DCH0DSIZ, DCH0DPTR, DCH0CSIZ, DCH0CPTR, DCH0DAT);
    printDMAChannel(1u, DCH1CON, DCH1SSA, DCH1SSIZ, DCH1SPTR, DCH1DSA, DCH1DSIZ, DCH1DPTR, DCH1CSIZ, DCH1CPTR, DCH1DAT);
    printDMAChannel(2u, DCH2CON, DCH2SSA, DCH2SSIZ, DCH2SPTR, DCH2DSA, DCH2DSIZ, DCH2DPTR, DCH2CSIZ, DCH2CPTR, DCH2DAT);
    printDMAChannel(3u, DCH3CON, DCH3SSA, DCH3SSIZ, DCH3SPTR, DCH3DSA, DCH3DSIZ, DCH3DPTR, DCH3CSIZ, DCH3CPTR, DCH3DAT);
    printDMAChannel(4u, DCH4CON, DCH4SSA, DCH4SSIZ, DCH4SPTR, DCH4DSA, DCH4DSIZ, DCH4DPTR, DCH4CSIZ, DCH4CPTR, DCH4DAT);
    printDMAChannel(5u, DCH5CON, DCH5SSA, DCH5SSIZ, DCH5SPTR, DCH5DSA, DCH5DSIZ, DCH5DPTR, DCH5CSIZ, DCH5CPTR, DCH5DAT);
    printDMAChannel(6u, DCH6CON, DCH6SSA, DCH6SSIZ, DCH6SPTR, DCH6DSA, DCH6DSIZ, DCH6DPTR, DCH6CSIZ, DCH6CPTR, DCH6DAT);
    printDMAChannel(7u, DCH7CON, DCH7SSA, DCH7SSIZ, DCH7SPTR, DCH7DSA, DCH7DSIZ, DCH7DPTR, DCH7CSIZ, DCH7CPTR, DCH7DAT);
}

void RNGInitialize(void) {
    RNGCONbits.TRNGMODE = 0;
    RNGCONbits.CONT     = 1;
    RNGCONbits.TRNGEN   = 1;
    RNGCONbits.PRNGEN   = 1;
    RNGCONbits.LOAD     = 1;
}
