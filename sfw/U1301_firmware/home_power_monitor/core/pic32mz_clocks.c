/*
 * File:   pic32mz_clocks.c
 *
 * System clock tree, PLL, peripheral bus clocks, reference clocks, and
 * Fail-Safe Clock Monitor helpers for PIC32MZ2048EFM100-I/GJX (U1301).
 *
 * NOTE on X1202 (32.768 kHz CMOS oscillator on RC14/SOSCO/T1CK):
 *   Per owner verification against PIC32MZ EF errata, driving SOSCO from an
 *   external CMOS oscillator with SOSCI unconnected and FSOSCEN = OFF properly
 *   clocks the RTCC (and can also clock Timer1 on T1CK).
 */

#include <xc.h>
#include <stdio.h>

#include "core/pic32mz_clocks.h"
#include "core/device_control.h"
#include "core/debug_log.h"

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

// TODO(#25): Forward latched clock failure flag to error_handler.
static volatile bool clock_failure_latched = false;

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

    // Log register state safely after SYSKEY relock
    LOG_VERBOSE("clockInitialize: complete\r\n");
    LOG_REG("OSCCON", OSCCON);
    LOG_REG("CLKSTAT", CLKSTAT);
    LOG_REG("SPLLCON", SPLLCON);
    LOG_REG("PB1DIV", PB1DIV);
    LOG_REG("PB2DIV", PB2DIV);
    LOG_REG("PB3DIV", PB3DIV);
    LOG_REG("PB4DIV", PB4DIV);
    LOG_REG("PB5DIV", PB5DIV);
    LOG_REG("PB7DIV", PB7DIV);
    LOG_REG("PB8DIV", PB8DIV);
    LOG_REG("REFO1CON", REFO1CON);
    LOG_REG("REFO2CON", REFO2CON);
    LOG_REG("REFO3CON", REFO3CON);
    LOG_REG("REFO4CON", REFO4CON);

    bool ok = (CLKSTATbits.DIVSPLLRDY != 0) && (OSCCONbits.COSC == 0b001) && (OSCCONbits.CF == 0);
    if (ok) {
        LOG_INFO("Clocks initialized: SYSCLK=%lu Hz, COSC=%u, SPLL locked\r\n",
                 (unsigned long)SYSCLK_HZ, (unsigned)OSCCONbits.COSC);
    } else {
        LOG_ERROR("Clock init check failed: DIVSPLLRDY=%u, COSC=%u, CF=%u\r\n",
                  (unsigned)CLKSTATbits.DIVSPLLRDY, (unsigned)OSCCONbits.COSC,
                  (unsigned)OSCCONbits.CF);
    }
    return ok;
}

static void PLLInitialize(void) {
    // 8 MHz EC POSC -> 5-10 MHz PLL input range
    SPLLCONbits.PLLRANGE = 0b001; // 5-10 MHz
    SPLLCONbits.PLLICLK = 0;      // POSC
    SPLLCONbits.PLLIDIV = 0b000;  // Divide by 1 -> 8 MHz
    SPLLCONbits.PLLMULT = 49u;    // Multiply by 50 -> 400 MHz VCO
    SPLLCONbits.PLLODIV = 0b001;  // Divide by 2 -> 200 MHz SYSCLK
}

