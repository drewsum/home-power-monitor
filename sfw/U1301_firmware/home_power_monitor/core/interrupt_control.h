/*
 * File:   interrupt_control.h
 *
 * PIC32MZ2048EFM100 interrupt controller interface (issue #9).
 * Replaces Thermal_Camera's 7,259-line switch-based 32mzda_interrupt_control.c
 * with direct O(1) memory-mapped IFSx/IECx/IPCx register indexing using atomic
 * CLR/SET registers, and covers all 203 defined interrupt vectors (0..213) on
 * PIC32MZ2048EFM100.
 */

#ifndef _INTERRUPT_CONTROL_H
#define _INTERRUPT_CONTROL_H

#include <xc.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/attribs.h>

#define INTERRUPT_SOURCE_MAX    (213u)
#define INTERRUPT_SOURCE_COUNT  (INTERRUPT_SOURCE_MAX + 1u)
#define INTERRUPT_PRIORITY_MAX  (7u)
#define INTERRUPT_SUBPRIO_MAX   (3u)

#define INTERRUPT_IFS_REG_COUNT (7u)   /* IFS0..IFS6 */
#define INTERRUPT_IEC_REG_COUNT (7u)   /* IEC0..IEC6 */
#define INTERRUPT_IPC_REG_COUNT (54u)  /* IPC0..IPC53 */

/*
 * All interrupt sources implemented on PIC32MZ2048EFM100 (verified against
 * PIC32MZ-EF_DFP 1.4.168 p32mz2048efm100.h). Values are bound directly to
 * DFP _*_VECTOR macros so vector numbers, IFS/IEC bits, and IPC slots cannot
 * drift out of sync.
 */
