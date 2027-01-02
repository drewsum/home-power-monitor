/*
 * File:   dma.c
 *
 * Direct Memory Access (DMA) controller helpers and status reporting for
 * PIC32MZ2048EFM100-I/GJX (U1301).
 */

#include <xc.h>
#include <stdio.h>
#include <stdint.h>

#include "core/dma.h"
#include "core/debug_log.h"

static void printDMAChannel(uint8_t ch, uint32_t con, uint32_t ssa, uint32_t ssiz, uint32_t sptr,
                            uint32_t dsa, uint32_t dsiz, uint32_t dptr, uint32_t csiz,
                            uint32_t cptr, uint32_t dat) {
    printf("DMA Channel %u Status:\r\n", (unsigned)ch);
    printf("    Enabled: %s, Busy: %s, Pattern Match: %s (CHPIGN=0x%02lX)\r\n",
           (con & _DCH0CON_CHEN_MASK) ? "Yes" : "No", (con & _DCH0CON_CHBUSY_MASK) ? "Yes" : "No",
           (con & _DCH0CON_CHPIGNEN_MASK) ? "Enabled" : "Disabled",
           (unsigned long)((con & _DCH0CON_CHPIGN_MASK) >> _DCH0CON_CHPIGN_POSITION));
    printf("    SSA=0x%08lX SSIZ=0x%08lX SPTR=0x%08lX\r\n", (unsigned long)ssa, (unsigned long)ssiz,
           (unsigned long)sptr);
    printf("    DSA=0x%08lX DSIZ=0x%08lX DPTR=0x%08lX\r\n", (unsigned long)dsa, (unsigned long)dsiz,
           (unsigned long)dptr);
    printf("    CSIZ=0x%08lX CPTR=0x%08lX DAT=0x%04lX\r\n", (unsigned long)csiz,
           (unsigned long)cptr, (unsigned long)dat);
}

void printDMAStatus(void) {
    terminalTextAttributesReset();
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, BOLD_FONT);
    LOG_INFO("Direct Memory Access Controller Status:\r\n");
    terminalTextAttributes(DMACONbits.ON ? GREEN_COLOR : RED_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    DMA Controller: %s, Suspended: %s, Busy: %s\r\n", DMACONbits.ON ? "On" : "Off",
           DMACONbits.SUSPEND ? "Yes" : "No", DMACONbits.DMABUSY ? "Yes" : "No");
    terminalTextAttributes(GREEN_COLOR, BLACK_COLOR, NORMAL_FONT);
    printf("    Last Error: %s on Ch %u at 0x%08lX\r\n", DMASTATbits.RDWR ? "Read" : "Write",
           (unsigned)DMASTATbits.DMACH, (unsigned long)DMAADDR);
    printf("    DMA CRC: %s\r\n", DCRCCONbits.CRCEN ? "Enabled" : "Disabled");

    printDMAChannel(0u, DCH0CON, DCH0SSA, DCH0SSIZ, DCH0SPTR, DCH0DSA, DCH0DSIZ, DCH0DPTR, DCH0CSIZ,
                    DCH0CPTR, DCH0DAT);
    printDMAChannel(1u, DCH1CON, DCH1SSA, DCH1SSIZ, DCH1SPTR, DCH1DSA, DCH1DSIZ, DCH1DPTR, DCH1CSIZ,
                    DCH1CPTR, DCH1DAT);
    printDMAChannel(2u, DCH2CON, DCH2SSA, DCH2SSIZ, DCH2SPTR, DCH2DSA, DCH2DSIZ, DCH2DPTR, DCH2CSIZ,
                    DCH2CPTR, DCH2DAT);
    printDMAChannel(3u, DCH3CON, DCH3SSA, DCH3SSIZ, DCH3SPTR, DCH3DSA, DCH3DSIZ, DCH3DPTR, DCH3CSIZ,
                    DCH3CPTR, DCH3DAT);
    printDMAChannel(4u, DCH4CON, DCH4SSA, DCH4SSIZ, DCH4SPTR, DCH4DSA, DCH4DSIZ, DCH4DPTR, DCH4CSIZ,
                    DCH4CPTR, DCH4DAT);
    printDMAChannel(5u, DCH5CON, DCH5SSA, DCH5SSIZ, DCH5SPTR, DCH5DSA, DCH5DSIZ, DCH5DPTR, DCH5CSIZ,
                    DCH5CPTR, DCH5DAT);
    printDMAChannel(6u, DCH6CON, DCH6SSA, DCH6SSIZ, DCH6SPTR, DCH6DSA, DCH6DSIZ, DCH6DPTR, DCH6CSIZ,
                    DCH6CPTR, DCH6DAT);
    printDMAChannel(7u, DCH7CON, DCH7SSA, DCH7SSIZ, DCH7SPTR, DCH7DSA, DCH7DSIZ, DCH7DPTR, DCH7CSIZ,
                    DCH7CPTR, DCH7DAT);
    terminalTextAttributesReset();
}
