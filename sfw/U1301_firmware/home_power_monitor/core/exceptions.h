/*
 * File:   exceptions.h
 *
 * CPU exception handlers and persistent fault latch for PIC32MZ2048EFM100
 * (issue #9, ported from Thermal_Camera application/error_handler.c).
 *
 * NOTE: Never call printf() or LOG_* macros inside exception handlers.
 *       Exception handlers dump directly via UART3 registers (once enabled
 *       by issue #12) and latch fault state into persistent RAM so normal
 *       code can log it after reset via exceptionsPrintLastFault().
 */

#ifndef _EXCEPTIONS_H
#define _EXCEPTIONS_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>

#define EXCEPTION_FAULT_MAGIC   (0x45584331u) /* "EXC1" */
#define EXCEPTION_EXCCODE_DBE   (7u)          /* Data Bus Error */
#define EXCEPTION_SB_TARGETS    (14u)         /* SBT0..SBT13 on PIC32MZ EF */

typedef enum {
    EXC_TYPE_NONE      = 0u,
    EXC_TYPE_GENERAL   = 1u,
    EXC_TYPE_TLB       = 2u,
    EXC_TYPE_CACHE     = 3u,
    EXC_TYPE_BOOTSTRAP = 4u
} exception_type_t;

typedef struct {
    uint32_t magic;
    uint32_t type;
    uint32_t exccode;
    uint32_t epc;
    uint32_t badvaddr;
    uint32_t cause;
    uint32_t sbflag;
} exception_fault_info_t;

// Standard XC32 exception handler overrides
void __attribute__((nomips16)) _general_exception_handler(void);
void __attribute__((nomips16)) _simple_tlb_refill_exception_handler(void);
void __attribute__((nomips16)) _cache_err_exception_handler(void);
void __attribute__((nomips16)) _bootstrap_exception_handler(void);

// Raw register-level UART3 dump helpers (safe inside exception context)
void exceptionPrint(const char *str);
void exceptionPrintHex(const char *label, uint32_t value);

// Non-ISR helpers to inspect/log and clear a latched fault after reset
bool exceptionsHasLatchedFault(void);
void exceptionsPrintLastFault(void);
void exceptionsClearLastFault(void);

#endif /* _EXCEPTIONS_H */
