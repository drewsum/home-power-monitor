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
#include "core/terminal_control.h"
#include "core/timers.h"
#include "gpio/gpio_control.h"
#include "gpio/status_leds.h"
#include "uart/console_cli.h"
#include "uart/uart3_console.h"

/*
 * Prints a boot initialization result line matching Thermal_Camera's pattern.
 * Output queues into the coherent UART3 TX ring buffer even before UART3 /
 * DMA0 is initialized, then flushes automatically once the bridge is ready.
 */
static bool reportInit(const char *label, bool ok) {
    if (ok) {
        terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
        printf("    %s Initialized\r\n", label);
    } else {
        terminalTextAttributes(RED_COLOR, BLACK_COLOR, BOLD_FONT);
        printf("    %s FAILED to initialize\r\n", label);
        terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    }
    return ok;
}

int main(void) {
    // Capture and clear RCON reset cause flags immediately at boot
    (void)resetCauseCapture();

    // Boot banner (queued into UART3 TX ring buffer until DMA0 comes online)
    terminalClearScreen();
    terminalSetCursorHome();
    terminalSetTitle("Home Power Monitor Rev A Serial Terminal");
    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    printf("Home Power Monitor Rev A\r\n");
    uint32_t dev_id = getDeviceID();
    uint8_t rev_id = getRevisionID();
    printf("Device: %s (rev %s, DEVID=0x%07lX, SN=%s)\r\n", getDeviceIDString(dev_id),
           getRevisionIDString(rev_id), (unsigned long)dev_id, getStringSerialNumber());
    terminalTextAttributesReset();

    // Report RCON reset cause captured at boot and any latched CPU exception
    resetCausePrint();
    exceptionsPrintLastFault();

    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    printf("\r\nInitializing subsystems:\r\n");
    terminalTextAttributesReset();

    // Configure multi-vector interrupts and shadow register sets (global IE remains off)
    (void)reportInit("Interrupt Controller", interruptControllerInitialize());

    // Configure flash wait states and predictive prefetch before/for 200 MHz operation
    (void)reportInit("Prefetch", prefetchInitialize());

    // Initialize PLL, PBCLK1-PBCLK8 (excluding absent PBCLK6), and REFCLKO1-REFCLKO4
    (void)reportInit("Clocks", clockInitialize());

    // Disable unused peripheral module clocks (including USBMD = 1 per issue #5)
    PMDInitialize();
    (void)reportInit("PMD", true);

    // Initialize GPIO ports A-G and PPS mappings (REFCLKO1, UART3 TX/RX)
    (void)reportInit("GPIO/PPS", gpioInitialize());

    // Initialize non-blocking status LED manager (leaves Reset_LED ON until boot completes)
    statusLedsInitialize();
    (void)reportInit("Status LEDs", true);

    // Initialize UART3 DMA0(TX)/DMA1(RX) console (flushes all queued boot logs when ready)
    (void)reportInit("UART3 DMA Console", uart3Initialize());
    consoleCliInitialize();

    // Start monotonic 1 ms Timer2 system tick and enable global interrupts
    (void)reportInit("System Tick (Timer2)", systickInitialize());
    enableGlobalInterrupts();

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
