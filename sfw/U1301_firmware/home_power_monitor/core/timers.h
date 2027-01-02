/*
 * File:   timers.h
 *
 * Monotonic 1 ms system tick (Timer2), microsecond/millisecond delay helpers
 * (MIPS CP0 Count), optional Timer1 external 32.768 kHz T1CK timekeeping,
 * heartbeat service flags, and timer status printer for
 * PIC32MZ2048EFM100-I/GJX (U1301).
 *
 * Also overrides the weak debugLogGetTimestamp() in core/debug_log.c with the
 * hardware 1 ms systick + TMR2 sub-millisecond fraction once initialized, so
 * verbose log timestamps stay exact across long idle gaps (>42.95 s).
 */

#ifndef _TIMERS_H
#define _TIMERS_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>

/* Timer2 system tick configuration (PBCLK3 = 50 MHz, prescaler 1:16) */
#define SYSTICK_HZ 1000u
#define SYSTICK_T2_PRESCALE_BITS 0b100u /* 1:16 */
#define SYSTICK_T2_PRESCALE_DIV 16u
#define SYSTICK_T2_PR_VALUE ((PBCLK3_HZ / (SYSTICK_T2_PRESCALE_DIV * SYSTICK_HZ)) - 1u)

/* Interrupt priorities for timers */
#define SYSTICK_IRQ_PRIORITY 5u
#define SYSTICK_IRQ_SUBPRIORITY 0u
#define TIMER1_EXT_IRQ_PRIORITY 4u
#define TIMER1_EXT_IRQ_SUBPRIORITY 0u

/* Optional Timer1 external 32.768 kHz (X1202 on RC14/T1CK) 1 Hz tick */
#define TIMER1_EXT_PR_1HZ (SOSC_EXT_HZ - 1u)

/* Periodic service flags set from the 100 Hz heartbeat divider in Timer2 ISR */
typedef struct {
    volatile uint32_t heartbeat_systick_100hz;
    volatile uint32_t device_on_time_s;
    volatile bool wdt_clear_request;
    volatile bool telemetry_200ms_request;
    volatile bool telemetry_print_1s_request;
    volatile bool telemetry_full_repaint_30s_request;
    volatile bool update_error_leds_request;
} heartbeat_flags_t;

extern heartbeat_flags_t g_heartbeat_flags;

/* Initialize Timer2 for a 1 ms (1 kHz) monotonic system tick */
bool systickInitialize(void);
bool systickIsRunning(void);
uint32_t systickGetMs(void);

/*
 * Optional: configure Timer1 using external 32.768 kHz CMOS oscillator
 * (X1202 on RC14/SOSCO/T1CK) in asynchronous mode for a low-drift 1 Hz tick.
 */
bool timer1ExternalInit(void);
uint32_t timer1GetSeconds(void);

/* Blocking delay utilities backed by MIPS CP0 Count (wrap-safe) */
void delayUs(uint32_t us);
void delayMs(uint32_t ms);

/* Print live configuration and counter state for Timer 1..9 */
void printTimerStatus(uint8_t timer_number);

#endif /* _TIMERS_H */
