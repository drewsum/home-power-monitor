/*
 * File:   terminal_control.h
 *
 * ANSI terminal control, text color/attribute helpers, and differential
 * live-screen redraw utilities for serial consoles (UART3, issue #12).
 * Ported from Thermal_Camera usb_uart/terminal_control.h.
 */

#ifndef _TERMINAL_CONTROL_H
#define _TERMINAL_CONTROL_H

#include <stdbool.h>

// Font attribute strings for ANSI SGR sequences
#define NORMAL_FONT          "0"
#define BOLD_FONT            "1"
#define UNDERSCORE_FONT      "4"
#define BLINK_FONT           "5"
#define REVERSE_FONT         "7"
#define CONCEALED_FONT       "8"

// Color strings for ANSI SGR sequences
#define BLACK_COLOR          "0"
#define RED_COLOR            "1"
#define GREEN_COLOR          "2"
#define YELLOW_COLOR         "3"
#define BLUE_COLOR           "4"
#define MAGENTA_COLOR        "5"
#define CYAN_COLOR           "6"
#define WHITE_COLOR          "7"

// Compile-time SGR (color/attribute) escape, black background.
#define TERMINAL_SGR(foreground_color, input_attribute) \
    "\033[" input_attribute ";3" foreground_color ";40m"

// Reset to normal white-on-black text.
#define TERMINAL_SGR_RESET \
    TERMINAL_SGR(WHITE_COLOR, NORMAL_FONT)

// Green when ok is true, red otherwise.
#define TERMINAL_SGR_OK_BAD(ok) \
    ((ok) ? TERMINAL_SGR(GREEN_COLOR, NORMAL_FONT) : TERMINAL_SGR(RED_COLOR, NORMAL_FONT))

// Cursor and screen manipulation
void terminalClearScreen(void);
void terminalSetCursorHome(void);
void terminalClearLine(void);
void terminalSaveCursor(void);
void terminalReturnCursor(void);

// Text attributes
void terminalTextAttributes(const char *foreground_color,
                            const char *background_color,
                            const char *input_attribute);
void terminalTextAttributesReset(void);

// Diagnostics and window title
void terminalPrintTestMessage(void);
void terminalSetTitle(const char *title_string);

// Live screen (differential redraw) API
void terminalLiveScreenBegin(bool full_repaint);
void terminalRow(const char *sgr, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
void terminalBlankRow(void);
void terminalLiveScreenEnd(void);

#endif /* _TERMINAL_CONTROL_H */
