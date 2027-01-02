/*
 * File:   uart3_console.c
 *
 * Non-blocking DMA-backed ring-buffer UART3 driver (DMA0 TX, DMA1 RX) and
 * XC32 _mon_putc() retarget for Home Power Monitor Rev A
 * (PIC32MZ2048EFM100-I/GJX, U1301).
 */

#include <xc.h>
#include <stddef.h>
#include <sys/kmem.h>

#include "uart/uart3_console.h"
#include "core/debug_log.h"
#include "core/interrupt_control.h"
#include "gpio/pin_macros.h"

#define UART3_TX_BUF_MASK (UART3_TX_BUF_SIZE - 1u)
#define UART3_RX_BUF_MASK (UART3_RX_BUF_SIZE - 1u)

/*
 * Coherent (uncached kseg1) buffers for DMA0 (TX) and DMA1 (RX) so the DMA
 * controller always sees fresh RAM contents without manual cache flushes.
 */
static uint8_t __attribute__((coherent, aligned(16))) s_tx_buf[UART3_TX_BUF_SIZE];
static volatile uint32_t s_tx_head = 0u;
static volatile uint32_t s_tx_tail = 0u;
static volatile uint32_t s_tx_dma_len = 0u;
static volatile bool s_tx_dma_active = false;

static uint8_t __attribute__((coherent, aligned(16))) s_rx_buf[UART3_RX_BUF_SIZE];
static volatile uint32_t s_rx_tail = 0u;

static volatile uint32_t s_tx_bytes = 0u;
static volatile uint32_t s_tx_dropped_bytes = 0u;
static volatile uint32_t s_tx_dma_errors = 0u;
static volatile uint32_t s_rx_bytes = 0u;
static volatile uint32_t s_rx_dma_blocks = 0u;
static volatile uint32_t s_rx_dma_errors = 0u;
static volatile uint32_t s_rx_overrun_errors = 0u;
static volatile uint32_t s_rx_framing_errors = 0u;
static volatile uint32_t s_rx_parity_errors = 0u;

static volatile bool s_initialized = false;
static volatile bool s_bridge_ready = false;

/* Must be called with interrupts disabled or from the DMA0 TX ISR */
static void uart3KickTxDma(void) {
    if (!s_bridge_ready || s_tx_dma_active || (s_tx_head == s_tx_tail)) {
        return;
    }

    uint32_t head = s_tx_head;
    uint32_t tail = s_tx_tail;
    uint32_t len = (head > tail) ? (head - tail) : (UART3_TX_BUF_SIZE - tail);

    if (len == 0u) {
        return;
    }

    s_tx_dma_len = len;
    s_tx_dma_active = true;

    DCH0CONbits.CHEN = 0;
    DCH0SSA = KVA_TO_PA((const void *)&s_tx_buf[tail]);
    DCH0SSIZ = len;
    DCH0INTCLR = 0x000000FFu;
    DCH0INTbits.CHBCIE = 1;
    DCH0INTbits.CHERIE = 1;
    clearInterruptFlag(IRQ_DMA0);
    enableInterrupt(IRQ_DMA0);
    DCH0CONbits.CHEN = 1;

    /* Force the first cell transfer immediately if U3TXREG FIFO has space */
    if (U3STAbits.UTXBF == 0u) {
        DCH0ECONbits.CFORCE = 1;
    }
}

static void uart3TxDmaInit(void) {
    disableInterrupt(IRQ_DMA0);
    clearInterruptFlag(IRQ_DMA0);

    DCH0CON = 0u;
    DCH0CONbits.CHPRI = 2u;
    DCH0CONbits.CHCHN = 0;
    DCH0CONbits.CHAEN = 0; /* One-shot per contiguous ring-buffer chunk */

    DCH0ECON = 0u;
    DCH0ECONbits.CHSIRQ = IRQ_UART3_TX;
    DCH0ECONbits.SIRQEN = 1;

    DCH0DSA = KVA_TO_PA((const void *)&U3TXREG);
    DCH0DSIZ = 1u;
    DCH0CSIZ = 1u;

    DCH0INT = 0u;
    DCH0INTbits.CHBCIE = 1;
    DCH0INTbits.CHERIE = 1;

    setInterruptPriority(IRQ_DMA0, UART3_DMA_TX_IRQ_PRIORITY);
    setInterruptSubpriority(IRQ_DMA0, UART3_DMA_TX_IRQ_SUBPRIORITY);
    clearInterruptFlag(IRQ_DMA0);
}

