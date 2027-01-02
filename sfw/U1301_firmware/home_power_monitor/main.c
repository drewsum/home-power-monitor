/*
 * File:   main.c
 * Author: drewm
 *
 * Home Power Monitor (PIC32MZ2048EFM100-I/GJX, U1301)
 */

#include <xc.h>
#include <stdbool.h>

#include "core/pic32mzef_configuration.h"
#include "core/cause_of_reset.h"
#include "core/debug_log.h"
#include "core/device_control.h"
#include "core/exceptions.h"
#include "core/interrupt_control.h"
#include "core/prefetch.h"
#include "core/pic32mz_clocks.h"
#include "core/pmd.h"
#include "core/timers.h"
#include "gpio/gpio_control.h"
#include "gpio/status_leds.h"
#include "uart/console_cli.h"
#include "uart/uart3_console.h"

int main(void) {
    // Capture and clear RCON reset cause flags immediately at boot
    (void)resetCauseCapture();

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

    // Initialize non-blocking status LED manager (leaves Reset_LED ON until boot completes)
    statusLedsInitialize();

    // Initialize UART3 DMA0(TX)/DMA1(RX) console (gated on POS3P3_PGOOD for TXB0102 sequencing)
    bool uart3_ok = uart3Initialize();
    consoleCliInitialize();

    // Start monotonic 1 ms Timer2 system tick and enable global interrupts
    bool systick_ok = systickInitialize();
    enableGlobalInterrupts();

    // Boot banner (streams non-blockingly over UART3)
    uint32_t dev_id = getDeviceID();
    uint8_t rev_id = getRevisionID();
    LOG_INFO("Home Power Monitor boot\r\n");
    LOG_INFO("Device: %s (rev %s, DEVID=0x%07lX, SN=%s)\r\n", getDeviceIDString(dev_id),
             getRevisionIDString(rev_id), (unsigned long)dev_id, getStringSerialNumber());
    LOG_INFO(
        "Init summary: irq=%s, prefetch=%s, clocks=%s, PMD=done, gpio=%s, uart3=%s, systick=%s\r\n",
        irq_ok ? "OK" : "FAIL", prefetch_ok ? "OK" : "FAIL", clocks_ok ? "OK" : "FAIL",
        gpio_ok ? "OK" : "FAIL", uart3_ok ? "OK" : "FAIL", systick_ok ? "OK" : "FAIL");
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
    if (!uart3_ok) {
        LOG_WARN("UART3 initialization verification failed\r\n");
    }
    if (!systick_ok) {
        LOG_WARN("System tick initialization verification failed\r\n");
    }

    // Report RCON reset cause captured at boot and any latched CPU exception
    resetCausePrint();
    exceptionsPrintLastFault();

    // Turn off Reset_LED (RG6, held HIGH during reset/boot) after boot completes
    statusLedsSetReset(false);

    // Print ANSI terminal title, banner, and CLI prompt
    consoleCliPrintBanner();

    while (true) {
        // TODO(#25): Forward clockFailCheck() failure state to error handler.
        (void)clockFailCheck();
        uart3PollPowerSequencing();
        consoleCliProcess();
        Nop();
    }

    return 0;
}
