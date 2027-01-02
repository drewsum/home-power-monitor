/*
 * File:   console_cli.h
 *
 * Lightweight non-blocking interactive serial CLI for early bring-up over
 * UART3 (issue #12). Provides line editing, ANSI VT100 banner/prompt, and
 * core bring-up commands:
 *   help, status, clocks, pgood, straps, led, clear, idn, reset,
 *   gpio, pmd, dma, irq, timer, prefetch
 */

#ifndef _CONSOLE_CLI_H
#define _CONSOLE_CLI_H

#define CLI_LINE_BUF_SIZE 128u
#define CLI_MAX_ARGS 4u

/* Initialize CLI line state */
void consoleCliInitialize(void);

/* Print ANSI VT100 boot title, banner, and command prompt hint */
void consoleCliPrintBanner(void);

/* Poll UART3 RX ring buffer, handle line editing, and dispatch commands */
void consoleCliProcess(void);

#endif /* _CONSOLE_CLI_H */
