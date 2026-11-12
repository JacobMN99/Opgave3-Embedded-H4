/**
 * @file state_machine.c
 * @author jma
 * @date 2026-11-12
 * @brief Tilstandsmaskine der sætter/clearer én bit på en adresse modtaget fra PC'en
 *
 * Forløb:
 *   Modtag_Adresse                -> hex-adresse afsluttet med ':'  (fx 0x0025:)
 *   Modtag_Bit_Position_I_Adresse -> ét ciffer 0-7
 *   Modtag_Bit_Position_Vaerdi    -> 0 eller 1, bitten sættes/cleares, info udskrives
 * og så forfra i Modtag_Adresse.
 */
#include "state_machine/state_machine.h"

#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>

static Tilstand_t Tilstand;
static uint16_t   Adresse;       // Adressen der bygges op af de modtagne hex-cifre
static uint8_t    AntalCifre;    // Antal hex-cifre modtaget i adressen
static uint8_t    BitPosition;   // 0-7

// Returnerer værdien (0-15) af et hex-ciffer, eller -1 hvis tegnet ikke er et hex-ciffer
static int8_t HexCifferVaerdi(char ch)
{
    if (ch >= '0' && ch <= '9') return (int8_t)(ch - '0');
    if (ch >= 'A' && ch <= 'F') return (int8_t)(ch - 'A' + 10);
    if (ch >= 'a' && ch <= 'f') return (int8_t)(ch - 'a' + 10);
    return -1;
}

// Skifter tilstand og skriver på UART, hvilken tilstand programmet nu er i,
// og hvad brugeren skal indtaste.
static void SkiftTilstand(Tilstand_t NyTilstand)
{
    Tilstand = NyTilstand;
    printf("\r\n");

    switch (Tilstand)
    {
        case Modtag_Adresse:
            Adresse = 0;
            AntalCifre = 0;
            printf("Tilstand: Modtag_Adresse\r\n"
                   "Indtast adresse i hex afsluttet med '%c' (fx 0x0025%c)\r\n",
                   ADRESSE_SLUT_TEGN, ADRESSE_SLUT_TEGN);
            break;

        case Modtag_Bit_Position_I_Adresse:
            printf("Tilstand: Modtag_Bit_Position_I_Adresse\r\n"
                   "Indtast bit position (0-7)\r\n");
            break;

        case Modtag_Bit_Position_Vaerdi:
            printf("Tilstand: Modtag_Bit_Position_Vaerdi\r\n"
                   "Indtast bit vaerdi (0 eller 1)\r\n");
            break;
    }
}

// Tjekker om adressen må ændres: den skal ligge i I/O-området, og det må ikke være
// stakpointeren (SPL/SPH) eller statusregisteret (SREG), da programmet så går ned.
static uint8_t AdresseErTilladt(uint16_t Adr)
{
    if (Adr < MIN_ADRESSE || Adr > MAX_ADRESSE) return 0;
    if (Adr == _SFR_MEM_ADDR(SPL) || Adr == _SFR_MEM_ADDR(SPH) || Adr == _SFR_MEM_ADDR(SREG)) return 0;
    return 1;
}

// Skriver bitmønsteret som fx "0000 1111"
static void UdskrivBitmoenster(uint8_t Vaerdi)
{
    for (int8_t Bit = 7; Bit >= 0; Bit--)
    {
        putchar((Vaerdi & (1 << Bit)) ? '1' : '0');
        if (Bit == 4) putchar(' ');
    }
}

// Sætter (BitVaerdi = 1) eller clearer (BitVaerdi = 0) bitten på adressen og udskriver info.
static void SaetBitOgUdskriv(uint8_t BitVaerdi)
{
    // Pointeren peger på adressen modtaget fra PC'en. "volatile" fordi det er et
    // hardware-register, som compileren altid skal læse/skrive, og aldrig optimere væk.
    volatile uint8_t *pRegister = (volatile uint8_t *)Adresse;
    uint8_t BitMaske = (uint8_t)(1 << BitPosition);

    // Læs-ændr-skriv: kun den udpegede bit ændres, alle andre bits skrives tilbage uændret.
    // Interrupts slås kortvarigt fra, så et interrupt ikke kan ændre registeret midt i det.
    uint8_t GemtSREG = SREG;
    cli();
    if (BitVaerdi)
    {
        *pRegister |= BitMaske;              // Sæt bitten (OR med masken)
    }
    else
    {
        *pRegister &= (uint8_t)~BitMaske;    // Clear bitten (AND med den inverterede maske)
    }
    SREG = GemtSREG;

    // De 4 linjer med info
    printf("\r\n");
    printf("Adresse:      0x%04X\r\n", Adresse);
    printf("Bit position: %u\r\n", BitPosition);
    printf("Bit vaerdi:   %u\r\n", BitVaerdi);
    printf("Bitmoenster:  ");
    UdskrivBitmoenster(*pRegister);
    printf("\r\n");
}

void StateMachine_Init(void)
{
    SkiftTilstand(Modtag_Adresse);
}

void StateMachine_HandleChar(char ch)
{
    // Linjeskift og mellemrum ignoreres, så det er lige meget, om terminalprogrammet
    // sender CR/LF efter hver linje.
    if (ch == '\r' || ch == '\n' || ch == ' ')
    {
        return;
    }

    switch (Tilstand)
    {
        case Modtag_Adresse:
        {
            int8_t CifferVaerdi = HexCifferVaerdi(ch);

            if (ch == ADRESSE_SLUT_TEGN)
            {
                if (AntalCifre == 0)
                {
                    printf("\r\nFejl: ingen adresse modtaget");
                    SkiftTilstand(Modtag_Adresse);
                }
                else if (!AdresseErTilladt(Adresse))
                {
                    printf("\r\nFejl: adresse 0x%04X maa ikke aendres "
                           "(tilladt: 0x%04X-0x%04X, dog ikke SPL/SPH/SREG)",
                           Adresse, MIN_ADRESSE, MAX_ADRESSE);
                    SkiftTilstand(Modtag_Adresse);
                }
                else
                {
                    SkiftTilstand(Modtag_Bit_Position_I_Adresse);
                }
            }
            else if ((ch == 'x' || ch == 'X') && AntalCifre == 1 && Adresse == 0)
            {
                // "0x"-præfiks: nulstil, så de næste cifre er selve adressen
                AntalCifre = 0;
            }
            else if (CifferVaerdi >= 0 && AntalCifre < 4)
            {
                Adresse = (uint16_t)((Adresse << 4) | (uint8_t)CifferVaerdi);
                AntalCifre++;
            }
            else
            {
                printf("\r\nFejl: ugyldigt tegn i adressen (eller mere end 4 hex-cifre)");
                SkiftTilstand(Modtag_Adresse);
            }
            break;
        }

        case Modtag_Bit_Position_I_Adresse:
            if (ch >= '0' && ch <= '7')
            {
                BitPosition = (uint8_t)(ch - '0');
                SkiftTilstand(Modtag_Bit_Position_Vaerdi);
            }
            else
            {
                printf("\r\nFejl: bit position skal vaere 0-7");
                SkiftTilstand(Modtag_Adresse);
            }
            break;

        case Modtag_Bit_Position_Vaerdi:
            if (ch == '0' || ch == '1')
            {
                SaetBitOgUdskriv((uint8_t)(ch - '0'));
            }
            else
            {
                // Ugyldigt tegn: tilbage til Modtag_Adresse uden at ændre noget
                printf("\r\nFejl: bit vaerdi skal vaere 0 eller 1 - intet er aendret");
            }
            SkiftTilstand(Modtag_Adresse);
            break;
    }
}
