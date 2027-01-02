/*
 * File:   status_leds.c
 *
 * Non-blocking status LED manager driven from the 1 kHz Timer2 system tick.
 */

#include <xc.h>
#include <stdint.h>

#include "gpio/status_leds.h"
#include "gpio/pin_macros.h"
#include "core/debug_log.h"

#define LED_PWM_PERIOD_MS 10u    /* 100 Hz software PWM (flicker-free) */
#define LED_BREATHE_STEP_MS 100u /* 0..10..0 in ~2.0 s full cycle */
#define LED_BLINK_SLOW_HALF_MS 500u
#define LED_BLINK_FAST_HALF_MS 100u

static volatile status_led_mode_t s_heartbeat_mode = STATUS_LED_MODE_BREATHE;
static volatile status_led_mode_t s_error_mode = STATUS_LED_MODE_OFF;

static volatile uint16_t s_hb_ms = 0u;
static volatile uint8_t s_hb_pwm_phase = 0u;
static volatile uint8_t s_hb_duty = 0u;
static volatile bool s_hb_inhale = true;

static volatile uint16_t s_err_ms = 0u;

void statusLedsInitialize(void) {
    s_heartbeat_mode = STATUS_LED_MODE_BREATHE;
    s_error_mode = STATUS_LED_MODE_OFF;
    s_hb_ms = 0u;
    s_hb_pwm_phase = 0u;
    s_hb_duty = 0u;
    s_hb_inhale = true;
    s_err_ms = 0u;

    HEARTBEAT_LED_PIN = LOW;
    ERROR_LED_PIN = LOW;
    CPU_TRAP_LED_PIN = LOW;
    /* Keep Reset_LED (RG6) as-is (ON during boot) until statusLedsSetReset(false) */

    LOG_INFO("Status LED manager initialized (Heartbeat=BREATHE, Error=OFF)\r\n");
}

void statusLedsSetHeartbeatMode(status_led_mode_t mode) {
    s_heartbeat_mode = mode;
    s_hb_ms = 0u;
    s_hb_pwm_phase = 0u;
    LOG_VERBOSE("Heartbeat_LED mode -> %u\r\n", (unsigned)mode);
}

void statusLedsSetErrorMode(status_led_mode_t mode) {
    s_error_mode = mode;
    s_err_ms = 0u;
    LOG_VERBOSE("Error_LED mode -> %u\r\n", (unsigned)mode);
}

void statusLedsSetReset(bool on) {
    RESET_LED_PIN = on ? HIGH : LOW;
    LOG_INFO("Reset_LED (RG6) -> %s\r\n", on ? "ON" : "OFF");
    LOG_REG("LATG", LATG);
}

void statusLedsSetTrap(bool on) {
    if (on) {
        CPU_TRAP_LED_LAT_SET();
    } else {
        CPU_TRAP_LED_LAT_CLR();
    }
    LOG_VERBOSE("CPU_Trap_LED (RE1) -> %s\r\n", on ? "ON" : "OFF");
}

static inline void updateHeartbeatLed1ms(void) {
    switch (s_heartbeat_mode) {
        case STATUS_LED_MODE_OFF:
            HEARTBEAT_LED_PIN = LOW;
            break;

        case STATUS_LED_MODE_ON:
            HEARTBEAT_LED_PIN = HIGH;
            break;

        case STATUS_LED_MODE_BLINK_SLOW:
            s_hb_ms++;
            if (s_hb_ms >= (LED_BLINK_SLOW_HALF_MS * 2u)) {
                s_hb_ms = 0u;
            }
            HEARTBEAT_LED_PIN = (s_hb_ms < LED_BLINK_SLOW_HALF_MS) ? HIGH : LOW;
            break;

        case STATUS_LED_MODE_BLINK_FAST:
            s_hb_ms++;
            if (s_hb_ms >= (LED_BLINK_FAST_HALF_MS * 2u)) {
                s_hb_ms = 0u;
            }
            HEARTBEAT_LED_PIN = (s_hb_ms < LED_BLINK_FAST_HALF_MS) ? HIGH : LOW;
            break;

        case STATUS_LED_MODE_BREATHE:
        default:
            /* 100 Hz software PWM */
            HEARTBEAT_LED_PIN = (s_hb_pwm_phase < s_hb_duty) ? HIGH : LOW;
            s_hb_pwm_phase++;
            if (s_hb_pwm_phase >= LED_PWM_PERIOD_MS) {
                s_hb_pwm_phase = 0u;
            }

            /* Ramp duty 0..10..0 at LED_BREATHE_STEP_MS intervals */
            s_hb_ms++;
            if (s_hb_ms >= LED_BREATHE_STEP_MS) {
                s_hb_ms = 0u;
                if (s_hb_inhale) {
                    if (s_hb_duty < LED_PWM_PERIOD_MS) {
                        s_hb_duty++;
                    } else {
                        s_hb_inhale = false;
                    }
                } else {
                    if (s_hb_duty > 0u) {
                        s_hb_duty--;
                    } else {
                        s_hb_inhale = true;
                    }
                }
            }
            break;
    }
}

static inline void updateErrorLed1ms(void) {
    switch (s_error_mode) {
        case STATUS_LED_MODE_ON:
            ERROR_LED_PIN = HIGH;
            break;

        case STATUS_LED_MODE_BLINK_SLOW:
            s_err_ms++;
            if (s_err_ms >= (LED_BLINK_SLOW_HALF_MS * 2u)) {
                s_err_ms = 0u;
            }
            ERROR_LED_PIN = (s_err_ms < LED_BLINK_SLOW_HALF_MS) ? HIGH : LOW;
            break;

        case STATUS_LED_MODE_BLINK_FAST:
            s_err_ms++;
            if (s_err_ms >= (LED_BLINK_FAST_HALF_MS * 2u)) {
                s_err_ms = 0u;
            }
            ERROR_LED_PIN = (s_err_ms < LED_BLINK_FAST_HALF_MS) ? HIGH : LOW;
            break;

        case STATUS_LED_MODE_OFF:
        case STATUS_LED_MODE_BREATHE:
        default:
            ERROR_LED_PIN = LOW;
            break;
    }
}

void statusLedsTick1ms(void) {
    updateHeartbeatLed1ms();
    updateErrorLed1ms();
}
