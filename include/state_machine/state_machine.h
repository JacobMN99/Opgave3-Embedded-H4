/**
 * @file state_machine.h
 * @author jma
 * @date 2026-11-12
 * @brief Tilstandsmaskine der sætter/clearer én bit på en adresse modtaget fra PC'en
 */
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>

// Tegnet der afslutter adressen, fx "0x0025:"
#define ADRESSE_SLUT_TEGN ':'

// Kun adresser i I/O-området (registre og udvidet I/O) må ændres.
// Under 0x0020 ligger CPU'ens arbejdsregistre (R0-R31), og over 0x00FF ligger RAM,
// hvor programmets egne variabler og stak ligger.
#define MIN_ADRESSE 0x0020
#define MAX_ADRESSE 0x00FF

// De tre tilstande programmet kan være i
typedef enum
{
    Modtag_Adresse,
    Modtag_Bit_Position_I_Adresse,
    Modtag_Bit_Position_Vaerdi
} Tilstand_t;

// Sætter maskinen i starttilstanden (Modtag_Adresse) og skriver det på UART.
void StateMachine_Init(void);

// Giver ét modtaget tegn til tilstandsmaskinen.
void StateMachine_HandleChar(char ch);

#endif // STATE_MACHINE_H
