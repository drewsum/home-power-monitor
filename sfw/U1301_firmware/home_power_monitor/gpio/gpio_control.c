/*
 * File:   gpio_control.c
 *
 * Atomic GPIO port initialization, PPS unlock/lock & routing, and
 * zero-copy status printer for PIC32MZ2048EFM100-I/GJX (U1301).
 */

#include <xc.h>
#include <stdio.h>

#include "gpio/gpio_control.h"
#include "core/device_control.h"
#include "core/debug_log.h"
#include "core/terminal_control.h"

/* Register bundle for one GPIO port. SRCON0/1 are NULL on PORTC and PORTD. */
typedef struct {
    const char *name;
    uint16_t pin_mask;
    volatile uint32_t *ansel;
    volatile uint32_t *tris;
    volatile uint32_t *port;
    volatile uint32_t *lat;
    volatile uint32_t *odc;
    volatile uint32_t *cnpu;
    volatile uint32_t *cnpd;
    volatile uint32_t *cncon;
    volatile uint32_t *cnen;
    volatile uint32_t *cnstat;
    volatile uint32_t *cnne;
    volatile uint32_t *cnf;
    volatile uint32_t *srcon0;
    volatile uint32_t *srcon1;
} gpio_port_regs_t;

typedef struct {
    uint16_t ansel;
    uint16_t tris;
    uint16_t lat;
    uint16_t odc;
    uint16_t cnpu;
    uint16_t cnpd;
} gpio_port_init_t;

#define GPIO_PORT_ENTRY(letter, mask, sr0, sr1)                             \
    { #letter, (mask),                                                      \
      &ANSEL##letter, &TRIS##letter, &PORT##letter, &LAT##letter,           \
      &ODC##letter, &CNPU##letter, &CNPD##letter, &CNCON##letter,           \
      &CNEN##letter, &CNSTAT##letter, &CNNE##letter, &CNF##letter,          \
      (sr0), (sr1) }

/* Bonded-pin masks verified against U1301 (VFBGA-100) footprint. */
static const gpio_port_regs_t gpio_ports[GPIO_PORT_COUNT] = {
    [GPIO_PORT_A] = GPIO_PORT_ENTRY(A, 0xC6FFu, &SRCON0A, &SRCON1A),
    [GPIO_PORT_B] = GPIO_PORT_ENTRY(B, 0xFFFFu, &SRCON0B, &SRCON1B),
    [GPIO_PORT_C] = GPIO_PORT_ENTRY(C, 0xF01Eu, NULL,     NULL),
    [GPIO_PORT_D] = GPIO_PORT_ENTRY(D, 0xFE3Fu, NULL,     NULL),
    [GPIO_PORT_E] = GPIO_PORT_ENTRY(E, 0x03FFu, &SRCON0E, &SRCON1E),
    [GPIO_PORT_F] = GPIO_PORT_ENTRY(F, 0x313Fu, &SRCON0F, &SRCON1F),
    [GPIO_PORT_G] = GPIO_PORT_ENTRY(G, 0xF3C3u, &SRCON0G, &SRCON1G),
};

/*
 * Safe power-on defaults for every bonded pin on U1301:
 *   - Unused pins: digital outputs driven LOW (prevents floating inputs).
 *   - Analog pins (CURRENT_SENSE_0..21, VOLTAGE_SENSE, REF_1V6_ADC): ANSEL=1, TRIS=1.
 *   - Peripheral inputs (RMII RX, I2C, SQI, UART3 RX, POSC/SOSC, PGOOD, config straps): TRIS=1.
 *   - Active-low idle-high outputs: nSQI_CS0 (RD4) = HIGH, U3TX (RD14) = HIGH.
 *   - Reset_LED (RG6): kept HIGH during boot; main() clears it once boot completes.
 */
static const gpio_port_init_t gpio_init_table[GPIO_PORT_COUNT] = {
    /*             ANSEL    TRIS     LAT      ODC      CNPU     CNPD   */
    [GPIO_PORT_A] = { 0x0623u, 0xC6E3u, 0x0000u, 0x0000u, 0x0000u, 0x0000u },
    [GPIO_PORT_B] = { 0xC411u, 0xFCD1u, 0x0000u, 0x0000u, 0x0000u, 0x0000u },
    [GPIO_PORT_C] = { 0x001Eu, 0x501Eu, 0x0000u, 0x0000u, 0x0000u, 0x0000u },
    [GPIO_PORT_D] = { 0x0000u, 0x8001u, 0x4010u, 0x0000u, 0x0000u, 0x0000u },
    [GPIO_PORT_E] = { 0x03F0u, 0x03FCu, 0x0000u, 0x0000u, 0x0000u, 0x0000u },
    [GPIO_PORT_F] = { 0x3000u, 0x3124u, 0x0000u, 0x0000u, 0x0000u, 0x0000u },
    [GPIO_PORT_G] = { 0x8080u, 0xF380u, 0x0040u, 0x0000u, 0x0000u, 0x0000u },
};

