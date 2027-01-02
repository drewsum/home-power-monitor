/*
 * File:   device_control.c
 *
 * System unlock/lock/reset, delay, and device ID helpers for
 * PIC32MZ2048EFM100-I/GJX (U1301).
 *
 * See core/device_control.h for extracted and planned module splits.
 */

#include <xc.h>
#include <stdio.h>

#include "core/device_control.h"
#include "core/debug_log.h"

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

char *getStringSerialNumber(void) {
    static char return_string[20];
    sprintf(return_string, "0x%08lX%08lX", (unsigned long)(*((volatile uint32_t *)0xBFC54024u)),
            (unsigned long)(*((volatile uint32_t *)0xBFC54020u)));
    return return_string;
}

uint32_t getDeviceID(void) {
    return (*((volatile uint32_t *)0xBF800020u)) & 0x0FFFFFFFu;
}

const char *getDeviceIDString(uint32_t device_ID) {
    // Verified against PIC32MZ-EF_DFP 1.4.168 ATDF DEVID_DEVID entries
    switch (device_ID) {
        // 64-pin
        case 0x7201053u:
            return "PIC32MZ0512EFE064";
        case 0x7206053u:
            return "PIC32MZ0512EFF064";
        case 0x722E053u:
            return "PIC32MZ0512EFK064";
        case 0x7202053u:
            return "PIC32MZ1024EFE064";
        case 0x7207053u:
            return "PIC32MZ1024EFF064";
        case 0x7203053u:
            return "PIC32MZ1024EFG064";
        case 0x7208053u:
            return "PIC32MZ1024EFH064";
        case 0x722F053u:
            return "PIC32MZ1024EFK064";
        case 0x7230053u:
            return "PIC32MZ1024EFM064";
        case 0x7204053u:
            return "PIC32MZ2048EFG064";
        case 0x7209053u:
            return "PIC32MZ2048EFH064";
        case 0x7231053u:
            return "PIC32MZ2048EFM064";

        // 100-pin
        case 0x720B053u:
            return "PIC32MZ0512EFE100";
        case 0x7210053u:
            return "PIC32MZ0512EFF100";
        case 0x7238053u:
            return "PIC32MZ0512EFK100";
        case 0x720C053u:
            return "PIC32MZ1024EFE100";
        case 0x7211053u:
            return "PIC32MZ1024EFF100";
        case 0x720D053u:
            return "PIC32MZ1024EFG100";
        case 0x7212053u:
            return "PIC32MZ1024EFH100";
        case 0x7239053u:
            return "PIC32MZ1024EFK100";
        case 0x723A053u:
            return "PIC32MZ1024EFM100";
        case 0x720E053u:
            return "PIC32MZ2048EFG100";
        case 0x7213053u:
            return "PIC32MZ2048EFH100";
        case 0x723B053u:
            return "PIC32MZ2048EFM100";

        // 124-pin
        case 0x7215053u:
            return "PIC32MZ0512EFE124";
        case 0x721A053u:
            return "PIC32MZ0512EFF124";
        case 0x7242053u:
            return "PIC32MZ0512EFK124";
        case 0x7216053u:
            return "PIC32MZ1024EFE124";
        case 0x721B053u:
            return "PIC32MZ1024EFF124";
        case 0x7217053u:
            return "PIC32MZ1024EFG124";
        case 0x721C053u:
            return "PIC32MZ1024EFH124";
        case 0x7243053u:
            return "PIC32MZ1024EFK124";
        case 0x7244053u:
            return "PIC32MZ1024EFM124";
        case 0x7218053u:
            return "PIC32MZ2048EFG124";
        case 0x721D053u:
            return "PIC32MZ2048EFH124";
        case 0x7245053u:
            return "PIC32MZ2048EFM124";

        // 144-pin
        case 0x721F053u:
            return "PIC32MZ0512EFE144";
        case 0x7224053u:
            return "PIC32MZ0512EFF144";
        case 0x724C053u:
            return "PIC32MZ0512EFK144";
        case 0x7220053u:
            return "PIC32MZ1024EFE144";
        case 0x7225053u:
            return "PIC32MZ1024EFF144";
        case 0x7221053u:
            return "PIC32MZ1024EFG144";
        case 0x7226053u:
            return "PIC32MZ1024EFH144";
        case 0x724D053u:
            return "PIC32MZ1024EFK144";
        case 0x724E053u:
            return "PIC32MZ1024EFM144";
        case 0x7222053u:
            return "PIC32MZ2048EFG144";
        case 0x7227053u:
            return "PIC32MZ2048EFH144";
        case 0x724F053u:
            return "PIC32MZ2048EFM144";

        default:
            return "Undefined";
    }
}

uint8_t getRevisionID(void) {
    return (uint8_t)(((*((volatile uint32_t *)0xBF800020u)) & 0xF0000000u) >> 28);
}

const char *getRevisionIDString(uint8_t revision_ID) {
    switch (revision_ID) {
        case 0x1u:
            return "A1";
        case 0x3u:
            return "A3";
        case 0x6u:
            return "B2";
        default:
            return "Undefined";
    }
}

void RNGInitialize(void) {
    RNGCONbits.TRNGMODE = 0;
    RNGCONbits.CONT = 1;
    RNGCONbits.TRNGEN = 1;
    RNGCONbits.PRNGEN = 1;
    RNGCONbits.LOAD = 1;
    LOG_INFO("RNG initialized (TRNG + PRNG continuous mode)\r\n");
    LOG_REG("RNGCON", RNGCON);
}
