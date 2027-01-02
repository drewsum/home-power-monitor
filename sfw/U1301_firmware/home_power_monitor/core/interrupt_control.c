/*
 * File:   interrupt_control.c
 *
 * PIC32MZ2048EFM100 interrupt controller driver (issue #9).
 *
 * On PIC32MZ EF, IFS0..IFS6, IEC0..IEC6, and IPC0..IPC53 are uniformly spaced
 * at 0x10-byte strides (register, CLR, SET, INV), and each vector's number
 * matches its IFS/IEC bit index and IPC slot index. Using direct offset math
 * with atomic CLR/SET writes eliminates thousands of lines of switch tables
 * and avoids read-modify-write races.
 */

#include <xc.h>
#include <stdio.h>

#include "core/interrupt_control.h"
#include "core/debug_log.h"
#include "core/terminal_control.h"

/*
 * Unpadded descriptor strings indexed directly by vector number.
 * Reserved vectors remain NULL, and printInterruptStatus() formats alignment
 * with printf("%-22s", ...) instead of storing trailing spaces in flash.
 */
static const char * const interrupt_source_names[INTERRUPT_SOURCE_COUNT] = {
    [_CORE_TIMER_VECTOR]             = "CORE_TIMER",
    [_CORE_SOFTWARE_0_VECTOR]        = "CORE_SOFTWARE_0",
    [_CORE_SOFTWARE_1_VECTOR]        = "CORE_SOFTWARE_1",
    [_EXTERNAL_0_VECTOR]             = "EXTERNAL_0",
    [_TIMER_1_VECTOR]                = "TIMER_1",
    [_INPUT_CAPTURE_1_ERROR_VECTOR]  = "INPUT_CAPTURE_1_ERROR",
    [_INPUT_CAPTURE_1_VECTOR]        = "INPUT_CAPTURE_1",
    [_OUTPUT_COMPARE_1_VECTOR]       = "OUTPUT_COMPARE_1",
    [_EXTERNAL_1_VECTOR]             = "EXTERNAL_1",
    [_TIMER_2_VECTOR]                = "TIMER_2",
    [_INPUT_CAPTURE_2_ERROR_VECTOR]  = "INPUT_CAPTURE_2_ERROR",
    [_INPUT_CAPTURE_2_VECTOR]        = "INPUT_CAPTURE_2",
    [_OUTPUT_COMPARE_2_VECTOR]       = "OUTPUT_COMPARE_2",
    [_EXTERNAL_2_VECTOR]             = "EXTERNAL_2",
    [_TIMER_3_VECTOR]                = "TIMER_3",
    [_INPUT_CAPTURE_3_ERROR_VECTOR]  = "INPUT_CAPTURE_3_ERROR",
    [_INPUT_CAPTURE_3_VECTOR]        = "INPUT_CAPTURE_3",
    [_OUTPUT_COMPARE_3_VECTOR]       = "OUTPUT_COMPARE_3",
    [_EXTERNAL_3_VECTOR]             = "EXTERNAL_3",
    [_TIMER_4_VECTOR]                = "TIMER_4",
    [_INPUT_CAPTURE_4_ERROR_VECTOR]  = "INPUT_CAPTURE_4_ERROR",
    [_INPUT_CAPTURE_4_VECTOR]        = "INPUT_CAPTURE_4",
    [_OUTPUT_COMPARE_4_VECTOR]       = "OUTPUT_COMPARE_4",
    [_EXTERNAL_4_VECTOR]             = "EXTERNAL_4",
    [_TIMER_5_VECTOR]                = "TIMER_5",
    [_INPUT_CAPTURE_5_ERROR_VECTOR]  = "INPUT_CAPTURE_5_ERROR",
    [_INPUT_CAPTURE_5_VECTOR]        = "INPUT_CAPTURE_5",
    [_OUTPUT_COMPARE_5_VECTOR]       = "OUTPUT_COMPARE_5",
    [_TIMER_6_VECTOR]                = "TIMER_6",
    [_INPUT_CAPTURE_6_ERROR_VECTOR]  = "INPUT_CAPTURE_6_ERROR",
    [_INPUT_CAPTURE_6_VECTOR]        = "INPUT_CAPTURE_6",
    [_OUTPUT_COMPARE_6_VECTOR]       = "OUTPUT_COMPARE_6",
    [_TIMER_7_VECTOR]                = "TIMER_7",
    [_INPUT_CAPTURE_7_ERROR_VECTOR]  = "INPUT_CAPTURE_7_ERROR",
    [_INPUT_CAPTURE_7_VECTOR]        = "INPUT_CAPTURE_7",
    [_OUTPUT_COMPARE_7_VECTOR]       = "OUTPUT_COMPARE_7",
    [_TIMER_8_VECTOR]                = "TIMER_8",
    [_INPUT_CAPTURE_8_ERROR_VECTOR]  = "INPUT_CAPTURE_8_ERROR",
    [_INPUT_CAPTURE_8_VECTOR]        = "INPUT_CAPTURE_8",
    [_OUTPUT_COMPARE_8_VECTOR]       = "OUTPUT_COMPARE_8",
    [_TIMER_9_VECTOR]                = "TIMER_9",
    [_INPUT_CAPTURE_9_ERROR_VECTOR]  = "INPUT_CAPTURE_9_ERROR",
    [_INPUT_CAPTURE_9_VECTOR]        = "INPUT_CAPTURE_9",
    [_OUTPUT_COMPARE_9_VECTOR]       = "OUTPUT_COMPARE_9",
    [_ADC_VECTOR]                    = "ADC",
    [_ADC_FIFO_VECTOR]               = "ADC_FIFO",
    [_ADC_DC1_VECTOR]                = "ADC_DC1",
    [_ADC_DC2_VECTOR]                = "ADC_DC2",
    [_ADC_DC3_VECTOR]                = "ADC_DC3",
    [_ADC_DC4_VECTOR]                = "ADC_DC4",
    [_ADC_DC5_VECTOR]                = "ADC_DC5",
    [_ADC_DC6_VECTOR]                = "ADC_DC6",
    [_ADC_DF1_VECTOR]                = "ADC_DF1",
    [_ADC_DF2_VECTOR]                = "ADC_DF2",
    [_ADC_DF3_VECTOR]                = "ADC_DF3",
    [_ADC_DF4_VECTOR]                = "ADC_DF4",
    [_ADC_DF5_VECTOR]                = "ADC_DF5",
    [_ADC_DF6_VECTOR]                = "ADC_DF6",
    [_ADC_FAULT_VECTOR]              = "ADC_FAULT",
    [_ADC_DATA0_VECTOR]              = "ADC_DATA0",
    [_ADC_DATA1_VECTOR]              = "ADC_DATA1",
    [_ADC_DATA2_VECTOR]              = "ADC_DATA2",
    [_ADC_DATA3_VECTOR]              = "ADC_DATA3",
    [_ADC_DATA4_VECTOR]              = "ADC_DATA4",
    [_ADC_DATA5_VECTOR]              = "ADC_DATA5",
    [_ADC_DATA6_VECTOR]              = "ADC_DATA6",
    [_ADC_DATA7_VECTOR]              = "ADC_DATA7",
    [_ADC_DATA8_VECTOR]              = "ADC_DATA8",
    [_ADC_DATA9_VECTOR]              = "ADC_DATA9",
    [_ADC_DATA10_VECTOR]             = "ADC_DATA10",
    [_ADC_DATA11_VECTOR]             = "ADC_DATA11",
    [_ADC_DATA12_VECTOR]             = "ADC_DATA12",
    [_ADC_DATA13_VECTOR]             = "ADC_DATA13",
    [_ADC_DATA14_VECTOR]             = "ADC_DATA14",
    [_ADC_DATA15_VECTOR]             = "ADC_DATA15",
    [_ADC_DATA16_VECTOR]             = "ADC_DATA16",
    [_ADC_DATA17_VECTOR]             = "ADC_DATA17",
    [_ADC_DATA18_VECTOR]             = "ADC_DATA18",
    [_ADC_DATA19_VECTOR]             = "ADC_DATA19",
    [_ADC_DATA20_VECTOR]             = "ADC_DATA20",
    [_ADC_DATA21_VECTOR]             = "ADC_DATA21",
    [_ADC_DATA22_VECTOR]             = "ADC_DATA22",
    [_ADC_DATA23_VECTOR]             = "ADC_DATA23",
    [_ADC_DATA24_VECTOR]             = "ADC_DATA24",
    [_ADC_DATA25_VECTOR]             = "ADC_DATA25",
    [_ADC_DATA26_VECTOR]             = "ADC_DATA26",
    [_ADC_DATA27_VECTOR]             = "ADC_DATA27",
    [_ADC_DATA28_VECTOR]             = "ADC_DATA28",
    [_ADC_DATA29_VECTOR]             = "ADC_DATA29",
    [_ADC_DATA30_VECTOR]             = "ADC_DATA30",
    [_ADC_DATA31_VECTOR]             = "ADC_DATA31",
    [_ADC_DATA32_VECTOR]             = "ADC_DATA32",
    [_ADC_DATA33_VECTOR]             = "ADC_DATA33",
    [_ADC_DATA34_VECTOR]             = "ADC_DATA34",
    [_ADC_DATA35_VECTOR]             = "ADC_DATA35",
    [_ADC_DATA36_VECTOR]             = "ADC_DATA36",
    [_ADC_DATA37_VECTOR]             = "ADC_DATA37",
    [_ADC_DATA38_VECTOR]             = "ADC_DATA38",
    [_ADC_DATA39_VECTOR]             = "ADC_DATA39",
    [_ADC_DATA40_VECTOR]             = "ADC_DATA40",
    [_ADC_DATA41_VECTOR]             = "ADC_DATA41",
    [_ADC_DATA42_VECTOR]             = "ADC_DATA42",
    [_ADC_DATA43_VECTOR]             = "ADC_DATA43",
    [_ADC_DATA44_VECTOR]             = "ADC_DATA44",
    [_CORE_PERF_COUNT_VECTOR]        = "CORE_PERF_COUNT",
    [_CORE_FAST_DEBUG_CHAN_VECTOR]   = "CORE_FAST_DEBUG_CHAN",
    [_SYSTEM_BUS_PROTECTION_VECTOR]  = "SYSTEM_BUS_PROTECTION",
    [_CRYPTO_VECTOR]                 = "CRYPTO",
    [_SPI1_FAULT_VECTOR]             = "SPI1_FAULT",
    [_SPI1_RX_VECTOR]                = "SPI1_RX",
    [_SPI1_TX_VECTOR]                = "SPI1_TX",
    [_UART1_FAULT_VECTOR]            = "UART1_FAULT",
    [_UART1_RX_VECTOR]               = "UART1_RX",
    [_UART1_TX_VECTOR]               = "UART1_TX",
    [_I2C1_BUS_VECTOR]               = "I2C1_BUS",
    [_I2C1_SLAVE_VECTOR]             = "I2C1_SLAVE",
    [_I2C1_MASTER_VECTOR]            = "I2C1_MASTER",
    [_CHANGE_NOTICE_A_VECTOR]        = "CHANGE_NOTICE_A",
    [_CHANGE_NOTICE_B_VECTOR]        = "CHANGE_NOTICE_B",
    [_CHANGE_NOTICE_C_VECTOR]        = "CHANGE_NOTICE_C",
    [_CHANGE_NOTICE_D_VECTOR]        = "CHANGE_NOTICE_D",
    [_CHANGE_NOTICE_E_VECTOR]        = "CHANGE_NOTICE_E",
    [_CHANGE_NOTICE_F_VECTOR]        = "CHANGE_NOTICE_F",
    [_CHANGE_NOTICE_G_VECTOR]        = "CHANGE_NOTICE_G",
    [_PMP_VECTOR]                    = "PMP",
    [_PMP_ERROR_VECTOR]              = "PMP_ERROR",
    [_COMPARATOR_1_VECTOR]           = "COMPARATOR_1",
    [_COMPARATOR_2_VECTOR]           = "COMPARATOR_2",
    [_USB_VECTOR]                    = "USB",
    [_USB_DMA_VECTOR]                = "USB_DMA",
    [_DMA0_VECTOR]                   = "DMA0",
    [_DMA1_VECTOR]                   = "DMA1",
    [_DMA2_VECTOR]                   = "DMA2",
    [_DMA3_VECTOR]                   = "DMA3",
    [_DMA4_VECTOR]                   = "DMA4",
    [_DMA5_VECTOR]                   = "DMA5",
    [_DMA6_VECTOR]                   = "DMA6",
    [_DMA7_VECTOR]                   = "DMA7",
    [_SPI2_FAULT_VECTOR]             = "SPI2_FAULT",
    [_SPI2_RX_VECTOR]                = "SPI2_RX",
    [_SPI2_TX_VECTOR]                = "SPI2_TX",
    [_UART2_FAULT_VECTOR]            = "UART2_FAULT",
    [_UART2_RX_VECTOR]               = "UART2_RX",
    [_UART2_TX_VECTOR]               = "UART2_TX",
    [_I2C2_BUS_VECTOR]               = "I2C2_BUS",
    [_I2C2_SLAVE_VECTOR]             = "I2C2_SLAVE",
    [_I2C2_MASTER_VECTOR]            = "I2C2_MASTER",
    [_CAN1_VECTOR]                   = "CAN1",
    [_CAN2_VECTOR]                   = "CAN2",
    [_ETHERNET_VECTOR]               = "ETHERNET",
    [_SPI3_FAULT_VECTOR]             = "SPI3_FAULT",
    [_SPI3_RX_VECTOR]                = "SPI3_RX",
    [_SPI3_TX_VECTOR]                = "SPI3_TX",
    [_UART3_FAULT_VECTOR]            = "UART3_FAULT",
    [_UART3_RX_VECTOR]               = "UART3_RX",
    [_UART3_TX_VECTOR]               = "UART3_TX",
    [_I2C3_BUS_VECTOR]               = "I2C3_BUS",
    [_I2C3_SLAVE_VECTOR]             = "I2C3_SLAVE",
    [_I2C3_MASTER_VECTOR]            = "I2C3_MASTER",
    [_SPI4_FAULT_VECTOR]             = "SPI4_FAULT",
    [_SPI4_RX_VECTOR]                = "SPI4_RX",
    [_SPI4_TX_VECTOR]                = "SPI4_TX",
    [_RTCC_VECTOR]                   = "RTCC",
    [_FLASH_CONTROL_VECTOR]          = "FLASH_CONTROL",
    [_PREFETCH_VECTOR]               = "PREFETCH",
    [_SQI1_VECTOR]                   = "SQI1",
    [_UART4_FAULT_VECTOR]            = "UART4_FAULT",
    [_UART4_RX_VECTOR]               = "UART4_RX",
    [_UART4_TX_VECTOR]               = "UART4_TX",
    [_I2C4_BUS_VECTOR]               = "I2C4_BUS",
    [_I2C4_SLAVE_VECTOR]             = "I2C4_SLAVE",
    [_I2C4_MASTER_VECTOR]            = "I2C4_MASTER",
    [_SPI5_FAULT_VECTOR]             = "SPI5_FAULT",
    [_SPI5_RX_VECTOR]                = "SPI5_RX",
    [_SPI5_TX_VECTOR]                = "SPI5_TX",
    [_UART5_FAULT_VECTOR]            = "UART5_FAULT",
    [_UART5_RX_VECTOR]               = "UART5_RX",
    [_UART5_TX_VECTOR]               = "UART5_TX",
    [_I2C5_BUS_VECTOR]               = "I2C5_BUS",
    [_I2C5_SLAVE_VECTOR]             = "I2C5_SLAVE",
    [_I2C5_MASTER_VECTOR]            = "I2C5_MASTER",
    [_SPI6_FAULT_VECTOR]             = "SPI6_FAULT",
    [_SPI6_RX_VECTOR]                = "SPI6_RX",
    [_SPI6_TX_VECTOR]                = "SPI6_TX",
    [_UART6_FAULT_VECTOR]            = "UART6_FAULT",
    [_UART6_RX_VECTOR]               = "UART6_RX",
    [_UART6_TX_VECTOR]               = "UART6_TX",
    [_ADC_EOS_VECTOR]                = "ADC_EOS",
    [_ADC_ARDY_VECTOR]               = "ADC_ARDY",
    [_ADC_URDY_VECTOR]               = "ADC_URDY",
    [_ADC_EARLY_VECTOR]              = "ADC_EARLY",
    [_ADC0_EARLY_VECTOR]             = "ADC0_EARLY",
    [_ADC1_EARLY_VECTOR]             = "ADC1_EARLY",
    [_ADC2_EARLY_VECTOR]             = "ADC2_EARLY",
    [_ADC3_EARLY_VECTOR]             = "ADC3_EARLY",
    [_ADC4_EARLY_VECTOR]             = "ADC4_EARLY",
    [_ADC7_EARLY_VECTOR]             = "ADC7_EARLY",
    [_ADC0_WARM_VECTOR]              = "ADC0_WARM",
    [_ADC1_WARM_VECTOR]              = "ADC1_WARM",
    [_ADC2_WARM_VECTOR]              = "ADC2_WARM",
    [_ADC3_WARM_VECTOR]              = "ADC3_WARM",
    [_ADC4_WARM_VECTOR]              = "ADC4_WARM",
    [_ADC7_WARM_VECTOR]              = "ADC7_WARM"
};

