/*
 * File:   pin_macros.h
 *
 * Named GPIO pin macros for Home Power Monitor Rev A
 * (PIC32MZ2048EFM100-I/GJX, U1301).
 *
 * Signal names match the Rev A schematic / PCB (U1301 footprint).
 *   - Outputs use LATxbits.LATxn (safe read-modify-write).
 *   - Inputs  use PORTxbits.Rxn.
 *   - Analog, Ethernet RMII, SQI, I2C, UART3, and oscillator pins are
 *     listed in comments for completeness; they are owned by their
 *     respective peripherals rather than manipulated as raw GPIO.
 */

#ifndef _PIN_MACROS_H
#define _PIN_MACROS_H

#include <xc.h>
#include <stdbool.h>

#ifndef HIGH
#define HIGH                        1
#endif
#ifndef LOW
#define LOW                         0
#endif

/* ---- Port A ---- */
/* RA0  (C4):  CURRENT_SENSE_3  (AN24, ADC input) */
/* RA1  (E5):  CURRENT_SENSE_5  (AN29, ADC input) */
/* RA2  (H5):  unconnected */
#define ETH_PHY_RESET_PIN           LATAbits.LATA3      /* J5: Ethernet PHY reset */
/* RA4  (H6):  unconnected */
/* RA5  (A8):  CURRENT_SENSE_12 (AN34, ADC input) */
/* RA6  (E9):  SQI_CLK          (SQI1 clock) */
/* RA7  (E10): SQI_D3           (SQI1 data 3) */
/* RA9  (C2):  CURRENT_SENSE_19 (AN27, ADC input) */
/* RA10 (D2):  CURRENT_SENSE_20 (AN28, ADC input) */
/* RA14 (K6):  I2C_SCL          (I2C1 clock) */
/* RA15 (J6):  I2C_SDA          (I2C1 data) */

/* ---- Port B ---- */
/* RB0  (A1):  VOLTAGE_SENSE    (AN0,  ADC input) */
/* RB1  (A2):  PIC32MZ_REFCLK1  (RPB1R = REFCLKO1, PPS-owned) */
/* RB2  (B2):  unconnected */
/* RB3  (C3):  unconnected */
/* RB4  (B3):  REF_1V6_ADC      (AN4,  ADC reference input) */
/* RB5  (B4):  unconnected */
/* RB6  (B1):  PIC32MZ_ICSPCLK  (PGEC2, debugger) */
/* RB7  (C1):  PIC32MZ_ICSPDAT  (PGED2, debugger) */
/* RB8  (E3):  unconnected */
/* RB9  (E2):  unconnected */
/* RB10 (E1):  CURRENT_SENSE_21 (AN5,  ADC input) */
/* RB11 (F3):  ETH_RMII_RXERR   (Ethernet RMII) */
/* RB12 (G2):  ETH_RMII_RXD0    (Ethernet RMII) */
/* RB13 (H2):  ETH_RMII_RXD1    (Ethernet RMII) */
/* RB14 (G3):  CURRENT_SENSE_2  (AN9,  ADC input) */
/* RB15 (F4):  CURRENT_SENSE_4  (AN10, ADC input) */

/* ---- Port C ---- */
/* RC1  (B7):  CURRENT_SENSE_13 (AN22, ADC input) */
/* RC2  (A7):  CURRENT_SENSE_14 (AN21, ADC input) */
/* RC3  (A6):  CURRENT_SENSE_16 (AN20, ADC input) */
/* RC4  (B6):  CURRENT_SENSE_15 (AN19, ADC input) */
/* RC12 (K1):  PIC32MZ_POSC_EC  (8 MHz EC input) */
/* RC13 (K9):  unconnected      (SOSCI unused, FSOSCEN=OFF) */
/* RC14 (K10): PIC32MZ_SOSC_EC  (32.768 kHz CMOS osc input) */
/* RC15 (K2):  unconnected      (OSC2 unused) */

