/*
 * File:   main.c
 * Author: drewm
 *
 * Home Power Monitor (PIC32MZ2048EFM100-I/GJX, U1301)
 */

#include <xc.h>
#include <stdbool.h>

#include "core/pic32mzef_configuration.h"
#include "core/prefetch.h"
#include "core/pic32mz_clocks.h"
#include "core/device_control.h"

int main(void) {
    // Configure flash wait states and predictive prefetch before/for 200 MHz operation
    (void)prefetchInitialize();

    // Initialize PLL, PBCLK1-PBCLK8 (excluding absent PBCLK6), and REFCLKO1-REFCLKO4
    (void)clockInitialize();

    // Disable unused peripheral module clocks (including USBMD = 1 per issue #5)
    PMDInitialize();

    while (true) {
        // Monitor Fail-Safe Clock Monitor status (hook into error handler in issue #25)
        (void)clockFailCheck();
        Nop();
    }

    return 0;
}
