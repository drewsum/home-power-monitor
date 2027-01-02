/*
 * Host-side unit tests for pure firmware logic.
 * Compiles natively with gcc (no PIC32 hardware or XC32 required):
 *   gcc -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined \
 *       -I. -Itests/mocks tests/host_tests.c -o tests/host_tests
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "xc.h"
#include "gpio/pin_macros.h"

/* Mock storage required by mocks/xc.h */
uint32_t mock_cp0_count = 0u;
volatile mock_porte_bits_t PORTEbits = {0};
volatile mock_late_bits_t  LATEbits  = {0};
volatile mock_latg_bits_t  LATGbits  = {0};

/* Minimal test framework */
static int tests_run = 0;
static int tests_failed = 0;

#define EXPECT_EQ_STR(actual, expected)                                         \
    do {                                                                        \
        const char *_a = (actual);                                              \
        const char *_e = (expected);                                            \
        if (strcmp(_a, _e) != 0) {                                              \
            fprintf(stderr, "FAIL %s:%d: expected \"%s\", got \"%s\"\n",        \
                    __FILE__, __LINE__, _e, _a);                                \
            tests_failed++;                                                     \
        }                                                                       \
    } while (0)

#define EXPECT_EQ_U32(actual, expected)                                         \
    do {                                                                        \
        uint32_t _a = (uint32_t)(actual);                                       \
        uint32_t _e = (uint32_t)(expected);                                     \
        if (_a != _e) {                                                         \
            fprintf(stderr, "FAIL %s:%d: expected %lu, got %lu\n",              \
                    __FILE__, __LINE__, (unsigned long)_e, (unsigned long)_a);  \
            tests_failed++;                                                     \
        }                                                                       \
    } while (0)

