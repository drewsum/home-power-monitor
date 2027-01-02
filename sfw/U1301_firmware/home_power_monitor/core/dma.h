/*
 * File:   dma.h
 *
 * Direct Memory Access (DMA) controller helpers and status reporting for
 * PIC32MZ2048EFM100-I/GJX (U1301).
 */

#ifndef _DMA_H
#define _DMA_H

#include <xc.h>

// Print controller and channel 0..7 status
void printDMAStatus(void);

#endif /* _DMA_H */