/* ---- Port D ---- */
/* RD0  (J8):  ETH_RMII_MDCIO   (Ethernet RMII MDIO) */
/* RD1  (H10): unconnected */
/* RD2  (H9):  ETH_RMII_TXEN    (Ethernet RMII) */
/* RD3  (H8):  unconnected */
#define nSQI_CS0_PIN                LATDbits.LATD4      /* G8: ~{SQI_CS0} (active low) */
#define ETH_PHY_CLKIN_EN_PIN        LATDbits.LATD5      /* G9: Ethernet PHY clock-in enable */
/* RD9  (K7):  unconnected */
/* RD10 (J7):  unconnected */
/* RD11 (K8):  ETH_RMII_MDC     (Ethernet RMII MDC) */
/* RD12 (H7):  unconnected */
#define REFERENCE_ENABLE_PIN        LATDbits.LATD13     /* G7: 1.6 V reference enable */
/* RD14 (J2):  USB_UART_TX      (RPD14R = U3TX, PPS-owned) */
/* RD15 (J1):  USB_UART_RX      (U3RXR  = RPD15, PPS-owned) */

/* ---- Port E ---- */
#define ERROR_LED_PIN               LATEbits.LATE0      /* E7: Error_LED */
#define CPU_TRAP_LED_PIN            LATEbits.LATE1      /* D8: CPU_Trap_LED */
#define CPU_TRAP_LED_TRIS_CLR()     (TRISECLR = _TRISE_TRISE1_MASK)
#define CPU_TRAP_LED_LAT_SET()      (LATESET  = _LATE_LATE1_MASK)
#define CPU_TRAP_LED_LAT_CLR()      (LATECLR  = _LATE_LATE1_MASK)
#define nTELEMETRY_CONFIG_PIN       PORTEbits.RE2       /* B10: ~{TELEMETRY_CONFIG} (active low strap) */
#define nETC_CONFIG_PIN             PORTEbits.RE3       /* A10: ~{ETC_CONFIG} (active low strap) */
/* RE4  (B9):  CURRENT_SENSE_10 (AN18, ADC input) */
/* RE5  (B8):  CURRENT_SENSE_9  (AN17, ADC input) */
/* RE6  (C8):  CURRENT_SENSE_8  (AN16, ADC input) */
/* RE7  (C7):  CURRENT_SENSE_7  (AN15, ADC input) */
/* RE8  (A3):  CURRENT_SENSE_18 (AN25, ADC input) */
/* RE9  (A4):  CURRENT_SENSE_17 (AN26, ADC input) */

/* ---- Port F ---- */
/* RF0  (F8):  ETH_RMII_TXD1    (Ethernet RMII) */
/* RF1  (F9):  ETH_RMII_TXD0    (Ethernet RMII) */
#define POS12_PGOOD_PIN             PORTFbits.RF2       /* F5: POS12_PGOOD_PIC */
/* RF3  (J4):  unconnected      (USBID unused) */
#define POS1P2_ETH_RUN_PIN          LATFbits.LATF4      /* F6: POS1P2_ETH_RUN */
#define POS1P2_ETH_PGOOD_PIN        PORTFbits.RF5       /* G6: POS1P2_ETH_PGOOD */
#define POS3P3_PGOOD_PIN            PORTFbits.RF8       /* G5: POS3P3_PGOOD */
/* RF12 (G1):  CURRENT_SENSE_0  (AN31, ADC input) */
/* RF13 (F2):  CURRENT_SENSE_1  (AN30, ADC input) */

/* ---- Port G ---- */
#define CURRENT_SENSE_ENABLE_PIN    LATGbits.LATG0      /* E8: Current_Sense_Enable */
#define HEARTBEAT_LED_PIN           LATGbits.LATG1      /* F10: Heartbeat_LED */
#define RESET_LED_PIN               LATGbits.LATG6      /* C6: Reset_LED (LOW = OFF) */
/* RG7  (D6):  CURRENT_SENSE_6  (AN13, ADC input) */
/* RG8  (C5):  ETH_RMII_CRSDV   (Ethernet RMII) */
/* RG9  (D4):  ETH_RMII_REFCLK  (Ethernet RMII) */
/* RG12 (C9):  SQI_D1           (SQI1 data 1) */
/* RG13 (C10): SQI_D0           (SQI1 data 0) */
/* RG14 (D9):  SQI_D2           (SQI1 data 2) */
/* RG15 (A9):  CURRENT_SENSE_11 (AN23, ADC input) */

/* ---- Config-resistor strap helpers (active-low inputs) ---- */
static inline bool isTelemetryConfigPopulated(void) {
    return (nTELEMETRY_CONFIG_PIN == LOW);
}

static inline bool isEtcConfigPopulated(void) {
    return (nETC_CONFIG_PIN == LOW);
}

#endif /* _PIN_MACROS_H */