void PPSUnlock(void) {
    deviceUnlock();
    CFGCONbits.IOLOCK = 0;
    deviceLock();
    LOG_VERBOSE("PPS unlocked (CFGCON.IOLOCK=0)\r\n");
    LOG_REG("CFGCON", CFGCON);
}

void PPSLock(void) {
    deviceUnlock();
    CFGCONbits.IOLOCK = 1;
    deviceLock();
    LOG_VERBOSE("PPS locked (CFGCON.IOLOCK=1)\r\n");
    LOG_REG("CFGCON", CFGCON);
}

void gpioPinSetup(gpio_port_t port,
                  uint8_t pin,
                  uint8_t tris,
                  uint8_t lat,
                  uint8_t odc,
                  uint8_t analog) {
    if ((port >= GPIO_PORT_COUNT) || (pin > 15u)) {
        return;
    }

    const gpio_port_regs_t *p = &gpio_ports[port];
    uint32_t mask = (1u << pin);

    /*
     * On PIC32MZ, each port SFR is followed by CLR (+0x04), SET (+0x08),
     * and INV (+0x0C) atomic registers. Update LAT before TRIS to avoid
     * output glitches when switching a pin to output mode.
     */
    p->lat[1] = mask;                         /* LATxCLR */
    if (lat) { p->lat[2] = mask; }            /* LATxSET */

    p->odc[1] = mask;                         /* ODCxCLR */
    if (odc) { p->odc[2] = mask; }            /* ODCxSET */

    p->ansel[1] = mask;                       /* ANSELxCLR */
    if (analog) { p->ansel[2] = mask; }       /* ANSELxSET */

    p->tris[1] = mask;                        /* TRISxCLR */
    if (tris) { p->tris[2] = mask; }          /* TRISxSET */
}

bool gpioInitialize(void) {
    LOG_VERBOSE("gpioInitialize: applying port tables A..G and PPS mappings\r\n");

    for (uint32_t i = 0u; i < GPIO_PORT_COUNT; i++) {
        const gpio_port_regs_t *p = &gpio_ports[i];
        const gpio_port_init_t *cfg = &gpio_init_table[i];
        uint32_t bonded = p->pin_mask;

        /* Write LAT/ODC/ANSEL/CNPU/CNPD before TRIS so outputs never glitch */
        *p->lat   = (*p->lat   & ~bonded) | (cfg->lat   & bonded);
        *p->odc   = (*p->odc   & ~bonded) | (cfg->odc   & bonded);
        *p->ansel = (*p->ansel & ~bonded) | (cfg->ansel & bonded);
        *p->cnpu  = (*p->cnpu  & ~bonded) | (cfg->cnpu  & bonded);
        *p->cnpd  = (*p->cnpd  & ~bonded) | (cfg->cnpd  & bonded);
        *p->tris  = (*p->tris  & ~bonded) | (cfg->tris  & bonded);
    }

    /* Configure Peripheral Pin Select (PPS) mappings */
    PPSUnlock();
    RPB1Rbits.RPB1R   = PPS_OUT_REFCLKO1;   /* RB1  (A2) -> 1 MHz REFCLKO1 */
    RPD14Rbits.RPD14R = PPS_OUT_U3TX;       /* RD14 (J2) -> UART3 TX       */
    U3RXRbits.U3RXR   = PPS_IN_RPD15;       /* RD15 (J1) <- UART3 RX       */
    PPSLock();

    LOG_INFO("GPIO/PPS initialized (ports A-G; TELEM_CFG=%s, ETC_CFG=%s)\r\n",
             isTelemetryConfigPopulated() ? "LOW/POP" : "HIGH/OPEN",
             isEtcConfigPopulated() ? "LOW/POP" : "HIGH/OPEN");

    LOG_REG("TRISA",  TRISA);
    LOG_REG("ANSELA", ANSELA);
    LOG_REG("TRISB",  TRISB);
    LOG_REG("ANSELB", ANSELB);
    LOG_REG("TRISC",  TRISC);
    LOG_REG("ANSELC", ANSELC);
    LOG_REG("TRISD",  TRISD);
    LOG_REG("TRISE",  TRISE);
    LOG_REG("ANSELE", ANSELE);
    LOG_REG("TRISF",  TRISF);
    LOG_REG("ANSELF", ANSELF);
    LOG_REG("TRISG",  TRISG);
    LOG_REG("ANSELG", ANSELG);
    LOG_REG("RPB1R",  RPB1R);
    LOG_REG("RPD14R", RPD14R);
    LOG_REG("U3RXR",  U3RXR);

    return true;
}

#define GPIO_GRID_LABEL_WIDTH       9
#define GPIO_GRID_COL_WIDTH         5

