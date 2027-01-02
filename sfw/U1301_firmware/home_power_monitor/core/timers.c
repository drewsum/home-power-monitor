/*
 * File:   timers.c
 *
 * Monotonic 1 ms system tick (Timer2), CP0 Count microsecond delays,
 * optional Timer1 external 32.768 kHz T1CK tick, heartbeat service flags,
 * and timer status printer for PIC32MZ2048EFM100-I/GJX (U1301).
 */

#include <xc.h>
#include <stdio.h>

#include "core/pic32mz_clocks.h"
#include "core/timers.h"
#include "core/debug_log.h"
#include "core/interrupt_control.h"
#include "core/terminal_control.h"
#include "gpio/status_leds.h"

#define CORE_TIMER_HZ (SYSCLK_HZ / 2u)
#define CORE_TIMER_TICKS_PER_MS (CORE_TIMER_HZ / 1000u)
#define CORE_TIMER_TICKS_PER_US (CORE_TIMER_HZ / 1000000u)

static volatile uint32_t s_systick_ms = 0u;
static volatile bool s_systick_running = false;
static volatile uint32_t s_timer1_seconds = 0u;

static uint32_t s_last_cp0_count = 0u;
static uint64_t s_total_cp0_ticks = 0u;

heartbeat_flags_t g_heartbeat_flags = {0};

static inline void heartbeatServices100Hz(void) {
    uint32_t tick = ++g_heartbeat_flags.heartbeat_systick_100hz;
    g_heartbeat_flags.wdt_clear_request = true;

    /* Staggered 200 ms (20-tick) cadence */
    if ((tick % 20u) == 0u) {
        g_heartbeat_flags.telemetry_200ms_request = true;
    }

    /* 1 s (100-tick) cadence */
    if ((tick % 100u) == 0u) {
        g_heartbeat_flags.device_on_time_s++;
        g_heartbeat_flags.telemetry_print_1s_request = true;
        g_heartbeat_flags.update_error_leds_request = true;
    }

    /* 30 s (3000-tick) full terminal repaint */
    if ((tick % 3000u) == 0u) {
        g_heartbeat_flags.telemetry_full_repaint_30s_request = true;
    }
}

bool systickInitialize(void) {
    LOG_VERBOSE("systickInitialize: configuring Timer2 for %u Hz (PBCLK3=%lu Hz, PR2=%lu)\r\n",
                (unsigned)SYSTICK_HZ, (unsigned long)PBCLK3_HZ, (unsigned long)SYSTICK_T2_PR_VALUE);

    /* Stop Timer2 and configure as 16-bit timer on PBCLK3 */
    T2CON = 0u;
    T2CONbits.SIDL = 1;
    T2CONbits.TCKPS = SYSTICK_T2_PRESCALE_BITS;
    T2CONbits.T32 = 0;
    T2CONbits.TCS = 0;

    TMR2 = 0u;
    PR2 = (uint32_t)SYSTICK_T2_PR_VALUE;

    s_systick_ms = 0u;

    /* Configure Timer2 interrupt */
    clearInterruptFlag(IRQ_TIMER_2);
    setInterruptPriority(IRQ_TIMER_2, SYSTICK_IRQ_PRIORITY);
    setInterruptSubpriority(IRQ_TIMER_2, SYSTICK_IRQ_SUBPRIORITY);
    enableInterrupt(IRQ_TIMER_2);

    T2CONbits.ON = 1;
    s_systick_running = (T2CONbits.ON != 0u);

    LOG_INFO("System tick initialized (Timer2 @ %u Hz, prio=%u/%u)\r\n", (unsigned)SYSTICK_HZ,
             (unsigned)SYSTICK_IRQ_PRIORITY, (unsigned)SYSTICK_IRQ_SUBPRIORITY);
    LOG_REG("T2CON", T2CON);
    LOG_REG("PR2", PR2);

    return s_systick_running;
}

bool systickIsRunning(void) {
    return s_systick_running;
}

uint32_t systickGetMs(void) {
    return s_systick_ms;
}

