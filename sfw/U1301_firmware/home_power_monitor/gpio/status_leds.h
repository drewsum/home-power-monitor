/*
 * File:   status_leds.h
 *
 * Non-blocking status LED manager for Home Power Monitor Rev A (U1301):
 *   - Heartbeat_LED (RG1): software-PWM breathing or blink/steady modes
 *   - Error_LED     (RE0): off / on / slow blink / fast blink
 *   - Reset_LED     (RG6): held ON during boot, cleared when boot completes
 *   - CPU_Trap_LED  (RE1): controlled by exception handlers (atomic helpers)
 *                          or statusLedsSetTrap()
 */

#ifndef _STATUS_LEDS_H
#define _STATUS_LEDS_H

#include <stdbool.h>

typedef enum {
    STATUS_LED_MODE_OFF = 0,
    STATUS_LED_MODE_ON,
    STATUS_LED_MODE_BLINK_SLOW, /* 1 Hz (500 ms on / 500 ms off) */
    STATUS_LED_MODE_BLINK_FAST, /* 5 Hz (100 ms on / 100 ms off) */
    STATUS_LED_MODE_BREATHE     /* Smooth software PWM ramp (Heartbeat_LED) */
} status_led_mode_t;

/* Initialize LED manager state (leaves Reset_LED ON until boot finishes) */
void statusLedsInitialize(void);

/* Set non-blocking mode for Heartbeat_LED (RG1) or Error_LED (RE0) */
void statusLedsSetHeartbeatMode(status_led_mode_t mode);
void statusLedsSetErrorMode(status_led_mode_t mode);

/* Direct control for boot Reset_LED (RG6) and CPU_Trap_LED (RE1) */
void statusLedsSetReset(bool on);
void statusLedsSetTrap(bool on);

/*
 * Advance non-blocking LED patterns. Intended to be called from the 1 kHz
 * Timer2 system tick ISR (ISR-safe, no logging/printf).
 */
void statusLedsTick1ms(void);

#endif /* _STATUS_LEDS_H */