static inline bool isValidInterruptSource(interrupt_source_t source) {
    uint32_t idx = (uint32_t)source;
    return (idx <= INTERRUPT_SOURCE_MAX) && (interrupt_source_names[idx] != NULL);
}

bool interruptControllerInitialize(void) {
    LOG_VERBOSE("interruptControllerInitialize: start\r\n");

    // Enable multi-vector interrupt mode
    INTCONbits.MVEC = 1;

    // Assign shadow register sets 1..7 to interrupt priority levels 1..7
    PRISS = 0x76543210u;

    LOG_REG("INTCON", INTCON);
    LOG_REG("PRISS", PRISS);
    LOG_REG("INTSTAT", INTSTAT);
    LOG_REG("IEC0", IEC0);
    LOG_REG("IEC1", IEC1);
    LOG_REG("IEC2", IEC2);
    LOG_REG("IEC3", IEC3);
    LOG_REG("IEC4", IEC4);
    LOG_REG("IEC5", IEC5);
    LOG_REG("IEC6", IEC6);

    bool ok = (INTCONbits.MVEC == 1u) && (PRISS == 0x76543210u);
    if (ok) {
        LOG_INFO("Interrupt controller initialized: MVEC=1, PRISS=0x%08lX (global=%u)\r\n",
                 (unsigned long)PRISS, (unsigned)getGlobalInterruptsState());
    } else {
        LOG_ERROR("Interrupt controller init mismatch: INTCON=0x%08lX, PRISS=0x%08lX\r\n",
                  (unsigned long)INTCON, (unsigned long)PRISS);
    }
    return ok;
}