void printGPIOPortsStatus(void) {
    static const char *const slew_strings[4] = { "Fst", "Med", "Slo", "Slw" };

    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    LOG_INFO("GPIO Ports Status:\r\n");
    terminalTextAttributes(YELLOW_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    Mode: In/Out/Ana   Drive: PP=push-pull, OD=open-drain   PU/PD: On/--\r\n");
    printf("    CN: R/F/RF=edge, M=mismatch, --=off, '!'=flag set   Slew: Fst/Med/Slo/Slw\r\n");
    printf("    Straps: ~{TELEMETRY_CONFIG}(RE2)=%u, ~{ETC_CONFIG}(RE3)=%u\r\n",
           (unsigned)nTELEMETRY_CONFIG_PIN, (unsigned)nETC_CONFIG_PIN);

    for (uint32_t i = 0u; i < GPIO_PORT_COUNT; i++) {
        const gpio_port_regs_t *p = &gpio_ports[i];
        uint32_t mask   = p->pin_mask;
        uint32_t ansel  = *p->ansel;
        uint32_t tris   = *p->tris;
        uint32_t port   = *p->port;
        uint32_t lat    = *p->lat;
        uint32_t odc    = *p->odc;
        uint32_t cnpu   = *p->cnpu;
        uint32_t cnpd   = *p->cnpd;
        uint32_t cncon  = *p->cncon;
        uint32_t cnen   = *p->cnen;
        uint32_t cnstat = *p->cnstat;
        uint32_t cnne   = *p->cnne;
        uint32_t cnf    = *p->cnf;
        bool has_slew   = (p->srcon0 != NULL) && (p->srcon1 != NULL);
        uint32_t sr0    = has_slew ? *p->srcon0 : 0u;
        uint32_t sr1    = has_slew ? *p->srcon1 : 0u;

        bool cn_on   = ((cncon >> 15) & 0x1u) != 0u;
        bool cn_edge = ((cncon >> 11) & 0x1u) != 0u;

        terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
        printf("\r\nPort %s (CN %s%s):\r\n",
               p->name,
               cn_on ? "On" : "Off",
               cn_on ? (cn_edge ? ", edge" : ", mismatch") : "");
        terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);

        /* Pin numbers */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "Pin");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if ((mask >> pin) & 0x1u) printf("%*lu", GPIO_GRID_COL_WIDTH, (unsigned long)pin);
        }
        printf("\r\n");

        /* Mode */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "Mode");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if (!((mask >> pin) & 0x1u)) continue;
            const char *m = ((ansel >> pin) & 0x1u) ? "Ana" :
                            ((tris  >> pin) & 0x1u) ? "In"  : "Out";
            printf("%*s", GPIO_GRID_COL_WIDTH, m);
        }
        printf("\r\n");

        /* State (PORT) */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "State");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if ((mask >> pin) & 0x1u) printf("%*lu", GPIO_GRID_COL_WIDTH, (unsigned long)((port >> pin) & 0x1u));
        }
        printf("\r\n");

        /* Latch (LAT) */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "Latch");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if ((mask >> pin) & 0x1u) printf("%*lu", GPIO_GRID_COL_WIDTH, (unsigned long)((lat >> pin) & 0x1u));
        }
        printf("\r\n");

        /* Drive */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "Drive");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if ((mask >> pin) & 0x1u) printf("%*s", GPIO_GRID_COL_WIDTH, ((odc >> pin) & 0x1u) ? "OD" : "PP");
        }
        printf("\r\n");

        /* Pull-Up */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "Pull-Up");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if ((mask >> pin) & 0x1u) printf("%*s", GPIO_GRID_COL_WIDTH, ((cnpu >> pin) & 0x1u) ? "On" : "--");
        }
        printf("\r\n");

        /* Pull-Down */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "Pull-Dn");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if ((mask >> pin) & 0x1u) printf("%*s", GPIO_GRID_COL_WIDTH, ((cnpd >> pin) & 0x1u) ? "On" : "--");
        }
        printf("\r\n");

        /* Change Notification */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "CN");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if (!((mask >> pin) & 0x1u)) continue;
            const char *s;
            if (cn_edge) {
                uint32_t r = (cnen >> pin) & 0x1u;
                uint32_t f = (cnne >> pin) & 0x1u;
                uint32_t fl = (cnf >> pin) & 0x1u;
                if (r && f)      s = fl ? "RF!" : "RF";
                else if (r)      s = fl ? "R!"  : "R";
                else if (f)      s = fl ? "F!"  : "F";
                else             s = fl ? "--!" : "--";
            } else {
                uint32_t en = (cnen   >> pin) & 0x1u;
                uint32_t fl = (cnstat >> pin) & 0x1u;
                if (en)          s = fl ? "M!"  : "M";
                else             s = fl ? "--!" : "--";
            }
            printf("%*s", GPIO_GRID_COL_WIDTH, s);
        }
        printf("\r\n");

        /* Slew rate (only ports with SRCON0/SRCON1) */
        printf("%-*s", GPIO_GRID_LABEL_WIDTH, "Slew");
        for (uint32_t pin = 0u; pin < 16u; pin++) {
            if (!((mask >> pin) & 0x1u)) continue;
            if (has_slew) {
                uint32_t sel = (((sr1 >> pin) & 0x1u) << 1) | ((sr0 >> pin) & 0x1u);
                printf("%*s", GPIO_GRID_COL_WIDTH, slew_strings[sel]);
            } else {
                printf("%*s", GPIO_GRID_COL_WIDTH, "n/a");
            }
        }
        printf("\r\n");
    }

    terminalTextAttributesReset();
}
