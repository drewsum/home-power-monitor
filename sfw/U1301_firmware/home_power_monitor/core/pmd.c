/*
 * File:   pmd.c
 *
 * Peripheral Module Disable (PMD) gating and status helpers for
 * PIC32MZ2048EFM100-I/GJX (U1301).
 */

#include <xc.h>
#include <stdio.h>

#include "core/pmd.h"
#include "core/device_control.h"
#include "core/debug_log.h"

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

    LOG_INFO("PMD initialized (unused peripherals disabled, USBMD=1)\r\n");
    LOG_REG("PMD1", PMD1);
    LOG_REG("PMD2", PMD2);
    LOG_REG("PMD3", PMD3);
    LOG_REG("PMD4", PMD4);
    LOG_REG("PMD5", PMD5);
    LOG_REG("PMD6", PMD6);
    LOG_REG("PMD7", PMD7);
}

void printPMDStatus(void) {
    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    LOG_INFO("Peripheral Module Disable Status:\r\n");
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);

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
    terminalTextAttributesReset();
}