bool timer1ExternalInit(void) {
    LOG_VERBOSE("timer1ExternalInit: configuring Timer1 on external T1CK (RC14, %lu Hz)\r\n",
                (unsigned long)SOSC_EXT_HZ);

    /*
     * Asynchronous external clock input (32.768 kHz X1202 on RC14/T1CK).
     * FSOSCEN remains OFF so the internal SOSC amplifier does not fight
     * the external active CMOS oscillator.
     */
    T1CON = 0u;
    T1CONbits.SIDL = 0;
    T1CONbits.TWDIS = 1;
    T1CONbits.TGATE = 0;
    T1CONbits.TCKPS = 0b00u; /* 1:1 prescaler */
    T1CONbits.TSYNC = 0;     /* asynchronous external clock */
    T1CONbits.TCS = 1;       /* external T1CK input */

    TMR1 = 0u;
    PR1 = (uint32_t)TIMER1_EXT_PR_1HZ;
    s_timer1_seconds = 0u;

    clearInterruptFlag(IRQ_TIMER_1);
    setInterruptPriority(IRQ_TIMER_1, TIMER1_EXT_IRQ_PRIORITY);
    setInterruptSubpriority(IRQ_TIMER_1, TIMER1_EXT_IRQ_SUBPRIORITY);
    enableInterrupt(IRQ_TIMER_1);

    T1CONbits.ON = 1;

    LOG_INFO("Timer1 external T1CK initialized (1 Hz, prio=%u/%u)\r\n",
             (unsigned)TIMER1_EXT_IRQ_PRIORITY, (unsigned)TIMER1_EXT_IRQ_SUBPRIORITY);
    LOG_REG("T1CON", T1CON);
    LOG_REG("PR1", PR1);

    return (T1CONbits.ON != 0u);
}

uint32_t timer1GetSeconds(void) {
    return s_timer1_seconds;
}

void delayUs(uint32_t us) {
    /*
     * Chunk in 1000 us steps so (chunk * CORE_TIMER_TICKS_PER_US) never
     * overflows 32 bits even for very large delays.
     */
    while (us > 0u) {
        uint32_t chunk = (us > 1000u) ? 1000u : us;
        uint32_t target_ticks = chunk * CORE_TIMER_TICKS_PER_US;
        uint32_t start = _CP0_GET_COUNT();
        while ((uint32_t)(_CP0_GET_COUNT() - start) < target_ticks) {
            Nop();
        }
        us -= chunk;
    }
}

void delayMs(uint32_t ms) {
    while (ms > 0u) {
        delayUs(1000u);
        ms--;
    }
}

/*
 * Strong override of weak debugLogGetTimestamp() in core/debug_log.c.
 * Uses hardware 1 ms systick + TMR2 sub-millisecond fraction once Timer2 is
 * running, falling back to CP0 Count during early boot before systick init.
 */
void debugLogGetTimestamp(uint32_t *out_ms, uint32_t *out_us) {
    if (s_systick_running) {
        uint32_t ms1;
        uint32_t tmr;
        uint32_t ms2;
        do {
            ms1 = s_systick_ms;
            tmr = TMR2;
            ms2 = s_systick_ms;
        } while (ms1 != ms2);

        uint32_t period = (uint32_t)PR2 + 1u;
        uint32_t us = (period > 0u) ? (uint32_t)(((uint64_t)tmr * 1000u) / (uint64_t)period) : 0u;
        if (out_ms != NULL) {
            *out_ms = ms1;
        }
        if (out_us != NULL) {
            *out_us = us;
        }
        return;
    }

    uint32_t now = _CP0_GET_COUNT();
    uint32_t delta = now - s_last_cp0_count;
    s_last_cp0_count = now;
    s_total_cp0_ticks += (uint64_t)delta;

    uint64_t ms = s_total_cp0_ticks / (uint64_t)CORE_TIMER_TICKS_PER_MS;
    uint64_t rem = s_total_cp0_ticks % (uint64_t)CORE_TIMER_TICKS_PER_MS;
    uint64_t us = rem / (uint64_t)CORE_TIMER_TICKS_PER_US;

    if (out_ms != NULL) {
        *out_ms = (uint32_t)ms;
    }
    if (out_us != NULL) {
        *out_us = (uint32_t)us;
    }
}