static void uart3RxDmaInit(void) {
    disableInterrupt(IRQ_DMA1);
    clearInterruptFlag(IRQ_DMA1);

    DCH1CON = 0u;
    DCH1CONbits.CHPRI = 3u;
    DCH1CONbits.CHCHN = 0;
    DCH1CONbits.CHAEN = 1; /* Auto-enable for continuous circular RX ring buffer */

    DCH1ECON = 0u;
    DCH1ECONbits.CHSIRQ = IRQ_UART3_RX;
    DCH1ECONbits.SIRQEN = 1;

    DCH1SSA = KVA_TO_PA((const void *)&U3RXREG);
    DCH1SSIZ = 1u;
    DCH1DSA = KVA_TO_PA((const void *)&s_rx_buf[0]);
    DCH1DSIZ = UART3_RX_BUF_SIZE;
    DCH1CSIZ = 1u;

    DCH1INT = 0u;
    DCH1INTbits.CHBCIE = 1;
    DCH1INTbits.CHERIE = 1;

    setInterruptPriority(IRQ_DMA1, UART3_DMA_RX_IRQ_PRIORITY);
    setInterruptSubpriority(IRQ_DMA1, UART3_DMA_RX_IRQ_SUBPRIORITY);
    clearInterruptFlag(IRQ_DMA1);
    enableInterrupt(IRQ_DMA1);
}

static void uart3SetBridgeState(bool ready) {
    uint8_t saved_ie = getGlobalInterruptsState();
    disableGlobalInterrupts();

    if (ready) {
        U3STAbits.OERR = 0;
        U3STAbits.URXEN = 1;
        U3STAbits.UTXEN = 1;
        U3MODEbits.ON = 1;
        DCH1CONbits.CHEN = 1;
        s_bridge_ready = true;
        uart3KickTxDma();
    } else {
        DCH0CONbits.CHEN = 0;
        DCH1CONbits.CHEN = 0;
        s_tx_dma_active = false;
        s_tx_dma_len = 0u;
        disableInterrupt(IRQ_DMA0);
        U3STAbits.UTXEN = 0;
        U3STAbits.URXEN = 0;
        U3MODEbits.ON = 0;
        s_bridge_ready = false;
    }

    setGlobalInterruptsState(saved_ie);
}