void enableGlobalInterrupts(void) {
    __builtin_enable_interrupts();
}

void disableGlobalInterrupts(void) {
    __builtin_disable_interrupts();
}

uint8_t getGlobalInterruptsState(void) {
    return (uint8_t)__builtin_get_isr_state();
}

void setGlobalInterruptsState(uint8_t state) {
    __builtin_set_isr_state(state);
}

void setInterruptEnable(interrupt_source_t source, bool enabled) {
    if (!isValidInterruptSource(source)) {
        return;
    }
    uint32_t idx = (uint32_t)source;
    volatile uint32_t *reg = &IEC0 + ((idx >> 5u) * 4u);
    uint32_t mask = 1u << (idx & 31u);
    /* Offset +1 = CLR, +2 = SET (atomic, no RMW race) */
    reg[enabled ? 2u : 1u] = mask;
}

bool getInterruptEnable(interrupt_source_t source) {
    if (!isValidInterruptSource(source)) {
        return false;
    }
    uint32_t idx = (uint32_t)source;
    volatile const uint32_t *reg = &IEC0 + ((idx >> 5u) * 4u);
    return ((*reg >> (idx & 31u)) & 1u) != 0u;
}

void enableInterrupt(interrupt_source_t source) {
    setInterruptEnable(source, true);
}