void printTimerStatus(uint8_t timer_number) {
    static const char *const prescale_type_b[8] = {"1:1",  "1:2",  "1:4",  "1:8",
                                                   "1:16", "1:32", "1:64", "1:256"};
    static const char *const prescale_type_a[4] = {"1:1", "1:8", "1:64", "1:256"};

    if (timer_number < 1u || timer_number > 9u) {
        LOG_WARN("printTimerStatus: invalid timer number %u\r\n", (unsigned)timer_number);
        return;
    }

    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    LOG_INFO("Timer %u Status:\r\n", (unsigned)timer_number);
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);

    if (timer_number == 1u) {
        printf("    Enable: %s, Stop in Idle: %s, Async Write Disable: %s\r\n",
               T1CONbits.ON ? "On" : "Off", T1CONbits.SIDL ? "True" : "False",
               T1CONbits.TWDIS ? "Enabled" : "Disabled");
        printf("    Gating: %s, Sync: %s, Source: %s\r\n", T1CONbits.TGATE ? "Enabled" : "Disabled",
               T1CONbits.TSYNC ? "Enabled" : "Disabled",
               T1CONbits.TCS ? "External (T1CK)" : "PBCLK3");
        printf("    TMR1: %u, PR1: %u, Prescaler: %s\r\n", (unsigned)TMR1, (unsigned)PR1,
               prescale_type_a[T1CONbits.TCKPS]);
        terminalTextAttributesReset();
        return;
    }

    /* Type B timers (T2..T9) */
    uint32_t on = 0u, sidl = 0u, tgate = 0u, t32 = 0u, tcs = 0u, tckps = 0u;
    uint32_t tmr = 0u, pr = 0u;
    bool has_t32 = false;

    switch (timer_number) {
        case 2u:
            on = T2CONbits.ON;
            sidl = T2CONbits.SIDL;
            tgate = T2CONbits.TGATE;
            t32 = T2CONbits.T32;
            has_t32 = true;
            tcs = T2CONbits.TCS;
            tckps = T2CONbits.TCKPS;
            tmr = TMR2;
            pr = PR2;
            break;
        case 3u:
            on = T3CONbits.ON;
            sidl = T3CONbits.SIDL;
            tgate = T3CONbits.TGATE;
            tcs = T3CONbits.TCS;
            tckps = T3CONbits.TCKPS;
            tmr = TMR3;
            pr = PR3;
            break;
        case 4u:
            on = T4CONbits.ON;
            sidl = T4CONbits.SIDL;
            tgate = T4CONbits.TGATE;
            t32 = T4CONbits.T32;
            has_t32 = true;
            tcs = T4CONbits.TCS;
            tckps = T4CONbits.TCKPS;
            tmr = TMR4;
            pr = PR4;
            break;
        case 5u:
            on = T5CONbits.ON;
            sidl = T5CONbits.SIDL;
            tgate = T5CONbits.TGATE;
            tcs = T5CONbits.TCS;
            tckps = T5CONbits.TCKPS;
            tmr = TMR5;
            pr = PR5;
            break;
        case 6u:
            on = T6CONbits.ON;
            sidl = T6CONbits.SIDL;
            tgate = T6CONbits.TGATE;
            t32 = T6CONbits.T32;
            has_t32 = true;
            tcs = T6CONbits.TCS;
            tckps = T6CONbits.TCKPS;
            tmr = TMR6;
            pr = PR6;
            break;
        case 7u:
            on = T7CONbits.ON;
            sidl = T7CONbits.SIDL;
            tgate = T7CONbits.TGATE;
            tcs = T7CONbits.TCS;
            tckps = T7CONbits.TCKPS;
            tmr = TMR7;
            pr = PR7;
            break;
        case 8u:
            on = T8CONbits.ON;
            sidl = T8CONbits.SIDL;
            tgate = T8CONbits.TGATE;
            t32 = T8CONbits.T32;
            has_t32 = true;
            tcs = T8CONbits.TCS;
            tckps = T8CONbits.TCKPS;
            tmr = TMR8;
            pr = PR8;
            break;
        case 9u:
            on = T9CONbits.ON;
            sidl = T9CONbits.SIDL;
            tgate = T9CONbits.TGATE;
            tcs = T9CONbits.TCS;
            tckps = T9CONbits.TCKPS;
            tmr = TMR9;
            pr = PR9;
            break;
        default:
            return;
    }

    printf("    Enable: %s, Stop in Idle: %s, Gating: %s\r\n", on ? "On" : "Off",
           sidl ? "True" : "False", tgate ? "Enabled" : "Disabled");
    if (has_t32) {
        printf("    32-bit Mode: %s\r\n", t32 ? "Enabled" : "Disabled");
    }
    printf("    Source: %s, TMR: %lu, PR: %lu, Prescaler: %s\r\n", tcs ? "External" : "PBCLK3",
           (unsigned long)tmr, (unsigned long)pr, prescale_type_b[tckps & 0x7u]);
    terminalTextAttributesReset();
}

/* Timer2 1 kHz system tick ISR (no LOG_* / printf allowed) */
void __ISR(_TIMER_2_VECTOR, IPL5SRS) systickTimer2ISR(void) {
    static uint8_t div10 = 0u;

    s_systick_ms++;
    statusLedsTick1ms();

    div10++;
    if (div10 >= 10u) {
        div10 = 0u;
        heartbeatServices100Hz();
    }

    clearInterruptFlag(IRQ_TIMER_2);
}

/* Timer1 optional 1 Hz external T1CK ISR (no LOG_* / printf allowed) */
void __ISR(_TIMER_1_VECTOR, IPL4SRS) timer1ExternalISR(void) {
    s_timer1_seconds++;
    clearInterruptFlag(IRQ_TIMER_1);
}