bool uart3Initialize(void) {
    /*
     * Preserve TX ring-buffer contents queued during early boot before
     * uart3Initialize() ran so every boot-step log flushes over DMA0 once
     * the bridge becomes ready. Reset RX index and error counters only.
     */
    s_tx_dma_len = 0u;
    s_tx_dma_active = false;
    s_rx_tail = 0u;

    s_tx_dma_errors = 0u;
    s_rx_bytes = 0u;
    s_rx_dma_blocks = 0u;
    s_rx_dma_errors = 0u;
    s_rx_overrun_errors = 0u;
    s_rx_framing_errors = 0u;
    s_rx_parity_errors = 0u;

    /* Keep UART3 TX/RX CPU interrupts disabled (DMA uses hardware IFS flags) */
    disableInterrupt(IRQ_UART3_TX);
    disableInterrupt(IRQ_UART3_RX);
    disableInterrupt(IRQ_UART3_FAULT);

    U3MODE = 0u;
    U3STA = 0u;

    /* 8N1, high-speed 4x baud clock (BRGH = 1) */
    U3MODEbits.BRGH = 1;
    U3MODEbits.PDSEL = 0b00u; /* 8-bit, no parity */
    U3MODEbits.STSEL = 0;     /* 1 stop bit */
    U3BRG = (uint32_t)UART3_BRG_VALUE;

    /* Trigger UART3 TX IRQ when TX FIFO has space; RX IRQ on every byte */
    U3STAbits.UTXISEL = 0b00u;
    U3STAbits.URXISEL = 0b00u;

    clearInterruptFlag(IRQ_UART3_TX);
    clearInterruptFlag(IRQ_UART3_RX);
    clearInterruptFlag(IRQ_UART3_FAULT);

    /* Fault ISR stays CPU-handled to clear OERR/FERR/PERR */
    setInterruptPriority(IRQ_UART3_FAULT, UART3_FAULT_IRQ_PRIORITY);
    setInterruptSubpriority(IRQ_UART3_FAULT, UART3_FAULT_IRQ_SUBPRIORITY);
    enableInterrupt(IRQ_UART3_FAULT);

    /* Enable DMA controller and configure Channel 0 (TX) & Channel 1 (RX) */
    DMACONbits.ON = 1;
    uart3TxDmaInit();
    uart3RxDmaInit();

    s_initialized = true;

    /*
     * TXB0102 (U1403) sequencing (issue #5): VCCA is +3.3V_USB (live whenever
     * USB is plugged in) and VCCB is +3.3V. Only enable UART3 and DMA0/DMA1
     * once POS3P3_PGOOD (RF8) is HIGH so we never back-power or hang at boot.
     */
    bool pgood = (POS3P3_PGOOD_PIN == HIGH);
    uart3SetBridgeState(pgood);

    LOG_INFO("UART3 initialized (%lu 8N1, U3BRG=%lu, DMA0=TX, DMA1=RX, TXB0102=%s)\r\n",
             (unsigned long)UART3_BAUD_RATE, (unsigned long)U3BRG,
             pgood ? "READY" : "WAITING FOR +3.3V PGOOD");
    LOG_REG("U3MODE", U3MODE);
    LOG_REG("U3STA", U3STA);
    LOG_REG("U3BRG", U3BRG);
    LOG_REG("DCH0CON", DCH0CON);
    LOG_REG("DCH1CON", DCH1CON);

    return true;
}

void uart3PollPowerSequencing(void) {
    if (!s_initialized) {
        return;
    }
    bool pgood = (POS3P3_PGOOD_PIN == HIGH);
    if (pgood != s_bridge_ready) {
        uart3SetBridgeState(pgood);
        if (pgood) {
            LOG_INFO("UART3 DMA bridge enabled (POS3P3_PGOOD HIGH)\r\n");
        }
    }
}

bool uart3IsBridgeReady(void) {
    return s_bridge_ready;
}

bool uart3WriteByte(uint8_t byte) {
    uint8_t saved_ie = getGlobalInterruptsState();
    disableGlobalInterrupts();

    uint32_t next_head = (s_tx_head + 1u) & UART3_TX_BUF_MASK;
    if (next_head == s_tx_tail) {
        s_tx_dropped_bytes++;
        setGlobalInterruptsState(saved_ie);
        return false;
    }

    s_tx_buf[s_tx_head] = byte;
    s_tx_head = next_head;
    s_tx_bytes++;

    /*
     * Bytes queued before uart3Initialize() / POS3P3_PGOOD stay in s_tx_buf
     * and flush automatically via DMA0 once the bridge becomes ready.
     */
    if (s_initialized && s_bridge_ready) {
        uart3KickTxDma();
    }

    setGlobalInterruptsState(saved_ie);
    return true;
}

uint32_t uart3WriteBuffer(const uint8_t *data, uint32_t len) {
    uint32_t written = 0u;
    if (data == NULL) {
        return 0u;
    }
    for (uint32_t i = 0u; i < len; i++) {
        if (!uart3WriteByte(data[i])) {
            break;
        }
        written++;
    }
    return written;
}

uint32_t uart3WriteString(const char *str) {
    uint32_t written = 0u;
    if (str == NULL) {
        return 0u;
    }
    while (*str != '\0') {
        if (!uart3WriteByte((uint8_t)(*str))) {
            break;
        }
        str++;
        written++;
    }
    return written;
}

bool uart3ReadByte(uint8_t *out_byte) {
    if ((out_byte == NULL) || !s_initialized) {
        return false;
    }

    uint32_t head = DCH1DPTR & UART3_RX_BUF_MASK;
    if (head == s_rx_tail) {
        return false;
    }

    *out_byte = s_rx_buf[s_rx_tail];
    s_rx_tail = (s_rx_tail + 1u) & UART3_RX_BUF_MASK;
    s_rx_bytes++;
    return true;
}

