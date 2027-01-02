/*
 * File:   uart3_console.h
 *
 * Non-blocking DMA-backed ring-buffer UART3 console driver for the CP2104
 * USB-C bridge (U1401) via TXB0102 level shifter (U1403) on
 * PIC32MZ2048EFM100-I/GJX (U1301).
 *
 *   - TX: RD14 (RPD14R = 0b0001 -> U3TX) via DMA Channel 0 (one-shot chunks)
 *   - RX: RD15 (U3RXR  = 0b1011 <- RPD15) via DMA Channel 1 (auto-en circular)
 *   - Clock: PBCLK2 (100 MHz)
 *   - Baud:  115200 8N1 (BRGH = 1, U3BRG = 216 -> 115207 bps, +0.006% error)
 *            Stays at a standard CP2104 baud rate per issue #5 errata.
 *   - Power sequencing: TXB0102 (U1403) has VCCA = +3.3V_USB and VCCB = +3.3V.
 *     VCCA must not exceed VCCB, so UART3 TX/RX and DMA0/DMA1 stay gated until
 *     POS3P3_PGOOD (RF8) is HIGH. Never blocks boot if USB is unplugged or
 *     if +3.3V is still rising.
 *
 * Also implements _mon_putc() so standard printf() and core/debug_log.h macros
 * stream non-blockingly over UART3 via DMA0.
 */

#ifndef _UART3_CONSOLE_H
#define _UART3_CONSOLE_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>

#include "core/pic32mz_clocks.h"

#define UART3_BAUD_RATE 115200u
#define UART3_BRG_VALUE ((PBCLK2_HZ / (4u * UART3_BAUD_RATE)) - 1u)

/* Coherent DMA ring buffer sizes (must be powers of 2) */
#define UART3_TX_BUF_SIZE 4096u
#define UART3_RX_BUF_SIZE 512u

/* Interrupt priorities (below Timer2 systick 5/0 and Timer1 4/0) */
#define UART3_DMA_TX_IRQ_PRIORITY 2u
#define UART3_DMA_TX_IRQ_SUBPRIORITY 0u
#define UART3_DMA_RX_IRQ_PRIORITY 3u
#define UART3_DMA_RX_IRQ_SUBPRIORITY 0u
#define UART3_FAULT_IRQ_PRIORITY 3u
#define UART3_FAULT_IRQ_SUBPRIORITY 1u

typedef struct {
    uint32_t tx_bytes;
    uint32_t tx_dropped_bytes;
    uint32_t tx_dma_errors;
    uint32_t rx_bytes;
    uint32_t rx_dma_blocks;
    uint32_t rx_dma_errors;
    uint32_t rx_overrun_errors;
    uint32_t rx_framing_errors;
    uint32_t rx_parity_errors;
    bool bridge_ready;
    bool tx_dma_active;
} uart3_stats_t;

/* Initialize UART3 registers, coherent ring buffers, DMA0/DMA1, and power gate */
bool uart3Initialize(void);

/*
 * Poll POS3P3_PGOOD (RF8) to enable/disable UART3 and DMA0/DMA1 across
 * TXB0102 (U1403) without blocking. Call periodically from main loop.
 */
void uart3PollPowerSequencing(void);

/* True when UART3/DMA is initialized and POS3P3_PGOOD indicates +3.3V is up */
bool uart3IsBridgeReady(void);

/* Non-blocking TX helpers (return false if TX buffer is full) */
bool uart3WriteByte(uint8_t byte);
uint32_t uart3WriteBuffer(const uint8_t *data, uint32_t len);
uint32_t uart3WriteString(const char *str);

/* Non-blocking RX helpers (read directly from DMA1 circular ring buffer) */
bool uart3ReadByte(uint8_t *out_byte);
uint32_t uart3RxAvailable(void);

/* Snapshot counters and bridge status */
void uart3GetStats(uart3_stats_t *out_stats);

#endif /* _UART3_CONSOLE_H */
