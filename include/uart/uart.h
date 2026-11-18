/*
 * uart.h
 *
 * Created: 15-01-2018 09:45:07
 *  Author: ltpe
 *
 * Driver for UART0 on the ATmega328PB:
 *   UART0 (PD0 = RXD0, PD1 = TXD0) -> PC via the mEDBG virtual COM port
 */


#ifndef UART_H_
#define UART_H_

#include <stdio.h>
#include <stdint.h>
#include "ProjectDefines.h"  // F_CPU
#define BAUD 9600UL

// Size of the UART0 receive buffer. Must be a power of 2 (2, 4, 8, ..., 128),
// because the index wraps around using "& (size - 1)".
#define UART_RX_BUFFER_SIZE 64

#define UART_NORMAL_MODE
#ifdef UART_NORMAL_MODE
#define MyUBRR (unsigned int)(F_CPU/(16*BAUD) -1)   // normal mode
#else
#define MyUBRR (unsigned int)(F_CPU/(8*BAUD) -1)   // *2 mode
#endif

extern void Uart0_Init(void);               // 9600 baud, 8N1. printf() writes to UART0.
extern void Enable_UART_Receive_Interrupt(void);
extern void Disable_UART_Receive_Interupt(void);
extern void Uart0_PutChar(char ch);

// Fetches the next received character from the UART0 receive buffer.
// Returns 1 if there was a character (stored in *ch), otherwise 0.
extern uint8_t Uart0_GetReceivedChar(char *ch);

// Used by printf()/scanf() (stdout/stdin = UART0)
extern int uart_getch(FILE* stream);
extern int uart_putch(char ch, FILE* stream);

#endif /* UART_H_ */