uint32_t uart3RxAvailable(void) {
    if (!s_initialized) {
        return 0u;
    }
    uint32_t head = DCH1DPTR & UART3_RX_BUF_MASK;
    return (head - s_rx_tail) & UART3_RX_BUF_MASK;
}

void uart3GetStats(uart3_stats_t *out_stats) {
    if (out_stats == NULL) {
        return;
    }

    uint8_t saved_ie = getGlobalInterruptsState();
    disableGlobalInterrupts();
    out_stats->tx_bytes = s_tx_bytes;
    out_stats->tx_dropped_bytes = s_tx_dropped_bytes;
    out_stats->tx_dma_errors = s_tx_dma_errors;
    out_stats->rx_bytes = s_rx_bytes;
    out_stats->rx_dma_blocks = s_rx_dma_blocks;
    out_stats->rx_dma_errors = s_rx_dma_errors;
    out_stats->rx_overrun_errors = s_rx_overrun_errors;
    out_stats->rx_framing_errors = s_rx_framing_errors;
    out_stats->rx_parity_errors = s_rx_parity_errors;
    out_stats->bridge_ready = s_bridge_ready;
    out_stats->tx_dma_active = s_tx_dma_active;
    setGlobalInterruptsState(saved_ie);
}

/*
 * XC32 standard output retarget hook: routes all printf() and core/debug_log.h
 * output through the non-blocking DMA0 TX ring buffer. Never blocks if USB is
 * unplugged or if the buffer fills up.
 */
void _mon_putc(char c) {
    (void)uart3WriteByte((uint8_t)c);
}

/* DMA0 ISR: UART3 TX chunk complete / error (no LOG_* / printf) */
void __ISR(_DMA0_VECTOR, IPL2SRS) uart3TxDmaISR(void) {
    uint32_t flags = DCH0INT;

    if ((flags & _DCH0INT_CHBCIF_MASK) != 0u) {
        s_tx_tail = (s_tx_tail + s_tx_dma_len) & UART3_TX_BUF_MASK;
        s_tx_dma_len = 0u;
        s_tx_dma_active = false;
        DCH0INTCLR = _DCH0INT_CHBCIF_MASK;
        uart3KickTxDma();
    }

    if ((flags & _DCH0INT_CHERIF_MASK) != 0u) {
        s_tx_dma_errors++;
        s_tx_dma_len = 0u;
        s_tx_dma_active = false;
        DCH0INTCLR = _DCH0INT_CHERIF_MASK;
    }

    clearInterruptFlag(IRQ_DMA0);
}

/* DMA1 ISR: UART3 RX circular buffer wrap / error (no LOG_* / printf) */
void __ISR(_DMA1_VECTOR, IPL3SRS) uart3RxDmaISR(void) {
    uint32_t flags = DCH1INT;

    if ((flags & _DCH1INT_CHBCIF_MASK) != 0u) {
        s_rx_dma_blocks++;
        DCH1INTCLR = _DCH1INT_CHBCIF_MASK;
    }

    if ((flags & _DCH1INT_CHERIF_MASK) != 0u) {
        s_rx_dma_errors++;
        DCH1INTCLR = _DCH1INT_CHERIF_MASK;
    }

    clearInterruptFlag(IRQ_DMA1);
}

/* UART3 Fault ISR: record and clear RX error flags (no LOG_* / printf) */
void __ISR(_UART3_FAULT_VECTOR, IPL3SRS) uart3FaultISR(void) {
    if (U3STAbits.OERR != 0u) {
        s_rx_overrun_errors++;
        U3STAbits.OERR = 0;
    }
    if (U3STAbits.FERR != 0u) {
        s_rx_framing_errors++;
        (void)U3RXREG;
    }
    if (U3STAbits.PERR != 0u) {
        s_rx_parity_errors++;
        (void)U3RXREG;
    }

    clearInterruptFlag(IRQ_UART3_FAULT);
}
