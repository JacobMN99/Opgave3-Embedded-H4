/**
 * @file main.c
 * @author jma
 * @date 2026-11-12
 * @brief Main function - Assignment 3: Pointers and bit operations
 */
#include "uart/uart.h"
#include "state_machine/state_machine.h"

#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>

int main(void) {
    char ch;

    // UART0 (mEDBG / PC): 9600 baud, 8N1. The receive interrupt puts the characters in a buffer.
    Uart0_Init();
    Enable_UART_Receive_Interrupt();

    // Enable global interrupts
    sei();

    printf("\r\nOpgave 3: Pointer og bit operationer\r\n");
    StateMachine_Init();

    while (1) {
        // Pass each received character on to the state machine
        while (Uart0_GetReceivedChar(&ch)) {
            // Echo printable characters so the user can see what was typed
            if (ch >= 0x20 && ch < 0x7F) {
                Uart0_PutChar(ch);
            }
            StateMachine_HandleChar(ch);
        }
    }
}
