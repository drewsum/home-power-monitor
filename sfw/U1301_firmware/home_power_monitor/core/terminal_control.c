/*
 * File:   terminal_control.c
 *
 * ANSI terminal control, text color/attribute helpers, and differential
 * live-screen redraw utilities for serial consoles (UART3, issue #12).
 * Ported from Thermal_Camera usb_uart/terminal_control.c.
 */

#include <xc.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "core/terminal_control.h"

void terminalClearScreen(void) {
    printf("\033[2J");
}

void terminalSetCursorHome(void) {
    printf("\033[H");
}

void terminalClearLine(void) {
    printf("\033[K");
}

void terminalSaveCursor(void) {
    printf("\033[s");
}

void terminalReturnCursor(void) {
    printf("\033[u");
}

void terminalTextAttributes(const char *foreground_color,
                            const char *background_color,
                            const char *input_attribute) {
    char print_string[16];
    snprintf(print_string, sizeof(print_string), "\033[%s;3%s;4%sm",
             input_attribute, foreground_color, background_color);
    printf("%s", print_string);
}

void terminalTextAttributesReset(void) {
    printf(TERMINAL_SGR_RESET);
}

void terminalPrintTestMessage(void) {
    terminalTextAttributesReset();
    terminalClearScreen();
    terminalSetCursorHome();
    printf("UART Terminal Color Test\r\n\r\n");

    terminalTextAttributes(RED_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("This text is red\r\n");
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("This text is green\r\n");
    terminalTextAttributes(YELLOW_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("This text is yellow\r\n");
    terminalTextAttributes(BLUE_COLOR, WHITE_COLOR, NORMAL_FONT);
    printf("This text is blue on white\r\n");
    terminalTextAttributes(MAGENTA_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("This text is magenta\r\n");
    terminalTextAttributes(CYAN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("This text is cyan\r\n");
    terminalTextAttributes(WHITE_COLOR, BLACK_COLOR, BOLD_FONT);
    printf("This text is bold\r\n");
    terminalTextAttributes(WHITE_COLOR, BLACK_COLOR, UNDERSCORE_FONT);
    printf("This text is underscored\r\n");
    terminalTextAttributes(WHITE_COLOR, BLACK_COLOR, REVERSE_FONT);
    printf("This text is reversed\r\n");

    terminalTextAttributesReset();
    printf("This text is normal\r\n\r\n");
}

void terminalSetTitle(const char *title_string) {
    printf("\033]0;%s\007", title_string);
}

// -----------------------------------------------------------------------------
// Live screen (differential redraw)
// -----------------------------------------------------------------------------

#define TERMINAL_LIVE_ROWS  64
#define TERMINAL_LIVE_COLS  112

static char terminal_live_shadow[TERMINAL_LIVE_ROWS][TERMINAL_LIVE_COLS];
static unsigned int terminal_live_row = 0u;
static unsigned int terminal_live_prev_rows = 0u;
static bool terminal_live_full_repaint = false;

void terminalLiveScreenBegin(bool full_repaint) {
    terminal_live_full_repaint = full_repaint;
    terminal_live_row = 1u;

    if (full_repaint) {
        memset(terminal_live_shadow, 0, sizeof(terminal_live_shadow));
        terminal_live_prev_rows = 0u;
        terminalClearScreen();
    }
}

void terminalRow(const char *sgr, const char *fmt, ...) {
    char line[TERMINAL_LIVE_COLS];
    va_list args;
    int used;

    used = snprintf(line, sizeof(line), "%s", sgr);
    if (used < 0 || (unsigned int)used >= sizeof(line)) {
        used = (int)(sizeof(line) - 1u);
    }

    va_start(args, fmt);
    vsnprintf(line + used, sizeof(line) - (size_t)used, fmt, args);
    va_end(args);

    if (terminal_live_row == 0u) {
        printf("%s\r\n", line);
        return;
    }

    if (terminal_live_row <= TERMINAL_LIVE_ROWS) {
        char *shadow = terminal_live_shadow[terminal_live_row - 1u];

        if (terminal_live_full_repaint || strcmp(line, shadow) != 0) {
            strcpy(shadow, line);
            printf("\033[%u;1H%s\033[K", terminal_live_row, line);
        }
    } else {
        printf("%s\r\n", line);
    }

    terminal_live_row++;
}

void terminalBlankRow(void) {
    terminalRow("", "%s", "");
}

void terminalLiveScreenEnd(void) {
    for (unsigned int row = terminal_live_row;
         row <= terminal_live_prev_rows && row <= TERMINAL_LIVE_ROWS;
         row++) {
        printf("\033[%u;1H\033[K", row);
        terminal_live_shadow[row - 1u][0] = '\0';
    }

    terminal_live_prev_rows = (terminal_live_row > 0u) ? (terminal_live_row - 1u) : 0u;
    printf("\033[%u;1H" TERMINAL_SGR_RESET, terminal_live_row);

    terminal_live_row = 0u;
    terminal_live_full_repaint = false;
}