typedef enum {
    IRQ_CORE_TIMER              = _CORE_TIMER_VECTOR,             /* 0 */
    IRQ_CORE_SOFTWARE_0         = _CORE_SOFTWARE_0_VECTOR,        /* 1 */
    IRQ_CORE_SOFTWARE_1         = _CORE_SOFTWARE_1_VECTOR,        /* 2 */
    IRQ_EXTERNAL_0              = _EXTERNAL_0_VECTOR,             /* 3 */
    IRQ_TIMER_1                 = _TIMER_1_VECTOR,                /* 4 */
    IRQ_INPUT_CAPTURE_1_ERROR   = _INPUT_CAPTURE_1_ERROR_VECTOR,  /* 5 */
    IRQ_INPUT_CAPTURE_1         = _INPUT_CAPTURE_1_VECTOR,        /* 6 */
    IRQ_OUTPUT_COMPARE_1        = _OUTPUT_COMPARE_1_VECTOR,       /* 7 */
    IRQ_EXTERNAL_1              = _EXTERNAL_1_VECTOR,             /* 8 */
    IRQ_TIMER_2                 = _TIMER_2_VECTOR,                /* 9 */
    IRQ_INPUT_CAPTURE_2_ERROR   = _INPUT_CAPTURE_2_ERROR_VECTOR,  /* 10 */
    IRQ_INPUT_CAPTURE_2         = _INPUT_CAPTURE_2_VECTOR,        /* 11 */
    IRQ_OUTPUT_COMPARE_2        = _OUTPUT_COMPARE_2_VECTOR,       /* 12 */
    IRQ_EXTERNAL_2              = _EXTERNAL_2_VECTOR,             /* 13 */
    IRQ_TIMER_3                 = _TIMER_3_VECTOR,                /* 14 */
    IRQ_INPUT_CAPTURE_3_ERROR   = _INPUT_CAPTURE_3_ERROR_VECTOR,  /* 15 */
    IRQ_INPUT_CAPTURE_3         = _INPUT_CAPTURE_3_VECTOR,        /* 16 */
    IRQ_OUTPUT_COMPARE_3        = _OUTPUT_COMPARE_3_VECTOR,       /* 17 */
    IRQ_EXTERNAL_3              = _EXTERNAL_3_VECTOR,             /* 18 */
    IRQ_TIMER_4                 = _TIMER_4_VECTOR,                /* 19 */
    IRQ_INPUT_CAPTURE_4_ERROR   = _INPUT_CAPTURE_4_ERROR_VECTOR,  /* 20 */
    IRQ_INPUT_CAPTURE_4         = _INPUT_CAPTURE_4_VECTOR,        /* 21 */
    IRQ_OUTPUT_COMPARE_4        = _OUTPUT_COMPARE_4_VECTOR,       /* 22 */
    IRQ_EXTERNAL_4              = _EXTERNAL_4_VECTOR,             /* 23 */
    IRQ_TIMER_5                 = _TIMER_5_VECTOR,                /* 24 */
    IRQ_INPUT_CAPTURE_5_ERROR   = _INPUT_CAPTURE_5_ERROR_VECTOR,  /* 25 */
    IRQ_INPUT_CAPTURE_5         = _INPUT_CAPTURE_5_VECTOR,        /* 26 */
    IRQ_OUTPUT_COMPARE_5        = _OUTPUT_COMPARE_5_VECTOR,       /* 27 */
    IRQ_TIMER_6                 = _TIMER_6_VECTOR,                /* 28 */
    IRQ_INPUT_CAPTURE_6_ERROR   = _INPUT_CAPTURE_6_ERROR_VECTOR,  /* 29 */
    IRQ_INPUT_CAPTURE_6         = _INPUT_CAPTURE_6_VECTOR,        /* 30 */
    IRQ_OUTPUT_COMPARE_6        = _OUTPUT_COMPARE_6_VECTOR,       /* 31 */
    IRQ_TIMER_7                 = _TIMER_7_VECTOR,                /* 32 */
    IRQ_INPUT_CAPTURE_7_ERROR   = _INPUT_CAPTURE_7_ERROR_VECTOR,  /* 33 */
    IRQ_INPUT_CAPTURE_7         = _INPUT_CAPTURE_7_VECTOR,        /* 34 */
    IRQ_OUTPUT_COMPARE_7        = _OUTPUT_COMPARE_7_VECTOR,       /* 35 */
    IRQ_TIMER_8                 = _TIMER_8_VECTOR,                /* 36 */
    IRQ_INPUT_CAPTURE_8_ERROR   = _INPUT_CAPTURE_8_ERROR_VECTOR,  /* 37 */
    IRQ_INPUT_CAPTURE_8         = _INPUT_CAPTURE_8_VECTOR,        /* 38 */
    IRQ_OUTPUT_COMPARE_8        = _OUTPUT_COMPARE_8_VECTOR,       /* 39 */
    IRQ_TIMER_9                 = _TIMER_9_VECTOR,                /* 40 */
    IRQ_INPUT_CAPTURE_9_ERROR   = _INPUT_CAPTURE_9_ERROR_VECTOR,  /* 41 */
    IRQ_INPUT_CAPTURE_9         = _INPUT_CAPTURE_9_VECTOR,        /* 42 */
    IRQ_OUTPUT_COMPARE_9        = _OUTPUT_COMPARE_9_VECTOR,       /* 43 */
    IRQ_ADC                     = _ADC_VECTOR,                    /* 44 */
    IRQ_ADC_FIFO                = _ADC_FIFO_VECTOR,               /* 45 */
    IRQ_ADC_DC1                 = _ADC_DC1_VECTOR,                /* 46 */
    IRQ_ADC_DC2                 = _ADC_DC2_VECTOR,                /* 47 */
    IRQ_ADC_DC3                 = _ADC_DC3_VECTOR,                /* 48 */
    IRQ_ADC_DC4                 = _ADC_DC4_VECTOR,                /* 49 */
    IRQ_ADC_DC5                 = _ADC_DC5_VECTOR,                /* 50 */
    IRQ_ADC_DC6                 = _ADC_DC6_VECTOR,                /* 51 */
    IRQ_ADC_DF1                 = _ADC_DF1_VECTOR,                /* 52 */
    IRQ_ADC_DF2                 = _ADC_DF2_VECTOR,                /* 53 */
    IRQ_ADC_DF3                 = _ADC_DF3_VECTOR,                /* 54 */
    IRQ_ADC_DF4                 = _ADC_DF4_VECTOR,                /* 55 */
    IRQ_ADC_DF5                 = _ADC_DF5_VECTOR,                /* 56 */
    IRQ_ADC_DF6                 = _ADC_DF6_VECTOR,                /* 57 */
    IRQ_ADC_FAULT               = _ADC_FAULT_VECTOR,              /* 58 */
    IRQ_ADC_DATA0               = _ADC_DATA0_VECTOR,              /* 59 */
    IRQ_ADC_DATA1               = _ADC_DATA1_VECTOR,              /* 60 */
    IRQ_ADC_DATA2               = _ADC_DATA2_VECTOR,              /* 61 */
    IRQ_ADC_DATA3               = _ADC_DATA3_VECTOR,              /* 62 */
    IRQ_ADC_DATA4               = _ADC_DATA4_VECTOR,              /* 63 */
    IRQ_ADC_DATA5               = _ADC_DATA5_VECTOR,              /* 64 */
    IRQ_ADC_DATA6               = _ADC_DATA6_VECTOR,              /* 65 */
    IRQ_ADC_DATA7               = _ADC_DATA7_VECTOR,              /* 66 */
    IRQ_ADC_DATA8               = _ADC_DATA8_VECTOR,              /* 67 */
    IRQ_ADC_DATA9               = _ADC_DATA9_VECTOR,              /* 68 */
    IRQ_ADC_DATA10              = _ADC_DATA10_VECTOR,             /* 69 */
    IRQ_ADC_DATA11              = _ADC_DATA11_VECTOR,             /* 70 */
    IRQ_ADC_DATA12              = _ADC_DATA12_VECTOR,             /* 71 */
    IRQ_ADC_DATA13              = _ADC_DATA13_VECTOR,             /* 72 */
    IRQ_ADC_DATA14              = _ADC_DATA14_VECTOR,             /* 73 */
    IRQ_ADC_DATA15              = _ADC_DATA15_VECTOR,             /* 74 */
    IRQ_ADC_DATA16              = _ADC_DATA16_VECTOR,             /* 75 */
    IRQ_ADC_DATA17              = _ADC_DATA17_VECTOR,             /* 76 */
    IRQ_ADC_DATA18              = _ADC_DATA18_VECTOR,             /* 77 */
    IRQ_ADC_DATA19              = _ADC_DATA19_VECTOR,             /* 78 */
    IRQ_ADC_DATA20              = _ADC_DATA20_VECTOR,             /* 79 */
    IRQ_ADC_DATA21              = _ADC_DATA21_VECTOR,             /* 80 */
    IRQ_ADC_DATA22              = _ADC_DATA22_VECTOR,             /* 81 */
    IRQ_ADC_DATA23              = _ADC_DATA23_VECTOR,             /* 82 */
    IRQ_ADC_DATA24              = _ADC_DATA24_VECTOR,             /* 83 */
    IRQ_ADC_DATA25              = _ADC_DATA25_VECTOR,             /* 84 */
    IRQ_ADC_DATA26              = _ADC_DATA26_VECTOR,             /* 85 */
    IRQ_ADC_DATA27              = _ADC_DATA27_VECTOR,             /* 86 */
    IRQ_ADC_DATA28              = _ADC_DATA28_VECTOR,             /* 87 */
    IRQ_ADC_DATA29              = _ADC_DATA29_VECTOR,             /* 88 */
    IRQ_ADC_DATA30              = _ADC_DATA30_VECTOR,             /* 89 */
    IRQ_ADC_DATA31              = _ADC_DATA31_VECTOR,             /* 90 */
    IRQ_ADC_DATA32              = _ADC_DATA32_VECTOR,             /* 91 */
    IRQ_ADC_DATA33              = _ADC_DATA33_VECTOR,             /* 92 */
    IRQ_ADC_DATA34              = _ADC_DATA34_VECTOR,             /* 93 */
    IRQ_ADC_DATA35              = _ADC_DATA35_VECTOR,             /* 94 */
    IRQ_ADC_DATA36              = _ADC_DATA36_VECTOR,             /* 95 */
    IRQ_ADC_DATA37              = _ADC_DATA37_VECTOR,             /* 96 */
    IRQ_ADC_DATA38              = _ADC_DATA38_VECTOR,             /* 97 */
    IRQ_ADC_DATA39              = _ADC_DATA39_VECTOR,             /* 98 */
    IRQ_ADC_DATA40              = _ADC_DATA40_VECTOR,             /* 99 */
    IRQ_ADC_DATA41              = _ADC_DATA41_VECTOR,             /* 100 */
    IRQ_ADC_DATA42              = _ADC_DATA42_VECTOR,             /* 101 */
    IRQ_ADC_DATA43              = _ADC_DATA43_VECTOR,             /* 102 */
    IRQ_ADC_DATA44              = _ADC_DATA44_VECTOR,             /* 103 */
    IRQ_CORE_PERF_COUNT         = _CORE_PERF_COUNT_VECTOR,        /* 104 */
    IRQ_CORE_FAST_DEBUG_CHAN    = _CORE_FAST_DEBUG_CHAN_VECTOR,   /* 105 */
    IRQ_SYSTEM_BUS_PROTECTION   = _SYSTEM_BUS_PROTECTION_VECTOR,  /* 106 */
    IRQ_CRYPTO                  = _CRYPTO_VECTOR,                 /* 107 */
    IRQ_SPI1_FAULT              = _SPI1_FAULT_VECTOR,             /* 109 */
    IRQ_SPI1_RX                 = _SPI1_RX_VECTOR,                /* 110 */
    IRQ_SPI1_TX                 = _SPI1_TX_VECTOR,                /* 111 */
    IRQ_UART1_FAULT             = _UART1_FAULT_VECTOR,            /* 112 */
    IRQ_UART1_RX                = _UART1_RX_VECTOR,               /* 113 */
    IRQ_UART1_TX                = _UART1_TX_VECTOR,               /* 114 */
    IRQ_I2C1_BUS                = _I2C1_BUS_VECTOR,               /* 115 */
    IRQ_I2C1_SLAVE              = _I2C1_SLAVE_VECTOR,             /* 116 */
    IRQ_I2C1_MASTER             = _I2C1_MASTER_VECTOR,            /* 117 */
    IRQ_CHANGE_NOTICE_A         = _CHANGE_NOTICE_A_VECTOR,        /* 118 */
    IRQ_CHANGE_NOTICE_B         = _CHANGE_NOTICE_B_VECTOR,        /* 119 */
    IRQ_CHANGE_NOTICE_C         = _CHANGE_NOTICE_C_VECTOR,        /* 120 */
    IRQ_CHANGE_NOTICE_D         = _CHANGE_NOTICE_D_VECTOR,        /* 121 */
    IRQ_CHANGE_NOTICE_E         = _CHANGE_NOTICE_E_VECTOR,        /* 122 */
    IRQ_CHANGE_NOTICE_F         = _CHANGE_NOTICE_F_VECTOR,        /* 123 */
    IRQ_CHANGE_NOTICE_G         = _CHANGE_NOTICE_G_VECTOR,        /* 124 */
    IRQ_PMP                     = _PMP_VECTOR,                    /* 128 */
    IRQ_PMP_ERROR               = _PMP_ERROR_VECTOR,              /* 129 */
    IRQ_COMPARATOR_1            = _COMPARATOR_1_VECTOR,           /* 130 */
    IRQ_COMPARATOR_2            = _COMPARATOR_2_VECTOR,           /* 131 */
    IRQ_USB                     = _USB_VECTOR,                    /* 132 */
    IRQ_USB_DMA                 = _USB_DMA_VECTOR,                /* 133 */
    IRQ_DMA0                    = _DMA0_VECTOR,                   /* 134 */
    IRQ_DMA1                    = _DMA1_VECTOR,                   /* 135 */
    IRQ_DMA2                    = _DMA2_VECTOR,                   /* 136 */
    IRQ_DMA3                    = _DMA3_VECTOR,                   /* 137 */
    IRQ_DMA4                    = _DMA4_VECTOR,                   /* 138 */
    IRQ_DMA5                    = _DMA5_VECTOR,                   /* 139 */
    IRQ_DMA6                    = _DMA6_VECTOR,                   /* 140 */
    IRQ_DMA7                    = _DMA7_VECTOR,                   /* 141 */
    IRQ_SPI2_FAULT              = _SPI2_FAULT_VECTOR,             /* 142 */
    IRQ_SPI2_RX                 = _SPI2_RX_VECTOR,                /* 143 */
    IRQ_SPI2_TX                 = _SPI2_TX_VECTOR,                /* 144 */
    IRQ_UART2_FAULT             = _UART2_FAULT_VECTOR,            /* 145 */
    IRQ_UART2_RX                = _UART2_RX_VECTOR,               /* 146 */
    IRQ_UART2_TX                = _UART2_TX_VECTOR,               /* 147 */
    IRQ_I2C2_BUS                = _I2C2_BUS_VECTOR,               /* 148 */
    IRQ_I2C2_SLAVE              = _I2C2_SLAVE_VECTOR,             /* 149 */
    IRQ_I2C2_MASTER             = _I2C2_MASTER_VECTOR,            /* 150 */
    IRQ_CAN1                    = _CAN1_VECTOR,                   /* 151 */
    IRQ_CAN2                    = _CAN2_VECTOR,                   /* 152 */
    IRQ_ETHERNET                = _ETHERNET_VECTOR,               /* 153 */
    IRQ_SPI3_FAULT              = _SPI3_FAULT_VECTOR,             /* 154 */
    IRQ_SPI3_RX                 = _SPI3_RX_VECTOR,                /* 155 */
    IRQ_SPI3_TX                 = _SPI3_TX_VECTOR,                /* 156 */
    IRQ_UART3_FAULT             = _UART3_FAULT_VECTOR,            /* 157 */
    IRQ_UART3_RX                = _UART3_RX_VECTOR,               /* 158 */
    IRQ_UART3_TX                = _UART3_TX_VECTOR,               /* 159 */
    IRQ_I2C3_BUS                = _I2C3_BUS_VECTOR,               /* 160 */
    IRQ_I2C3_SLAVE              = _I2C3_SLAVE_VECTOR,             /* 161 */
    IRQ_I2C3_MASTER             = _I2C3_MASTER_VECTOR,            /* 162 */
    IRQ_SPI4_FAULT              = _SPI4_FAULT_VECTOR,             /* 163 */
    IRQ_SPI4_RX                 = _SPI4_RX_VECTOR,                /* 164 */
    IRQ_SPI4_TX                 = _SPI4_TX_VECTOR,                /* 165 */
    IRQ_RTCC                    = _RTCC_VECTOR,                   /* 166 */
    IRQ_FLASH_CONTROL           = _FLASH_CONTROL_VECTOR,          /* 167 */
    IRQ_PREFETCH                = _PREFETCH_VECTOR,               /* 168 */
    IRQ_SQI1                    = _SQI1_VECTOR,                   /* 169 */
    IRQ_UART4_FAULT             = _UART4_FAULT_VECTOR,            /* 170 */
    IRQ_UART4_RX                = _UART4_RX_VECTOR,               /* 171 */
    IRQ_UART4_TX                = _UART4_TX_VECTOR,               /* 172 */
    IRQ_I2C4_BUS                = _I2C4_BUS_VECTOR,               /* 173 */
    IRQ_I2C4_SLAVE              = _I2C4_SLAVE_VECTOR,             /* 174 */
    IRQ_I2C4_MASTER             = _I2C4_MASTER_VECTOR,            /* 175 */
    IRQ_SPI5_FAULT              = _SPI5_FAULT_VECTOR,             /* 176 */
    IRQ_SPI5_RX                 = _SPI5_RX_VECTOR,                /* 177 */
    IRQ_SPI5_TX                 = _SPI5_TX_VECTOR,                /* 178 */
    IRQ_UART5_FAULT             = _UART5_FAULT_VECTOR,            /* 179 */
    IRQ_UART5_RX                = _UART5_RX_VECTOR,               /* 180 */
    IRQ_UART5_TX                = _UART5_TX_VECTOR,               /* 181 */
    IRQ_I2C5_BUS                = _I2C5_BUS_VECTOR,               /* 182 */
    IRQ_I2C5_SLAVE              = _I2C5_SLAVE_VECTOR,             /* 183 */
    IRQ_I2C5_MASTER             = _I2C5_MASTER_VECTOR,            /* 184 */
    IRQ_SPI6_FAULT              = _SPI6_FAULT_VECTOR,             /* 185 */
    IRQ_SPI6_RX                 = _SPI6_RX_VECTOR,                /* 186 */
    IRQ_SPI6_TX                 = _SPI6_TX_VECTOR,                /* 187 */
    IRQ_UART6_FAULT             = _UART6_FAULT_VECTOR,            /* 188 */
    IRQ_UART6_RX                = _UART6_RX_VECTOR,               /* 189 */
    IRQ_UART6_TX                = _UART6_TX_VECTOR,               /* 190 */
    IRQ_ADC_EOS                 = _ADC_EOS_VECTOR,                /* 192 */
    IRQ_ADC_ARDY                = _ADC_ARDY_VECTOR,               /* 193 */
    IRQ_ADC_URDY                = _ADC_URDY_VECTOR,               /* 194 */
    IRQ_ADC_EARLY               = _ADC_EARLY_VECTOR,              /* 196 */
    IRQ_ADC0_EARLY              = _ADC0_EARLY_VECTOR,             /* 198 */
    IRQ_ADC1_EARLY              = _ADC1_EARLY_VECTOR,             /* 199 */
    IRQ_ADC2_EARLY              = _ADC2_EARLY_VECTOR,             /* 200 */
    IRQ_ADC3_EARLY              = _ADC3_EARLY_VECTOR,             /* 201 */
    IRQ_ADC4_EARLY              = _ADC4_EARLY_VECTOR,             /* 202 */
    IRQ_ADC7_EARLY              = _ADC7_EARLY_VECTOR,             /* 205 */
    IRQ_ADC0_WARM               = _ADC0_WARM_VECTOR,              /* 206 */
    IRQ_ADC1_WARM               = _ADC1_WARM_VECTOR,              /* 207 */
    IRQ_ADC2_WARM               = _ADC2_WARM_VECTOR,              /* 208 */
    IRQ_ADC3_WARM               = _ADC3_WARM_VECTOR,              /* 209 */
    IRQ_ADC4_WARM               = _ADC4_WARM_VECTOR,              /* 210 */
    IRQ_ADC7_WARM               = _ADC7_WARM_VECTOR               /* 213 */
} interrupt_source_t;

