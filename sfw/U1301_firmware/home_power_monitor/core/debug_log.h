/*
 * File:   debug_log.h
 *
 * Compile-time configurable debug logging macros for UART3 printf hooks
 * with ANSI terminal colors (via core/terminal_control.h).
 * Safe to use before UART3 (issue #12) is initialized: calls route through
 * standard printf() so output works automatically once UART3 _mon_putc()
 * is wired up.
 *
 * Verbosity levels:
 *   - Default (DEBUG_LOG_VERBOSE not defined):
 *       LOG_INFO / LOG_WARN / LOG_ERROR emit colored messages without timestamps.
 *       LOG_VERBOSE and LOG_REG compile out completely (zero overhead).
 *   - Verbose (define DEBUG_LOG_VERBOSE at compile time, e.g. -DDEBUG_LOG_VERBOSE):
 *       All log macros prefix output with cyan boot time [      ms.us ms]
 *       sourced from the CP0 core timer early in boot and from the 1 ms
 *       Timer2 systick once systickInitialize() runs (core/timers.c, #11),
 *       and LOG_VERBOSE / LOG_REG emit fine-grained / register-level
 *       detail.
 *
 * Color scheme (both default and verbose levels):
 *   - Timestamp:   cyan    (verbose mode only)
 *   - LOG_INFO:    green
 *   - LOG_WARN:    yellow  (bold)
 *   - LOG_ERROR:   red     (bold)
 *   - LOG_VERBOSE: cyan
 *   - LOG_REG:     magenta
 *
 * NOTE: Never call LOG_* macros from inside an ISR or inside a back-to-back
 *       SYSKEY unlock sequence.
 */

#ifndef _DEBUG_LOG_H
#define _DEBUG_LOG_H

#include <stdio.h>
#include <stdint.h>

#include "core/terminal_control.h"

// Uncomment to force verbose logging locally, or pass -DDEBUG_LOG_VERBOSE in CMake.
// #define DEBUG_LOG_VERBOSE

// Boot timestamp helper (implemented in core/debug_log.c).
// Populates whole milliseconds and sub-millisecond microseconds since boot.
void debugLogGetTimestamp(uint32_t *out_ms, uint32_t *out_us);

#ifdef DEBUG_LOG_VERBOSE

#define DEBUG_LOG_PREFIX()                                                                         \
    do {                                                                                           \
        uint32_t _log_ms = 0u, _log_us = 0u;                                                       \
        debugLogGetTimestamp(&_log_ms, &_log_us);                                                  \
        printf(TERMINAL_SGR(CYAN_COLOR, NORMAL_FONT) "[%8lu.%03lu ms] " TERMINAL_SGR_RESET,        \
               (unsigned long)_log_ms, (unsigned long)_log_us);                                    \
    } while (0)

#define LOG_INFO(fmt, ...)                                                                         \
    do {                                                                                           \
        DEBUG_LOG_PREFIX();                                                                        \
        printf(TERMINAL_SGR(GREEN_COLOR, NORMAL_FONT) fmt TERMINAL_SGR_RESET, ##__VA_ARGS__);      \
    } while (0)

#define LOG_WARN(fmt, ...)                                                                          \
    do {                                                                                            \
        DEBUG_LOG_PREFIX();                                                                         \
        printf(                                                                                     \
            TERMINAL_SGR(YELLOW_COLOR, BOLD_FONT) "[WARN] " fmt TERMINAL_SGR_RESET, ##__VA_ARGS__); \
    } while (0)

#define LOG_ERROR(fmt, ...)                                                                        \
    do {                                                                                           \
        DEBUG_LOG_PREFIX();                                                                        \
        printf(TERMINAL_SGR(RED_COLOR, BOLD_FONT) "[ERR] " fmt TERMINAL_SGR_RESET, ##__VA_ARGS__); \
    } while (0)

#define LOG_VERBOSE(fmt, ...)                                                                       \
    do {                                                                                            \
        DEBUG_LOG_PREFIX();                                                                         \
        printf(                                                                                     \
            TERMINAL_SGR(CYAN_COLOR, NORMAL_FONT) "[VERB] " fmt TERMINAL_SGR_RESET, ##__VA_ARGS__); \
    } while (0)

#define LOG_REG(reg_name, reg_val)                                                                 \
    do {                                                                                           \
        DEBUG_LOG_PREFIX();                                                                        \
        printf(                                                                                    \
            TERMINAL_SGR(MAGENTA_COLOR, NORMAL_FONT) "[REG] %s = 0x%08lX\r\n" TERMINAL_SGR_RESET,  \
            (reg_name), (unsigned long)(reg_val));                                                 \
    } while (0)

#else /* Default verbosity */

#define LOG_INFO(fmt, ...)                                                                         \
    printf(TERMINAL_SGR(GREEN_COLOR, NORMAL_FONT) fmt TERMINAL_SGR_RESET, ##__VA_ARGS__)

#define LOG_WARN(fmt, ...)                                                                         \
    printf(TERMINAL_SGR(YELLOW_COLOR, BOLD_FONT) "[WARN] " fmt TERMINAL_SGR_RESET, ##__VA_ARGS__)

#define LOG_ERROR(fmt, ...)                                                                        \
    printf(TERMINAL_SGR(RED_COLOR, BOLD_FONT) "[ERR] " fmt TERMINAL_SGR_RESET, ##__VA_ARGS__)

#define LOG_VERBOSE(fmt, ...)                                                                      \
    do {                                                                                           \
    } while (0)
#define LOG_REG(reg_name, reg_val)                                                                 \
    do {                                                                                           \
    } while (0)

#endif /* DEBUG_LOG_VERBOSE */

#endif /* _DEBUG_LOG_H */