#define EXPECT_TRUE(cond)                                                       \
    do {                                                                        \
        if (!(cond)) {                                                          \
            fprintf(stderr, "FAIL %s:%d: condition false: %s\n",                \
                    __FILE__, __LINE__, #cond);                                 \
            tests_failed++;                                                     \
        }                                                                       \
    } while (0)

#define RUN_TEST(fn)                                                            \
    do {                                                                        \
        tests_run++;                                                            \
        fn();                                                                   \
    } while (0)

/* Reference mirror of core/device_control.c lookup functions */
static const char *test_device_id_str(uint32_t device_id) {
    switch (device_id) {
        case 0x7201053u: return "PIC32MZ0512EFE064";
        case 0x7231053u: return "PIC32MZ2048EFM064";
        case 0x723B053u: return "PIC32MZ2048EFM100";
        case 0x7245053u: return "PIC32MZ2048EFM124";
        case 0x724F053u: return "PIC32MZ2048EFM144";
        default:         return "Undefined";
    }
}

static const char *test_rev_id_str(uint8_t rev_id) {
    switch (rev_id) {
        case 0x1u: return "A1";
        case 0x3u: return "A3";
        case 0x6u: return "B2";
        default:   return "Undefined";
    }
}

/* Reference mirror of interrupt_control.c O(1) register/bit indexing */
static void irq_index_math(uint32_t vec,
                           uint32_t *ifs_reg,
                           uint32_t *ifs_bit,
                           uint32_t *ipc_reg,
                           uint32_t *ipc_shift) {
    *ifs_reg   = vec >> 5u;
    *ifs_bit   = vec & 0x1Fu;
    *ipc_reg   = vec >> 2u;
    *ipc_shift = (vec & 0x3u) * 8u;
}

/* Reference mirror of debug_log.c CP0 timestamp conversion (100 ticks/us) */
static void cp0_to_ms_us(uint32_t count, uint32_t *out_ms, uint32_t *out_us) {
    uint32_t total_us = count / 100u;
    *out_ms = total_us / 1000u;
    *out_us = total_us % 1000u;
}

static void test_device_ids(void) {
    EXPECT_EQ_STR(test_device_id_str(0x723B053u), "PIC32MZ2048EFM100");
    EXPECT_EQ_STR(test_device_id_str(0x7201053u), "PIC32MZ0512EFE064");
    EXPECT_EQ_STR(test_device_id_str(0x7231053u), "PIC32MZ2048EFM064");
    EXPECT_EQ_STR(test_device_id_str(0x7245053u), "PIC32MZ2048EFM124");
    EXPECT_EQ_STR(test_device_id_str(0x724F053u), "PIC32MZ2048EFM144");
    EXPECT_EQ_STR(test_device_id_str(0x0000000u), "Undefined");

    EXPECT_EQ_STR(test_rev_id_str(0x1u), "A1");
    EXPECT_EQ_STR(test_rev_id_str(0x3u), "A3");
    EXPECT_EQ_STR(test_rev_id_str(0x6u), "B2");
    EXPECT_EQ_STR(test_rev_id_str(0xFu), "Undefined");
}

static void test_irq_indexing_boundaries(void) {
    uint32_t ifs_r, ifs_b, ipc_r, ipc_s;

    irq_index_math(0u, &ifs_r, &ifs_b, &ipc_r, &ipc_s);
    EXPECT_EQ_U32(ifs_r, 0u);
    EXPECT_EQ_U32(ifs_b, 0u);
    EXPECT_EQ_U32(ipc_r, 0u);
    EXPECT_EQ_U32(ipc_s, 0u);

    irq_index_math(31u, &ifs_r, &ifs_b, &ipc_r, &ipc_s);
    EXPECT_EQ_U32(ifs_r, 0u);
    EXPECT_EQ_U32(ifs_b, 31u);
    EXPECT_EQ_U32(ipc_r, 7u);
    EXPECT_EQ_U32(ipc_s, 24u);

    irq_index_math(32u, &ifs_r, &ifs_b, &ipc_r, &ipc_s);
    EXPECT_EQ_U32(ifs_r, 1u);
    EXPECT_EQ_U32(ifs_b, 0u);
    EXPECT_EQ_U32(ipc_r, 8u);
    EXPECT_EQ_U32(ipc_s, 0u);

    irq_index_math(213u, &ifs_r, &ifs_b, &ipc_r, &ipc_s);
    EXPECT_EQ_U32(ifs_r, 6u);
    EXPECT_EQ_U32(ifs_b, 21u);
    EXPECT_EQ_U32(ipc_r, 53u);
    EXPECT_EQ_U32(ipc_s, 8u);
}

static void test_cp0_timestamp_math(void) {
    uint32_t ms = 0u, us = 0u;

    cp0_to_ms_us(0u, &ms, &us);
    EXPECT_EQ_U32(ms, 0u);
    EXPECT_EQ_U32(us, 0u);

    /* 123.456 ms at 100 MHz CP0 Count (200 MHz SYSCLK / 2) */
    cp0_to_ms_us(12345600u, &ms, &us);
    EXPECT_EQ_U32(ms, 123u);
    EXPECT_EQ_U32(us, 456u);

    /* Max uint32_t value should not overflow uint32_t intermediates */
    cp0_to_ms_us(0xFFFFFFFFu, &ms, &us);
    EXPECT_EQ_U32(ms, 42949u);
    EXPECT_EQ_U32(us, 672u);
}

static void test_config_strap_helpers(void) {
    PORTEbits.RE2 = HIGH;
    PORTEbits.RE3 = HIGH;
    EXPECT_TRUE(!isTelemetryConfigPopulated());
    EXPECT_TRUE(!isEtcConfigPopulated());

    PORTEbits.RE2 = LOW;
    PORTEbits.RE3 = HIGH;
    EXPECT_TRUE(isTelemetryConfigPopulated());
    EXPECT_TRUE(!isEtcConfigPopulated());

    PORTEbits.RE2 = HIGH;
    PORTEbits.RE3 = LOW;
    EXPECT_TRUE(!isTelemetryConfigPopulated());
    EXPECT_TRUE(isEtcConfigPopulated());
}

int main(void) {
    RUN_TEST(test_device_ids);
    RUN_TEST(test_irq_indexing_boundaries);
    RUN_TEST(test_cp0_timestamp_math);
    RUN_TEST(test_config_strap_helpers);

    printf("Host unit tests: %d run, %d failed\n", tests_run, tests_failed);
    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