void disableInterrupt(interrupt_source_t source) {
    setInterruptEnable(source, false);
}

void setInterruptFlag(interrupt_source_t source, bool pending) {
    if (!isValidInterruptSource(source)) {
        return;
    }
    uint32_t idx = (uint32_t)source;
    volatile uint32_t *reg = &IFS0 + ((idx >> 5u) * 4u);
    uint32_t mask = 1u << (idx & 31u);
    /* Offset +1 = CLR, +2 = SET (atomic, no RMW race) */
    reg[pending ? 2u : 1u] = mask;
}

bool getInterruptFlag(interrupt_source_t source) {
    if (!isValidInterruptSource(source)) {
        return false;
    }
    uint32_t idx = (uint32_t)source;
    volatile const uint32_t *reg = &IFS0 + ((idx >> 5u) * 4u);
    return ((*reg >> (idx & 31u)) & 1u) != 0u;
}

void clearInterruptFlag(interrupt_source_t source) {
    setInterruptFlag(source, false);
}

void setInterruptPriority(interrupt_source_t source, uint8_t priority) {
    if (!isValidInterruptSource(source)) {
        return;
    }
    uint32_t idx = (uint32_t)source;
    uint32_t shift = ((idx & 3u) << 3u) + 2u;
    volatile uint32_t *ipc = &IPC0 + ((idx >> 2u) * 4u);
    /* Offset +1 = CLR, +2 = SET */
    ipc[1] = (INTERRUPT_PRIORITY_MAX << shift);
    ipc[2] = ((uint32_t)(priority & INTERRUPT_PRIORITY_MAX) << shift);
}

