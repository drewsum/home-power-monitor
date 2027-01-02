/*
 * File:   debug_log.c
 *
 * Boot timestamp support for debug logging macros (core/debug_log.h).
 *
 * Uses the PIC32MZ MIPS CP0 Count register (runs at SYSCLK / 2 = 100 MHz
 * from reset with zero peripheral configuration). Tracks 32-bit rollovers
 * (~42.95 s period at 100 MHz) into a 64-bit accumulator.
 *
 * TODO (issue #11): Optionally override with the hardware 1 ms system tick
 *                   so long idle gaps (>42.95 s) never lose a rollover.
 */

#include <xc.h>
#include <stdint.h>

#include "core/debug_log.h"
#include "core/pic32mz_clocks.h"

#define CORE_TIMER_HZ               (SYSCLK_HZ / 2u)
#define CORE_TIMER_TICKS_PER_MS     (CORE_TIMER_HZ / 1000u)
#define CORE_TIMER_TICKS_PER_US     (CORE_TIMER_HZ / 1000000u)

static uint32_t s_last_cp0_count = 0u;
static uint64_t s_total_cp0_ticks = 0u;

void __attribute__((weak)) debugLogGetTimestamp(uint32_t *out_ms, uint32_t *out_us) {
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