// Configure multi-vector mode (MVEC = 1) and shadow register sets (PRISS = 0x76543210).
// Does NOT enable global interrupts; call enableGlobalInterrupts() once peripherals are ready.
bool interruptControllerInitialize(void);

// Global interrupt state helpers
void enableGlobalInterrupts(void);
void disableGlobalInterrupts(void);
uint8_t getGlobalInterruptsState(void);
void setGlobalInterruptsState(uint8_t state);

// Per-source interrupt enable (IECx)
void setInterruptEnable(interrupt_source_t source, bool enabled);
bool getInterruptEnable(interrupt_source_t source);
void enableInterrupt(interrupt_source_t source);
void disableInterrupt(interrupt_source_t source);

// Per-source interrupt flag (IFSx)
void setInterruptFlag(interrupt_source_t source, bool pending);
bool getInterruptFlag(interrupt_source_t source);
void clearInterruptFlag(interrupt_source_t source);

// Per-source priority (0..7) and subpriority (0..3) in IPCx
void setInterruptPriority(interrupt_source_t source, uint8_t priority);
uint8_t getInterruptPriority(interrupt_source_t source);
void setInterruptSubpriority(interrupt_source_t source, uint8_t subpriority);
uint8_t getInterruptSubpriority(interrupt_source_t source);

// Returns unpadded name for a vector number, or NULL if reserved on this device.
const char *getInterruptNameString(interrupt_source_t source);

// Prints interrupt controller state and all 203 defined sources (colorized).
// Safe to call from non-ISR context only.
void printInterruptStatus(void);

#endif /* _INTERRUPT_CONTROL_H */
