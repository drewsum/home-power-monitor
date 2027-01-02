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
#include "gpio/gpio_control.h"

int main(void) {
    // Configure multi-vector interrupts and shadow register sets (global IE remains off)
    bool irq_ok = interruptControllerInitialize();

    // Configure flash wait states and predictive prefetch before/for 200 MHz operation
    bool prefetch_ok = prefetchInitialize();

    // Initialize PLL, PBCLK1-PBCLK8 (excluding absent PBCLK6), and REFCLKO1-REFCLKO4
    bool clocks_ok = clockInitialize();

    // Disable unused peripheral module clocks (including USBMD = 1 per issue #5)
    PMDInitialize();

    // Initialize GPIO ports A-G and PPS mappings (REFCLKO1, UART3 TX/RX)
    bool gpio_ok = gpioInitialize();

    // Boot banner (routes through UART3 once issue #12 implements _mon_putc)
    uint32_t dev_id = getDeviceID();
    uint8_t rev_id = getRevisionID();
    LOG_INFO("Home Power Monitor boot\r\n");
    LOG_INFO("Device: %s (rev %s, DEVID=0x%07lX, SN=%s)\r\n",
             getDeviceIDString(dev_id),
             getRevisionIDString(rev_id),
             (unsigned long)dev_id,
             getStringSerialNumber());
    LOG_INFO("Init summary: irq=%s, prefetch=%s, clocks=%s, PMD=done, gpio=%s\r\n",
             irq_ok ? "OK" : "FAIL",
             prefetch_ok ? "OK" : "FAIL",
             clocks_ok ? "OK" : "FAIL",
             gpio_ok ? "OK" : "FAIL");
    if (!irq_ok) {
        LOG_WARN("Interrupt controller initialization verification failed\r\n");
    }
    if (!prefetch_ok) {
        LOG_WARN("Prefetch initialization verification failed\r\n");
    }
    if (!clocks_ok) {
        LOG_WARN("Clock initialization verification failed\r\n");
    }
    if (!gpio_ok) {
        LOG_WARN("GPIO/PPS initialization verification failed\r\n");
    }

    // Report any CPU exception latched in persistent RAM prior to reset
    exceptionsPrintLastFault();

    // Turn off Reset_LED (RG6, held HIGH during reset/boot) after boot completes
    LOG_INFO("Clearing Reset_LED (RG6)\r\n");
    RESET_LED_PIN = LOW;
    LOG_REG("LATG", LATG);

    while (true) {
        // TODO(#25): Forward clockFailCheck() failure state to error handler.
        (void)clockFailCheck();
        Nop();
    }

    return 0;
}
