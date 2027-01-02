/*
 * File:   main.c
 * Author: drewm
 *
 * Home Power Monitor (PIC32MZ2048EFM100-I/GJX, U1301)
 */

#include <xc.h>
#include <stdbool.h>

#include "core/pic32mzef_configuration.h"
#include "core/debug_log.h"
#include "core/device_control.h"
#include "core/exceptions.h"
#include "core/interrupt_control.h"
#include "core/prefetch.h"
#include "core/pic32mz_clocks.h"
#include "core/pmd.h"

int main(void) {
    // Configure multi-vector interrupts and shadow register sets (global IE remains off)
    bool irq_ok = interruptControllerInitialize();

    // Configure flash wait states and predictive prefetch before/for 200 MHz operation
    bool prefetch_ok = prefetchInitialize();

    // Initialize PLL, PBCLK1-PBCLK8 (excluding absent PBCLK6), and REFCLKO1-REFCLKO4
    bool clocks_ok = clockInitialize();

    // Disable unused peripheral module clocks (including USBMD = 1 per issue #5)
    PMDInitialize();

    // Boot banner (routes through UART3 once issue #12 implements _mon_putc)
    uint32_t dev_id = getDeviceID();
    uint8_t rev_id = getRevisionID();
    LOG_INFO("Home Power Monitor boot\r\n");
    LOG_INFO("Device: %s (rev %s, DEVID=0x%07lX, SN=%s)\r\n",
             getDeviceIDString(dev_id),
             getRevisionIDString(rev_id),
             (unsigned long)dev_id,
             getStringSerialNumber());
    LOG_INFO("Init summary: irq=%s, prefetch=%s, clocks=%s, PMD=done\r\n",
             irq_ok ? "OK" : "FAIL",
             prefetch_ok ? "OK" : "FAIL",
             clocks_ok ? "OK" : "FAIL");
    if (!irq_ok) {
        LOG_WARN("Interrupt controller initialization verification failed\r\n");
    }
    if (!prefetch_ok) {
        LOG_WARN("Prefetch initialization verification failed\r\n");
    }
    if (!clocks_ok) {
        LOG_WARN("Clock initialization verification failed\r\n");
    }

    // Report any CPU exception latched in persistent RAM prior to reset
    exceptionsPrintLastFault();

    // Turn off Reset_LED (RG6, pulled high to +3.3V during reset) after boot.
    // Temporary direct register write until issue #10 implements GPIO pin macros.
    LOG_INFO("Clearing Reset_LED (RG6)\r\n");
    ANSELGCLR = _ANSELG_ANSG6_MASK;
    LATGCLR   = _LATG_LATG6_MASK;
    TRISGCLR  = _TRISG_TRISG6_MASK;
    LOG_REG("ANSELG", ANSELG);
    LOG_REG("TRISG",  TRISG);
    LOG_REG("LATG",   LATG);

    while (true) {
        // Monitor Fail-Safe Clock Monitor status (hook into error handler in issue #25)
        (void)clockFailCheck();
        Nop();
    }

    return 0;
}
