/**
 * @file state_machine.h
 * @author jma
 * @date 2026-11-12
 * @brief State machine that sets/clears one bit at an address received from the PC
 */
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>

// Character that terminates the address, e.g. "0x0025:"
#define ADDRESS_END_CHAR ':'

// Only addresses in the I/O area (registers and extended I/O) may be modified.
// Below 0x0020 are the CPU's working registers (R0-R31), and above 0x00FF is RAM,
// which holds the program's own variables and stack.
#define MIN_ADDRESS 0x0020
#define MAX_ADDRESS 0x00FF

// The three states the program can be in
typedef enum
{
    Receive_Address,
    Receive_Bit_Position,
    Receive_Bit_Value
} State_t;

// Puts the machine in the initial state (Receive_Address) and prints it on the UART.
void StateMachine_Init(void);

// Passes one received character to the state machine.
void StateMachine_HandleChar(char ch);

#endif // STATE_MACHINE_H
