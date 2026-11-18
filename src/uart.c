/*
 * uart.c
 *
 * Created: 15-01-2018 09:44:48
 *  Author: ltpe
 */


#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include "ProjectDefines.h"
#include "uart/uart.h"

// Ring buffer for characters received on UART0.
// The interrupt writes at Head, the main loop reads at Tail. The indexes are 8 bit,
// so they are read/written in one instruction and can be shared safely between the ISR and main.
static volatile char    RxBuffer[UART_RX_BUFFER_SIZE];
static volatile uint8_t RxHead = 0;
static volatile uint8_t RxTail = 0;

 void Uart0_Init(void)
 {
	 // Set baud rate
	 UBRR0L = (unsigned char)(MyUBRR & 0xff);
	 UBRR0H = (unsigned char)(MyUBRR>>8);
	 #ifdef UART_NORMAL_MODE
	 UCSR0A = 0x00;
	 #else
	 UCSR0A = 1<<U2X0; // Set *2 mode
	 #endif
	 UCSR0B = (1<<RXEN0) | (1<<TXEN0);  //0x18 , enable receive and transmit
	 UCSR0C =  (1<<UCSZ01) | (1<<UCSZ00); // 8 data bit 1 stop bit
	 __init_stdout(uart_putch); // printf() writes via uart_putch (UART0)
	 __init_stdin(uart_getch);  // scanf() reads via uart_getch (UART0)
 }

 void Enable_UART_Receive_Interrupt(void)
 {
	 UCSR0B |= (1 << RXCIE0); // Enable the USART Recieve Complete interrupt (USART_RXC)
 }

 void Disable_UART_Receive_Interupt(void)
 {
	UCSR0B &= ~(1 << RXCIE0); // Disable the USART Recieve Complete interrupt (USART_RXC)
 }

 void Uart0_PutChar(char ch)
 {
	 while( !(UCSR0A & (1<<UDRE0))) ; // Wait until the transmit register is empty
	 UDR0 = ch;
 }

 int uart_getch(FILE* stream)
 {
	 while( !(UCSR0A & (1<<RXC0)))  ; // do nothing but wait
	 return( UDR0);
 }

 int uart_putch(char ch, FILE* stream)
 {
	 Uart0_PutChar(ch);
	 return 0;
 }

 uint8_t Uart0_GetReceivedChar(char *ch)
 {
	 if (RxHead == RxTail)
	 {
		 return 0; // The buffer is empty
	 }
	 *ch = RxBuffer[RxTail];
	 RxTail = (RxTail + 1) & (UART_RX_BUFFER_SIZE - 1);
	 return 1;
 }

 ISR(USART0_RX_vect)
 {
	 char ReceivedByte = UDR0;

	 // Put the character in the ring buffer. The main loop passes it on to the state machine.
	 // If the buffer is full, the character is discarded.
	 uint8_t NextHead = (RxHead + 1) & (UART_RX_BUFFER_SIZE - 1);
	 if (NextHead != RxTail)
	 {
		 RxBuffer[RxHead] = ReceivedByte;
		 RxHead = NextHead;
	 }
}