static void PBCLK1Initialize(void) {
    // PBCLK1 cannot be disabled (always ON); divider = 2 -> 100 MHz
    while (PB1DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB1DIVbits.PBDIV = PBCLK1_DIV - 1u;
    while (PB1DIVbits.PBDIVRDY == 0) {
        Nop();
    }
}

static void PBCLK2Initialize(void) {
    // UART3, I2C1, SPI, PMP; divider = 2 -> 100 MHz
    while (PB2DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB2DIVbits.PBDIV = PBCLK2_DIV - 1u;
    while (PB2DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB2DIVbits.ON = 1;
}

static void PBCLK3Initialize(void) {
    // ADC, Timers 1-9, IC, OC, Comparators; divider = 4 -> 50 MHz
    while (PB3DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB3DIVbits.PBDIV = PBCLK3_DIV - 1u;
    while (PB3DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB3DIVbits.ON = 1;
}

static void PBCLK4Initialize(void) {
    // Ports / GPIO; divider = 2 -> 100 MHz
    while (PB4DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB4DIVbits.PBDIV = PBCLK4_DIV - 1u;
    while (PB4DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB4DIVbits.ON = 1;
}

static void PBCLK5Initialize(void) {
    // Flash, Crypto, RNG, USB, CAN, Ethernet MAC, SQI; divider = 2 -> 100 MHz
    while (PB5DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB5DIVbits.PBDIV = PBCLK5_DIV - 1u;
    while (PB5DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB5DIVbits.ON = 1;
}

static void PBCLK7Initialize(void) {
    // CPU, Deadman Timer; divider = 1 -> 200 MHz
    while (PB7DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB7DIVbits.PBDIV = PBCLK7_DIV - 1u;
    while (PB7DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB7DIVbits.ON = 1;
}

static void PBCLK8Initialize(void) {
    // EBI (unused on Rev A); configure divider = 2 and gate OFF
    while (PB8DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB8DIVbits.PBDIV = PBCLK8_DIV - 1u;
    while (PB8DIVbits.PBDIVRDY == 0) {
        Nop();
    }
    PB8DIVbits.ON = 0;
}

static void REFCLK1Initialize(void) {
    // REFCLKO1 PPS (RPB1R = 0b1111) is configured in gpioInitialize() (gpio/gpio_control.c).
    // Sourced from PBCLK1 (100 MHz) per issue #5 errata: REFCLKO1 cannot divide
    // inputs above 100 MHz. Output = 100 MHz / (2 * 50) = 1 MHz.
    REFO1CONbits.ON = 0;
    while (REFO1CONbits.ACTIVE != 0) {
        Nop();
    }
    REFO1CONbits.ROSEL = REFCLK1_ROSEL_PBCLK1;
    REFO1CONbits.RODIV = REFCLK1_RODIV;
    REFO1TRIM = 0;
    REFO1CONbits.SIDL = 1;
    REFO1CONbits.RSLP = 0;
    REFO1CONbits.OE = 1;
    REFO1CONbits.ON = 1;
}

static void REFCLK2Initialize(void) {
    // REFCLKO2 feeds SQI1 (W25Q128JVP). Must be enabled before reading SQI SFRs
    // per issue #5 errata to prevent a CPU stall.
    // Sourced from PBCLK1 (100 MHz), undivided (RODIV = 0).
    REFO2CONbits.ON = 0;
    while (REFO2CONbits.ACTIVE != 0) {
        Nop();
    }
    REFO2CONbits.ROSEL = REFCLK2_ROSEL_PBCLK1;
    REFO2CONbits.RODIV = REFCLK2_RODIV;
    REFO2TRIM = 0;
    REFO2CONbits.SIDL = 0; // Keep running in Idle for in-flight SQI transfers
    REFO2CONbits.RSLP = 0;
    REFO2CONbits.OE = 0;
    REFO2CONbits.ON = 1;
}

static void REFCLK3Initialize(void) {
    REFO3CONbits.ON = 0;
    REFO3CONbits.RODIV = 0;
    REFO3CONbits.SIDL = 1;
    REFO3CONbits.OE = 0;
    REFO3CONbits.RSLP = 0;
}

static void REFCLK4Initialize(void) {
    REFO4CONbits.ON = 0;
    REFO4CONbits.RODIV = 0;
    REFO4CONbits.SIDL = 1;
    REFO4CONbits.OE = 0;
    REFO4CONbits.RSLP = 0;
}

bool clockFailCheck(void) {
    if (OSCCONbits.CF != 0) {
        if (!clock_failure_latched) {
            LOG_ERROR("Clock failure detected (OSCCON.CF=1, COSC=%u)\r\n",
                      (unsigned)OSCCONbits.COSC);
            LOG_REG("OSCCON", OSCCON);
            LOG_REG("CLKSTAT", CLKSTAT);
        }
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
        case 0b0000u:
            return input_sysclk;
        case 0b0001u:
            return input_sysclk / (PB1DIVbits.PBDIV + 1u);
        case 0b0010u:
            return POSC_HZ;
        case 0b0011u:
            return 8000000u; // FRC
        case 0b0100u:
            return 32768u; // LPRC (nominal ~32.768 kHz)
        case 0b0101u:
            return SOSC_EXT_HZ; // SOSC
        case 0b0111u:
            return input_sysclk; // SPLL
        default:
            return 0u;
    }
}

void printClockStatus(uint32_t input_sysclk) {
    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    LOG_INFO("System Clock Settings:\r\n");
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    SYSCLK: %s\r\n", stringFromClockSetting(input_sysclk));

    printf("    Current Oscillator (COSC): ");
    switch (OSCCONbits.COSC) {
        case 0b000u:
            printf("FRC (FRCDIV)\r\n");
            break;
        case 0b001u:
            printf("System PLL (SPLL)\r\n");
            break;
        case 0b010u:
            printf("Primary Oscillator (POSC)\r\n");
            break;
        case 0b100u:
            printf("Secondary Oscillator (SOSC)\r\n");
            break;
        case 0b101u:
            printf("Internal Low-Power RC (LPRC)\r\n");
            break;
        case 0b110u:
            printf("Back-up Fast RC (BFRC - FSCM fallback!)\r\n");
            break;
        case 0b111u:
            printf("FRC (FRCDIV)\r\n");
            break;
        default:
            printf("Reserved (%u)\r\n", (unsigned)OSCCONbits.COSC);
            break;
    }

    printf("    Dream Mode: %s\r\n", OSCCONbits.DRMEN ? "Enabled" : "Disabled");

    printf("    Boot PLL: IDIV=%u, MULT=%u, ODIV=%u\r\n", (unsigned)(DEVCFG2bits.FPLLIDIV + 1u),
           (unsigned)(DEVCFG2bits.FPLLMULT + 1u), (unsigned)(1u << DEVCFG2bits.FPLLODIV));
    printf("    Operational PLL: IDIV=%u, MULT=%u, ODIV=%u\r\n",
           (unsigned)(SPLLCONbits.PLLIDIV + 1u), (unsigned)(SPLLCONbits.PLLMULT + 1u),
           (unsigned)(1u << SPLLCONbits.PLLODIV));
    printf("    SPLL Clock Source: %s\r\n", SPLLCONbits.PLLICLK ? "FRC" : "POSC");
    printf("    SPLL Input Range: ");
    switch (SPLLCONbits.PLLRANGE) {
        case 0b000u:
            printf("Bypass\r\n");
            break;
        case 0b001u:
            printf("5-10 MHz\r\n");
            break;
        case 0b010u:
            printf("8-16 MHz\r\n");
            break;
        case 0b011u:
            printf("13-26 MHz\r\n");
            break;
        case 0b100u:
            printf("21-42 MHz\r\n");
            break;
        case 0b101u:
            printf("34-64 MHz\r\n");
            break;
        default:
            printf("Reserved (%u)\r\n", (unsigned)SPLLCONbits.PLLRANGE);
            break;
    }

    // Reference clocks (REFCLKO1..REFCLKO4)
    const struct {
        uint8_t num;
        uint32_t on;
        uint32_t rosel;
        uint32_t rodiv;
    } refos[4] = {
        {1u, REFO1CONbits.ON, REFO1CONbits.ROSEL, REFO1CONbits.RODIV},
        {2u, REFO2CONbits.ON, REFO2CONbits.ROSEL, REFO2CONbits.RODIV},
        {3u, REFO3CONbits.ON, REFO3CONbits.ROSEL, REFO3CONbits.RODIV},
        {4u, REFO4CONbits.ON, REFO4CONbits.ROSEL, REFO4CONbits.RODIV},
    };
    for (uint8_t i = 0u; i < 4u; i++) {
        if (!refos[i].on) {
            printf("    REFCLK%u: Disabled\r\n", (unsigned)refos[i].num);
        } else {
            uint32_t src = refclkSourceHz(refos[i].rosel, input_sysclk);
            uint32_t out = refos[i].rodiv ? (src / (2u * refos[i].rodiv)) : src;
            printf("    REFCLK%u: %s (ROSEL=%u, RODIV=%lu)\r\n", (unsigned)refos[i].num,
                   stringFromClockSetting(out), (unsigned)refos[i].rosel,
                   (unsigned long)refos[i].rodiv);
        }
    }

    // Peripheral bus clocks (PBCLK6 does not exist on PIC32MZ EF)
    printf("    PBCLK1: %s (always ON)\r\n",
           stringFromClockSetting(input_sysclk / (PB1DIVbits.PBDIV + 1u)));
    printf("    PBCLK2: %s\r\n",
           PB2DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB2DIVbits.PBDIV + 1u))
                         : "Disabled");
    printf("    PBCLK3: %s\r\n",
           PB3DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB3DIVbits.PBDIV + 1u))
                         : "Disabled");
    printf("    PBCLK4: %s\r\n",
           PB4DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB4DIVbits.PBDIV + 1u))
                         : "Disabled");
    printf("    PBCLK5: %s\r\n",
           PB5DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB5DIVbits.PBDIV + 1u))
                         : "Disabled");
    printf("    PBCLK7: %s\r\n",
           PB7DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB7DIVbits.PBDIV + 1u))
                         : "Disabled");
    printf("    PBCLK8: %s\r\n",
           PB8DIVbits.ON ? stringFromClockSetting(input_sysclk / (PB8DIVbits.PBDIV + 1u))
                         : "Disabled");

    printf("    Clock Settings: %s\r\n", OSCCONbits.CLKLOCK ? "Locked" : "Unlocked");
    terminalTextAttributes((OSCCONbits.CF || clock_failure_latched) ? RED_COLOR : GREEN_COLOR,
                           BLACK_COLOR, NORMAL_FONT);
    printf("    Clock Fail (OSCCON.CF): %s (latched: %s)\r\n",
           OSCCONbits.CF ? "Detected" : "Not Detected", clock_failure_latched ? "Yes" : "No");
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    WAIT instruction enters: %s Mode\r\n", OSCCONbits.SLPEN ? "Sleep" : "Idle");

    printf("    Oscillator Ready Status:\r\n");
    terminalTextAttributes(CLKSTATbits.LPRCRDY ? GREEN_COLOR : RED_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("        LPRC: %s\r\n", CLKSTATbits.LPRCRDY ? "Ready" : "Not Ready");
    terminalTextAttributes(CLKSTATbits.SOSCRDY ? GREEN_COLOR : YELLOW_COLOR, BLACK_COLOR,
                           NORMAL_FONT);
    printf("        SOSC: %s\r\n", CLKSTATbits.SOSCRDY ? "Ready" : "Not Ready");
    terminalTextAttributes(CLKSTATbits.POSCRDY ? GREEN_COLOR : RED_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("        POSC: %s\r\n", CLKSTATbits.POSCRDY ? "Ready" : "Not Ready");
    terminalTextAttributes(CLKSTATbits.DIVSPLLRDY ? GREEN_COLOR : RED_COLOR, BLACK_COLOR,
                           NORMAL_FONT);
    printf("        SPLL: %s\r\n", CLKSTATbits.DIVSPLLRDY ? "Ready" : "Not Ready");
    terminalTextAttributes(CLKSTATbits.FRCRDY ? GREEN_COLOR : RED_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("        FRC:  %s\r\n", CLKSTATbits.FRCRDY ? "Ready" : "Not Ready");
    terminalTextAttributesReset();
}
