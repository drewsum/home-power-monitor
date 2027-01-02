/*
 * File:   device_control.c
 *
 * System unlock/lock/reset, PMD gating, PPS lock helpers, device ID helpers,
 * and peripheral diagnostic printers for PIC32MZ2048EFM100-I/GJX (U1301).
 *
 * Clock tree, PLL, PBCLK, REFCLK, and FSCM code lives in core/pic32mz_clocks.c.
 */

#include <xc.h>
#include <stdio.h>

#include "core/device_control.h"

// Private prototype
static void printDMAChannel(uint8_t ch, uint32_t con, uint32_t ssa, uint32_t ssiz,
                            uint32_t sptr, uint32_t dsa, uint32_t dsiz, uint32_t dptr,
                            uint32_t csiz, uint32_t cptr, uint32_t dat);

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
