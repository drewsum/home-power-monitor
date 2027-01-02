/*
 * File:   console_cli.c
 *
 * Lightweight non-blocking interactive serial CLI for Home Power Monitor
 * Rev A (U1301) over UART3.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uart/console_cli.h"
#include "uart/uart3_console.h"
#include "core/cause_of_reset.h"
#include "core/debug_log.h"
#include "core/device_control.h"
#include "core/dma.h"
#include "core/interrupt_control.h"
#include "core/pic32mz_clocks.h"
#include "core/pmd.h"
#include "core/prefetch.h"
#include "core/terminal_control.h"
#include "core/timers.h"
#include "gpio/gpio_control.h"
#include "gpio/pin_macros.h"
#include "gpio/status_leds.h"

typedef void (*cli_handler_t)(int argc, const char *const argv[]);

typedef struct {
    const char *name;
    const char *usage;
    const char *desc;
    cli_handler_t handler;
} cli_cmd_t;

static char s_line_buf[CLI_LINE_BUF_SIZE];
static uint32_t s_line_len = 0u;
static bool s_last_was_cr = false;

static int strcasecmp_local(const char *a, const char *b) {
    while ((*a != '\0') && (*b != '\0')) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static void printPrompt(void) {
    printf(TERMINAL_SGR(WHITE_COLOR, NORMAL_FONT) "> " TERMINAL_SGR_RESET);
}

static void cmdHelp(int argc, const char *const argv[]);

static void cmdStatus(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;

    uint32_t dev_id = getDeviceID();
    uint8_t rev_id = getRevisionID();
    reset_cause_t cause = resetCauseGet();
    uart3_stats_t ustats;
    uart3GetStats(&ustats);

    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    printf("System Status:\r\n");
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    Device:      %s (rev %s, DEVID=0x%07lX, SN=%s)\r\n", getDeviceIDString(dev_id),
           getRevisionIDString(rev_id), (unsigned long)dev_id, getStringSerialNumber());
    printf("    Uptime:      %lu ms (%lu s)\r\n", (unsigned long)systickGetMs(),
           (unsigned long)g_heartbeat_flags.device_on_time_s);
    printf("    Reset cause: %s%s (RCON=0x%08lX)%s\r\n",
           TERMINAL_SGR_OK_BAD(!resetCauseIsFault(cause)), resetCauseToString(cause),
           (unsigned long)resetCauseGetRaw(), TERMINAL_SGR(GREEN_COLOR, NORMAL_FONT));
    printf("    UART3:       bridge=%s, tx=%lu (drop=%lu, dma_err=%lu), rx=%lu (blk=%lu, "
           "dma_err=%lu)\r\n",
           ustats.bridge_ready ? "READY" : "GATED", (unsigned long)ustats.tx_bytes,
           (unsigned long)ustats.tx_dropped_bytes, (unsigned long)ustats.tx_dma_errors,
           (unsigned long)ustats.rx_bytes, (unsigned long)ustats.rx_dma_blocks,
           (unsigned long)ustats.rx_dma_errors);
    printf("    UART3 errs:  OERR=%lu, FERR=%lu, PERR=%lu\r\n",
           (unsigned long)ustats.rx_overrun_errors, (unsigned long)ustats.rx_framing_errors,
           (unsigned long)ustats.rx_parity_errors);
    terminalTextAttributesReset();
}

static void cmdClocks(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    printClockStatus(SYSCLK_HZ);
}

static void cmdPgood(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;

    bool p12 = (POS12_PGOOD_PIN == HIGH);
    bool p3v3 = (POS3P3_PGOOD_PIN == HIGH);
    bool p1v2 = (POS1P2_ETH_PGOOD_PIN == HIGH);

    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    printf("Power Good Inputs:\r\n");
    printf("    POS12_PGOOD_PIC  (RF2): %s%s%s\r\n", TERMINAL_SGR_OK_BAD(p12), p12 ? "HIGH" : "LOW",
           TERMINAL_SGR_RESET);
    printf("    POS3P3_PGOOD     (RF8): %s%s%s\r\n", TERMINAL_SGR_OK_BAD(p3v3),
           p3v3 ? "HIGH" : "LOW", TERMINAL_SGR_RESET);
    printf("    POS1P2_ETH_PGOOD (RF5): %s%s%s\r\n", TERMINAL_SGR_OK_BAD(p1v2),
           p1v2 ? "HIGH" : "LOW", TERMINAL_SGR_RESET);
    terminalTextAttributesReset();
}

static void cmdStraps(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;

    bool telem = isTelemetryConfigPopulated();
    bool etc = isEtcConfigPopulated();

    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    printf("Hardware Configuration Straps:\r\n");
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    ~{TELEMETRY_CONFIG} (RE2): %u (%s)\r\n", (unsigned)nTELEMETRY_CONFIG_PIN,
           telem ? "POPULATED" : "OPEN/DNP");
    printf("    ~{ETC_CONFIG}       (RE3): %u (%s)\r\n", (unsigned)nETC_CONFIG_PIN,
           etc ? "POPULATED" : "OPEN/DNP");
    terminalTextAttributesReset();
}

static void cmdLed(int argc, const char *const argv[]) {
    if (argc < 3) {
        printf(TERMINAL_SGR(YELLOW_COLOR,
                            NORMAL_FONT) "Usage: led <hb|err|reset|trap> "
                                         "<off|on|slow|fast|breathe>\r\n" TERMINAL_SGR_RESET);
        return;
    }

    const char *target = argv[1];
    const char *action = argv[2];

    if (strcasecmp_local(target, "reset") == 0) {
        if (strcasecmp_local(action, "on") == 0) {
            statusLedsSetReset(true);
        } else if (strcasecmp_local(action, "off") == 0) {
            statusLedsSetReset(false);
        } else {
            LOG_WARN("reset LED supports 'on' or 'off'\r\n");
        }
        return;
    }

    if (strcasecmp_local(target, "trap") == 0) {
        if (strcasecmp_local(action, "on") == 0) {
            statusLedsSetTrap(true);
            LOG_INFO("CPU_Trap_LED (RE1) -> ON\r\n");
        } else if (strcasecmp_local(action, "off") == 0) {
            statusLedsSetTrap(false);
            LOG_INFO("CPU_Trap_LED (RE1) -> OFF\r\n");
        } else {
            LOG_WARN("trap LED supports 'on' or 'off'\r\n");
        }
        return;
    }

    status_led_mode_t mode;
    if (strcasecmp_local(action, "off") == 0) {
        mode = STATUS_LED_MODE_OFF;
    } else if (strcasecmp_local(action, "on") == 0) {
        mode = STATUS_LED_MODE_ON;
    } else if (strcasecmp_local(action, "slow") == 0) {
        mode = STATUS_LED_MODE_BLINK_SLOW;
    } else if (strcasecmp_local(action, "fast") == 0) {
        mode = STATUS_LED_MODE_BLINK_FAST;
    } else if (strcasecmp_local(action, "breathe") == 0) {
        mode = STATUS_LED_MODE_BREATHE;
    } else {
        LOG_WARN("Unknown LED mode '%s'\r\n", action);
        return;
    }

    if (strcasecmp_local(target, "hb") == 0) {
        statusLedsSetHeartbeatMode(mode);
        LOG_INFO("Heartbeat_LED (RG1) mode -> %s\r\n", action);
    } else if (strcasecmp_local(target, "err") == 0) {
        statusLedsSetErrorMode(mode);
        LOG_INFO("Error_LED (RE0) mode -> %s\r\n", action);
    } else {
        LOG_WARN("Unknown LED target '%s'\r\n", target);
    }
}

static void cmdClear(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    terminalClearScreen();
    terminalSetCursorHome();
}

static void cmdIdn(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    uint32_t dev_id = getDeviceID();
    uint8_t rev_id = getRevisionID();
    LOG_INFO("Home Power Monitor Rev A | %s rev %s | SN=%s\r\n", getDeviceIDString(dev_id),
             getRevisionIDString(rev_id), getStringSerialNumber());
}

static void cmdReset(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    LOG_WARN("Software reset requested via CLI\r\n");
    delayMs(10u);
    deviceReset();
}

static void cmdGpio(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    printGPIOPortsStatus();
}

static void cmdPmd(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    printPMDStatus();
}

static void cmdDma(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    printDMAStatus();
}

static void cmdIrq(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    printInterruptStatus();
}

static void cmdTimer(int argc, const char *const argv[]) {
    uint8_t num = 2u;
    if (argc >= 2) {
        num = (uint8_t)atoi(argv[1]);
    }
    printTimerStatus(num);
}

static void cmdPrefetch(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;
    printPrefetchStatus();
}

static const cli_cmd_t s_cli_commands[] = {
    {"help", "help", "List supported commands", cmdHelp},
    {"status", "status", "MCU ID, uptime, reset cause, UART3 stats", cmdStatus},
    {"clocks", "clocks", "Print PLL/PBCLK/REFCLK status", cmdClocks},
    {"pgood", "pgood", "Read POS12/POS3P3/POS1P2_ETH PGOOD pins", cmdPgood},
    {"straps", "straps", "Read TELEMETRY/ETC hardware config straps", cmdStraps},
    {"led", "led <hb|err|reset|trap> <mode>", "Control status LEDs (off/on/slow/fast/breathe)",
     cmdLed},
    {"clear", "clear", "Clear terminal screen", cmdClear},
    {"idn", "idn", "Print device identification string", cmdIdn},
    {"reset", "reset", "Perform software reset", cmdReset},
    {"gpio", "gpio", "Print GPIO ports A..G status", cmdGpio},
    {"pmd", "pmd", "Print PMD gating status", cmdPmd},
    {"dma", "dma", "Print DMA controller status", cmdDma},
    {"irq", "irq", "Print interrupt controller status", cmdIrq},
    {"timer", "timer [1..9]", "Print timer status (default: Timer 2)", cmdTimer},
    {"prefetch", "prefetch", "Print prefetch/wait-state status", cmdPrefetch},
};

#define CLI_CMD_COUNT (sizeof(s_cli_commands) / sizeof(s_cli_commands[0]))

static void cmdHelp(int argc, const char *const argv[]) {
    (void)argc;
    (void)argv;

    terminalTextAttributesReset();
    terminalTextAttributes(YELLOW_COLOR, BLACK_COLOR, BOLD_FONT);
    printf("Supported commands:\r\n");
    terminalTextAttributes(YELLOW_COLOR, BLACK_COLOR, NORMAL_FONT);
    for (uint32_t i = 0u; i < CLI_CMD_COUNT; i++) {
        printf("    %-32s %s\r\n", s_cli_commands[i].usage, s_cli_commands[i].desc);
    }
    terminalTextAttributesReset();
}

static void dispatchLine(char *line) {
    const char *argv[CLI_MAX_ARGS];
    int argc = 0;

    char *p = line;
    while ((*p != '\0') && (argc < (int)CLI_MAX_ARGS)) {
        while ((*p == ' ') || (*p == '\t')) {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        argv[argc++] = p;
        while ((*p != '\0') && (*p != ' ') && (*p != '\t')) {
            p++;
        }
        if (*p != '\0') {
            *p++ = '\0';
        }
    }

    if (argc == 0) {
        return;
    }

    for (uint32_t i = 0u; i < CLI_CMD_COUNT; i++) {
        if (strcasecmp_local(argv[0], s_cli_commands[i].name) == 0) {
            s_cli_commands[i].handler(argc, argv);
            return;
        }
    }

    LOG_WARN("Unknown command '%s'. Type 'help' for list of commands.\r\n", argv[0]);
}

void consoleCliInitialize(void) {
    s_line_len = 0u;
    s_last_was_cr = false;
    s_line_buf[0] = '\0';
}

void consoleCliPrintBanner(void) {
    terminalSetTitle("Home Power Monitor Rev A");
    terminalTextAttributes(CYAN_COLOR, BLACK_COLOR, BOLD_FONT);
    printf("\r\n=== Home Power Monitor Rev A (PIC32MZ2048EFM100) ===\r\n");
    terminalTextAttributes(YELLOW_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("Type 'help' for list of supported commands.\r\n");
    terminalTextAttributesReset();
    printPrompt();
}

void consoleCliProcess(void) {
    uint8_t ch;
    while (uart3ReadByte(&ch)) {
        if (ch == '\r') {
            s_last_was_cr = true;
            printf("\r\n");
            s_line_buf[s_line_len] = '\0';
            dispatchLine(s_line_buf);
            s_line_len = 0u;
            printPrompt();
        } else if (ch == '\n') {
            if (s_last_was_cr) {
                s_last_was_cr = false;
                continue;
            }
            printf("\r\n");
            s_line_buf[s_line_len] = '\0';
            dispatchLine(s_line_buf);
            s_line_len = 0u;
            printPrompt();
        } else {
            s_last_was_cr = false;
            if ((ch == '\b') || (ch == 0x7Fu)) {
                if (s_line_len > 0u) {
                    s_line_len--;
                    printf("\b \b");
                }
            } else if ((ch >= 0x20u) && (ch <= 0x7Eu)) {
                if (s_line_len < (CLI_LINE_BUF_SIZE - 1u)) {
                    s_line_buf[s_line_len++] = (char)ch;
                    (void)uart3WriteByte(ch);
                }
            }
        }
    }
}
