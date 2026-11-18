/**
 * @file state_machine.c
 * @author jma
 * @date 2026-11-12
 * @brief State machine that sets/clears one bit at an address received from the PC
 *
 * Flow:
 *   Receive_Address      -> hex address terminated by ':'  (e.g. 0x0025:)
 *   Receive_Bit_Position -> one digit 0-7
 *   Receive_Bit_Value    -> 0 or 1, the bit is set/cleared and info is printed
 * then back to Receive_Address.
 */
#include "state_machine/state_machine.h"

#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>

static State_t  CurrentState;
static uint16_t Address;       // Address built up from the received hex digits
static uint8_t  DigitCount;    // Number of hex digits received in the address
static uint8_t  BitPosition;   // 0-7

// Returns the value (0-15) of a hex digit, or -1 if the character is not a hex digit
static int8_t HexDigitValue(char ch)
{
    if (ch >= '0' && ch <= '9') return (int8_t)(ch - '0');
    if (ch >= 'A' && ch <= 'F') return (int8_t)(ch - 'A' + 10);
    if (ch >= 'a' && ch <= 'f') return (int8_t)(ch - 'a' + 10);
    return -1;
}

// Changes state and prints on the UART which state the program is now in,
// and what the user should enter.
static void ChangeState(State_t NewState)
{
    CurrentState = NewState;
    printf("\r\n");

    switch (CurrentState)
    {
        case Receive_Address:
            Address = 0;
            DigitCount = 0;
            printf("Tilstand: Modtag_Adresse\r\n"
                   "Indtast adresse i hex afsluttet med '%c' (fx 0x0025%c)\r\n",
                   ADDRESS_END_CHAR, ADDRESS_END_CHAR);
            break;

        case Receive_Bit_Position:
            printf("Tilstand: Modtag_Bit_Position_I_Adresse\r\n"
                   "Indtast bit position (0-7)\r\n");
            break;

        case Receive_Bit_Value:
            printf("Tilstand: Modtag_Bit_Position_Vaerdi\r\n"
                   "Indtast bit vaerdi (0 eller 1)\r\n");
            break;
    }
}

// Checks whether the address may be modified: it must be in the I/O area, and it must not be
// the stack pointer (SPL/SPH) or the status register (SREG), since that would crash the program.
static uint8_t IsAddressAllowed(uint16_t Addr)
{
    if (Addr < MIN_ADDRESS || Addr > MAX_ADDRESS) return 0;
    if (Addr == _SFR_MEM_ADDR(SPL) || Addr == _SFR_MEM_ADDR(SPH) || Addr == _SFR_MEM_ADDR(SREG)) return 0;
    return 1;
}

// Prints the bit pattern as e.g. "0000 1111"
static void PrintBitPattern(uint8_t Value)
{
    for (int8_t Bit = 7; Bit >= 0; Bit--)
    {
        putchar((Value & (1 << Bit)) ? '1' : '0');
        if (Bit == 4) putchar(' ');
    }
}

// Sets (BitValue = 1) or clears (BitValue = 0) the bit at the address and prints info.
static void SetBitAndPrint(uint8_t BitValue)
{
    // The pointer points to the address received from the PC. "volatile" because it is a
    // hardware register that the compiler must always read/write and never optimize away.
    volatile uint8_t *pRegister = (volatile uint8_t *)Address;
    uint8_t BitMask = (uint8_t)(1 << BitPosition);

    // Read-modify-write: only the selected bit is changed, all other bits are written back unchanged.
    // Interrupts are briefly disabled so an interrupt cannot change the register in the middle of it.
    uint8_t SavedSREG = SREG;
    cli();
    if (BitValue)
    {
        *pRegister |= BitMask;              // Set the bit (OR with the mask)
    }
    else
    {
        *pRegister &= (uint8_t)~BitMask;    // Clear the bit (AND with the inverted mask)
    }
    SREG = SavedSREG;

    // The 4 lines of info
    printf("\r\n");
    printf("Adresse:      0x%04X\r\n", Address);
    printf("Bit position: %u\r\n", BitPosition);
    printf("Bit vaerdi:   %u\r\n", BitValue);
    printf("Bitmoenster:  ");
    PrintBitPattern(*pRegister);
    printf("\r\n");
}

void StateMachine_Init(void)
{
    ChangeState(Receive_Address);
}

void StateMachine_HandleChar(char ch)
{
    // Line breaks and spaces are ignored, so it does not matter whether the terminal program
    // sends CR/LF after each line.
    if (ch == '\r' || ch == '\n' || ch == ' ')
    {
        return;
    }

    switch (CurrentState)
    {
        case Receive_Address:
        {
            int8_t DigitValue = HexDigitValue(ch);

            if (ch == ADDRESS_END_CHAR)
            {
                if (DigitCount == 0)
                {
                    printf("\r\nFejl: ingen adresse modtaget");
                    ChangeState(Receive_Address);
                }
                else if (!IsAddressAllowed(Address))
                {
                    printf("\r\nFejl: adresse 0x%04X maa ikke aendres "
                           "(tilladt: 0x%04X-0x%04X, dog ikke SPL/SPH/SREG)",
                           Address, MIN_ADDRESS, MAX_ADDRESS);
                    ChangeState(Receive_Address);
                }
                else
                {
                    ChangeState(Receive_Bit_Position);
                }
            }
            else if ((ch == 'x' || ch == 'X') && DigitCount == 1 && Address == 0)
            {
                // "0x" prefix: reset so the following digits are the address itself
                DigitCount = 0;
            }
            else if (DigitValue >= 0 && DigitCount < 4)
            {
                Address = (uint16_t)((Address << 4) | (uint8_t)DigitValue);
                DigitCount++;
            }
            else
            {
                printf("\r\nFejl: ugyldigt tegn i adressen (eller mere end 4 hex-cifre)");
                ChangeState(Receive_Address);
            }
            break;
        }

        case Receive_Bit_Position:
            if (ch >= '0' && ch <= '7')
            {
                BitPosition = (uint8_t)(ch - '0');
                ChangeState(Receive_Bit_Value);
            }
            else
            {
                printf("\r\nFejl: bit position skal vaere 0-7");
                ChangeState(Receive_Address);
            }
            break;

        case Receive_Bit_Value:
            if (ch == '0' || ch == '1')
            {
                SetBitAndPrint((uint8_t)(ch - '0'));
            }
            else
            {
                // Invalid character: back to Receive_Address without changing anything
                printf("\r\nFejl: bit vaerdi skal vaere 0 eller 1 - intet er aendret");
            }
            ChangeState(Receive_Address);
            break;
    }
}