uint8_t getInterruptPriority(interrupt_source_t source) {
    if (!isValidInterruptSource(source)) {
        return 0u;
    }
    uint32_t idx = (uint32_t)source;
    uint32_t shift = ((idx & 3u) << 3u) + 2u;
    volatile const uint32_t *ipc = &IPC0 + ((idx >> 2u) * 4u);
    return (uint8_t)((*ipc >> shift) & INTERRUPT_PRIORITY_MAX);
}

void setInterruptSubpriority(interrupt_source_t source, uint8_t subpriority) {
    if (!isValidInterruptSource(source)) {
        return;
    }
    uint32_t idx = (uint32_t)source;
    uint32_t shift = (idx & 3u) << 3u;
    volatile uint32_t *ipc = &IPC0 + ((idx >> 2u) * 4u);
    /* Offset +1 = CLR, +2 = SET */
    ipc[1] = (INTERRUPT_SUBPRIO_MAX << shift);
    ipc[2] = ((uint32_t)(subpriority & INTERRUPT_SUBPRIO_MAX) << shift);
}

uint8_t getInterruptSubpriority(interrupt_source_t source) {
    if (!isValidInterruptSource(source)) {
        return 0u;
    }
    uint32_t idx = (uint32_t)source;
    uint32_t shift = (idx & 3u) << 3u;
    volatile const uint32_t *ipc = &IPC0 + ((idx >> 2u) * 4u);
    return (uint8_t)((*ipc >> shift) & INTERRUPT_SUBPRIO_MAX);
}

