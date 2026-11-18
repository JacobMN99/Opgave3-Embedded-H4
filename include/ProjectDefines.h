/*
 * ProjectDefines.h
 *
 * Created: 15-01-2018 14:56:37
 *  Author: ltpe
 */

#ifndef PROJECTDEFINES_H_
#define PROJECTDEFINES_H_

#define F_CPU 16000000UL  // 16 MHz clock on the ATmega328PB Xplained Mini

#include <avr/io.h>
#include <avr/interrupt.h>

#if defined (_AVR_IOM168_H_) || defined (_AVR_IOM328P_H_)
#define USR0_Vect_Num USART_RX_vect

#endif

#if defined (_AVR_IOM2560_H_) || defined (_AVR_ATMEGA328PB_H_INCLUDED)
#define USR0_Vect_Num USART0_RX_vect

#endif

#define GreenLedBit		PORTB3
#define YellowLedBit    PORTB2
#define RedLedBit		PORTB1

#endif /* PROJECTDEFINES_H_ */
