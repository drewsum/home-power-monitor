/*
 * File:   gpio_control.h
 *
 * GPIO port initialization, Peripheral Pin Select (PPS) lock/unlock &
 * routing, config-resistor strap accessors, and status printer for
 * PIC32MZ2048EFM100-I/GJX (U1301).
 *
 * Optimizations vs. Thermal_Camera's pic32mzda_gpio_setup.{h,c}:
 *   - Atomic per-port register initialization table (LAT/ODC/ANSEL/CNPU/
 *     CNPD/TRIS written once per port instead of ~100 branching calls).
 *   - Direct pointer-table lookup in gpioPinSetup() instead of duplicated
 *     #ifdef if-chains.
 *   - Exact PIC32MZ2048EFM100 port set (A..G only; handles absent SRCON0/1
 *     on PORTC and PORTD safely).
 *   - Zero-copy printGPIOPortsStatus() (no snprintf/strcpy/strcat buffers).
 */

#ifndef _GPIO_CONTROL_H
#define _GPIO_CONTROL_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>

#include "gpio/pin_macros.h"

/* Pin configuration constants */
#define TRIS_INPUT                  1u
#define TRIS_OUTPUT                 0u
#define LAT_HIGH                    1u
#define LAT_LOW                     0u
#define ODC_ENABLE                  1u
#define ODC_DISABLE                 0u
#define ANALOG_ENABLE               1u
#define ANALOG_DISABLE              0u

/* PPS selection values used by Home Power Monitor (PIC32MZ EF DS60001320) */
#define PPS_OUT_NONE                0b0000u
#define PPS_OUT_U3TX                0b0001u     /* RPD14R -> U3TX (USB_UART_TX) */
#define PPS_OUT_REFCLKO1            0b1111u     /* RPB1R  -> REFCLKO1 (1 MHz)   */
#define PPS_IN_RPD15                0b1011u     /* U3RXR  <- RPD15 (USB_UART_RX) */

typedef enum {
    GPIO_PORT_A = 0,
    GPIO_PORT_B,
    GPIO_PORT_C,
    GPIO_PORT_D,
    GPIO_PORT_E,
    GPIO_PORT_F,
    GPIO_PORT_G,
    GPIO_PORT_COUNT
} gpio_port_t;

/* Peripheral Pin Select lock/unlock (moved from core/device_control) */
void PPSUnlock(void);
void PPSLock(void);

/* Configure a single pin at runtime using direct port table lookup */
void gpioPinSetup(gpio_port_t port,
                  uint8_t pin,
                  uint8_t tris,
                  uint8_t lat,
                  uint8_t odc,
                  uint8_t analog);

/* Initialize all GPIO ports (A..G) and PPS mappings atomically */
bool gpioInitialize(void);

/* Print live configuration and state of every bonded GPIO pin (A..G) */
void printGPIOPortsStatus(void);

#endif /* _GPIO_CONTROL_H */