const char *getInterruptNameString(interrupt_source_t source) {
    uint32_t idx = (uint32_t)source;
    if (idx > INTERRUPT_SOURCE_MAX) {
        return NULL;
    }
    return interrupt_source_names[idx];
}

void printInterruptStatus(void) {
    LOG_INFO("Interrupt Controller Status:\r\n");

    LOG_REG("INTCON", INTCON);
    LOG_REG("PRISS", PRISS);
    LOG_REG("INTSTAT", INTSTAT);
    LOG_REG("IFS0", IFS0);
    LOG_REG("IFS1", IFS1);
    LOG_REG("IFS2", IFS2);
    LOG_REG("IFS3", IFS3);
    LOG_REG("IFS4", IFS4);
    LOG_REG("IFS5", IFS5);
    LOG_REG("IFS6", IFS6);
    LOG_REG("IEC0", IEC0);
    LOG_REG("IEC1", IEC1);
    LOG_REG("IEC2", IEC2);
    LOG_REG("IEC3", IEC3);
    LOG_REG("IEC4", IEC4);
    LOG_REG("IEC5", IEC5);
    LOG_REG("IEC6", IEC6);

    bool global_en = (getGlobalInterruptsState() != 0u);
    terminalTextAttributes(global_en ? GREEN_COLOR : RED_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    Global Interrupt Enable: %s\r\n", global_en ? "Enabled" : "Disabled");

    terminalTextAttributes(INTCONbits.MVEC ? GREEN_COLOR : RED_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    Vector Mode: %s\r\n", INTCONbits.MVEC ? "Multi-Vector" : "Single-Vector");

    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    PRISS (Shadow Sets): 0x%08lX\r\n", (unsigned long)PRISS);
    printf("    Last Serviced Priority (SRIPL): %u\r\n", (unsigned)INTSTATbits.SRIPL);
    printf("    Last Serviced Vector (SIRQ): %u\r\n", (unsigned)INTSTATbits.SIRQ);

    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, REVERSE_FONT);
    printf("\r\nVec  Name                   EN  IPL ISL IRQ\r\n");
    terminalTextAttributesReset();

    uint32_t row = 0u;
    uint32_t i;
    for (i = 0u; i <= INTERRUPT_SOURCE_MAX; i++) {
        const char *name = interrupt_source_names[i];
        if (name == NULL) {
            continue;
        }
        bool en = getInterruptEnable((interrupt_source_t)i);
        uint8_t ipl = getInterruptPriority((interrupt_source_t)i);
        uint8_t isl = getInterruptSubpriority((interrupt_source_t)i);
        bool flag = getInterruptFlag((interrupt_source_t)i);

        const char *fg = (en || ipl > 0u) ? GREEN_COLOR : RED_COLOR;
        const char *attr = ((row & 1u) == 0u) ? NORMAL_FONT : REVERSE_FONT;
        terminalTextAttributes(fg, BLACK_COLOR, attr);
        printf("%03lu  %-22s %c   %u   %u   %c\r\n",
               (unsigned long)i, name, en ? 'T' : 'F',
               (unsigned)ipl, (unsigned)isl, flag ? 'T' : 'F');
        row++;
    }

    terminalTextAttributesReset();
}
