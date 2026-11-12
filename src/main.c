/**
 * @file main.c
 * @author jma
 * @date 2026-11-12
 * @brief Main function - Opgave 3: Pointer og bit operationer
 */
#include "uart/uart.h"
#include "state_machine/state_machine.h"

#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>

int main(void) {
    char ch;

    // UART0 (mEDBG / PC): 9600 baud, 8N1. Modtage-interruptet lægger tegnene i en buffer.
    Uart0_Init();
    Enable_UART_Receive_Interrupt();

    // Aktivér globale interrupts
    sei();

    printf("\r\nOpgave 3: Pointer og bit operationer\r\n");
    StateMachine_Init();

    while (1) {
        // Giv hvert modtaget tegn videre til tilstandsmaskinen
        while (Uart0_GetReceivedChar(&ch)) {
            // Echo synlige tegn, så man kan se hvad man har tastet
            if (ch >= 0x20 && ch < 0x7F) {
                Uart0_PutChar(ch);
            }
            StateMachine_HandleChar(ch);
        }
    }
}
