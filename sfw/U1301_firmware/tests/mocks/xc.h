/*
 * Minimal PIC32MZ2048EFM100 <xc.h> mock for host-side unit tests and
 * static analysis (cppcheck / clang-tidy).
 *
 * Only used in tests/ and CI static analysis; never included in XC32 builds.
 */

#ifndef _HOST_MOCK_XC_H
#define _HOST_MOCK_XC_H

#include <stdint.h>

/* Compiler / MIPS intrinsics */
#define Nop() do { } while (0)
#ifndef __attribute__
#define __attribute__(x)
#endif
#define __ISR(vec, ipl) void __isr_##vec(void)

/* Mock CP0 core timer hook (defined in tests/host_tests.c) */
extern uint32_t mock_cp0_count;
static inline uint32_t _CP0_GET_COUNT(void) { return mock_cp0_count; }
static inline uint32_t _CP0_GET_CAUSE(void) { return 0u; }
static inline uint32_t _CP0_GET_EPC(void)   { return 0u; }
static inline uint32_t _CP0_GET_BADVADDR(void) { return 0u; }
static inline void __builtin_disable_interrupts(void) { }
static inline void __builtin_enable_interrupts(void)  { }

/* Mock Port E / G bits used by pin_macros.h in host tests */
typedef struct {
    unsigned RE0 : 1;
    unsigned RE1 : 1;
    unsigned RE2 : 1;
    unsigned RE3 : 1;
} mock_porte_bits_t;

typedef struct {
    unsigned LATE0 : 1;
    unsigned LATE1 : 1;
} mock_late_bits_t;

typedef struct {
    unsigned LATG0 : 1;
    unsigned LATG1 : 1;
    unsigned _pad  : 4;
    unsigned LATG6 : 1;
} mock_latg_bits_t;

extern volatile mock_porte_bits_t PORTEbits;
extern volatile mock_late_bits_t  LATEbits;
extern volatile mock_latg_bits_t  LATGbits;

#endif /* _HOST_MOCK_XC_H */
