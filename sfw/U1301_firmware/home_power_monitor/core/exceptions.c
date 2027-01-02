/*
 * File:   exceptions.c
 *
 * CPU exception handlers for PIC32MZ2048EFM100 (issue #9).
 *
 * Ported from Thermal_Camera application/error_handler.c and adapted for
 * PIC32MZ EF (single SBFLAG register and SBT0..SBT13 target error logs,
 * instead of DA's SBFLAG0..3 / SBT12).
 *
 * Hardware bring-up note:
 *   - CPU_Trap_LED (RE1) is driven directly here until issue #10 adds
 *     GPIO/pin_macros.
 *   - Raw UART3 dumps guard on U3MODEbits.ON so an early fault before
 *     issue #12 initializes UART3 will not hang waiting on UTXBF.
 */

#include <xc.h>

#include "core/exceptions.h"
#include "core/debug_log.h"
#include "core/interrupt_control.h"
#include "core/terminal_control.h"

/* Persistent across resets so main() can report the last fault via LOG_ERROR */
static volatile exception_fault_info_t __attribute__((persistent, coherent))
    exception_last_fault;

static inline void exceptionTrapLedOn(void) {
    /* TODO(#10): Replace direct RE1 register writes with CPU_Trap_LED pin macros. */
    TRISECLR = _TRISE_TRISE1_MASK;
    LATESET = _LATE_LATE1_MASK;
}

static inline void exceptionKickWatchdogAndDmt(void) {
    if (WDTCONbits.ON) {
        WDTCONbits.WDTCLRKEY = 0x5743u;
    }
    if (DMTCONbits.ON) {
        DMTPRECLRbits.STEP1 = 0x40u;
        DMTCLRbits.STEP2 = 0x08u;
    }
}

void exceptionPrint(const char *str) {
    if ((str == NULL) || (U3MODEbits.ON == 0u)) {
        return;
    }
    while (*str != '\0') {
        while (U3STAbits.UTXBF) {
            /* wait for TX FIFO space */
        }
        U3TXREG = (uint32_t)(uint8_t)(*str++);
    }
}

void exceptionPrintHex(const char *label, uint32_t value) {
    static const char hex_chars[] = "0123456789ABCDEF";
    char buf[11]; /* "0x" + 8 hex digits + '\0' */

    if (U3MODEbits.ON == 0u) {
        return;
    }
    exceptionPrint(label);

    buf[0] = '0';
    buf[1] = 'x';
    int nibble;
    for (nibble = 0; nibble < 8; nibble++) {
        buf[2 + nibble] = hex_chars[(value >> ((7 - nibble) * 4)) & 0x0Fu];
    }
    buf[10] = '\0';

    exceptionPrint(buf);
    exceptionPrint("\r\n");
}

static void exceptionLatchAndDump(exception_type_t type, const char *title) {
    uint32_t cause = _CP0_GET_CAUSE();
    uint32_t epc = _CP0_GET_EPC();
    uint32_t badvaddr = _CP0_GET_BADVADDR();
    uint32_t exccode = (cause >> 2u) & 0x1Fu;
    uint32_t sbflag = SBFLAG;

    exception_last_fault.magic = EXCEPTION_FAULT_MAGIC;
    exception_last_fault.type = (uint32_t)type;
    exception_last_fault.exccode = exccode;
    exception_last_fault.epc = epc;
    exception_last_fault.badvaddr = badvaddr;
    exception_last_fault.cause = cause;
    exception_last_fault.sbflag = sbflag;

    exceptionTrapLedOn();
    disableGlobalInterrupts();
    exceptionKickWatchdogAndDmt();

    exceptionPrint("\r\n" TERMINAL_SGR(RED_COLOR, BOLD_FONT));
    exceptionPrint(title);
    exceptionPrint(TERMINAL_SGR_RESET "\r\n");

    exceptionPrintHex("EXCCODE:  ", exccode);
    exceptionPrintHex("EPC:      ", epc);
    exceptionPrintHex("BadVAddr: ", badvaddr);
    exceptionPrintHex("Cause:    ", cause);

    /* On Data Bus Error (EXCCODE 7), dump System Bus fault state (EF layout) */
    if ((type == EXC_TYPE_GENERAL) && (exccode == EXCEPTION_EXCCODE_DBE)) {
        exceptionPrintHex("SBFLAG:   ", sbflag);

        /*
         * SBT0..SBT13 error registers sit at 0x400-byte (256-word) strides
         * starting at SBT0ELOG1 (0xBF8F8020). Dump any flagged target.
         */
        uint32_t target;
        for (target = 0u; target < EXCEPTION_SB_TARGETS; target++) {
            if ((sbflag & (1u << target)) != 0u) {
                volatile const uint32_t *sbt_elog1 = &SBT0ELOG1 + (target * 256u);
                exceptionPrintHex("SBTx target: ", target);
                exceptionPrintHex("  ELOG1:     ", sbt_elog1[0]);
                exceptionPrintHex("  ELOG2:     ", sbt_elog1[1]);
                exceptionPrintHex("  ECON:      ", sbt_elog1[2]);
            }
        }
    }

    while (true) {
        Nop();
    }
}

void __attribute__((nomips16)) _general_exception_handler(void) {
    exceptionLatchAndDump(EXC_TYPE_GENERAL, "CPU General Exception!");
}

void __attribute__((nomips16)) _simple_tlb_refill_exception_handler(void) {
    exceptionLatchAndDump(EXC_TYPE_TLB, "CPU TLB Refill Exception!");
}

void __attribute__((nomips16)) _cache_err_exception_handler(void) {
    exceptionLatchAndDump(EXC_TYPE_CACHE, "CPU Cache Error Exception!");
}

void __attribute__((nomips16)) _bootstrap_exception_handler(void) {
    exceptionLatchAndDump(EXC_TYPE_BOOTSTRAP, "CPU Bootstrap Exception!");
}

bool exceptionsHasLatchedFault(void) {
    return (exception_last_fault.magic == EXCEPTION_FAULT_MAGIC);
}

void exceptionsPrintLastFault(void) {
    if (!exceptionsHasLatchedFault()) {
        LOG_VERBOSE("exceptionsPrintLastFault: no latched CPU fault\r\n");
        return;
    }

    const char *type_str = "Unknown";
    switch ((exception_type_t)exception_last_fault.type) {
        case EXC_TYPE_GENERAL:   type_str = "General";   break;
        case EXC_TYPE_TLB:       type_str = "TLB Refill"; break;
        case EXC_TYPE_CACHE:     type_str = "Cache Error"; break;
        case EXC_TYPE_BOOTSTRAP: type_str = "Bootstrap"; break;
        default: break;
    }

    LOG_ERROR("Latched CPU exception: type=%s, EXCCODE=%lu, EPC=0x%08lX, BadVAddr=0x%08lX, Cause=0x%08lX, SBFLAG=0x%08lX\r\n",
              type_str,
              (unsigned long)exception_last_fault.exccode,
              (unsigned long)exception_last_fault.epc,
              (unsigned long)exception_last_fault.badvaddr,
              (unsigned long)exception_last_fault.cause,
              (unsigned long)exception_last_fault.sbflag);
}

void exceptionsClearLastFault(void) {
    exception_last_fault.magic = 0u;
    exception_last_fault.type = (uint32_t)EXC_TYPE_NONE;
    exception_last_fault.exccode = 0u;
    exception_last_fault.epc = 0u;
    exception_last_fault.badvaddr = 0u;
    exception_last_fault.cause = 0u;
    exception_last_fault.sbflag = 0u;
}
