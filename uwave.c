/*
 * uwave.c
 *
 *  Created on: 2021. 12. 9.
 *      Author: JUNHO
 */

#include "uwave.h"

static unsigned int timer_cnt;
static unsigned int start_time;
static unsigned int end_time;
static unsigned int uwave_time;
static unsigned int distance;
unsigned int buzzer_timer;

void LPIT0_Ch1_IRQHandler(void)
{
	timer_cnt++;

	if(timer_cnt == 1)
	{
		/* Set TRIG Pin of uWave Sensor */
		GPIOC_PSOR |= (1<<PTC2);
	}
	else if(timer_cnt == 2)
	{
		/* Clear TRIG Pin of uWave Sensor */
		/* Transmit ultrasonic burst */
		GPIOC_PCOR |= (1<<PTC2);
	}
	else if(timer_cnt == 10000)
	{
		/* TRIG Period: 100ms */
		timer_cnt = 0;
		buzzer_timer++;
		if(buzzer_timer == 10){
			buzzer_timer = 0;
		}
	}

	LPIT_MSR |= (1<<TIF1_BIT);			/* Clear LPIT0 Ch1's ISF BIT */
}

void PORTB_IRQHandler(void)
{
	if((GPIOB_PDIR & (1<<PTB2)) != 0)	/* Rising edge */
	{
		start_time = timer_cnt*400 + (400 - LPIT_CVAL1);
	}
	else								/* Falling edge */
	{
		end_time = timer_cnt*400 + (400 - LPIT_CVAL1);

		uwave_time = end_time - start_time;		/* clock per 0.025us */
		distance = (uwave_time * 25) / 58000;	/* distance unit: cm */
	}

	PORTB_PCR2 |= (1<<ISF_BIT);			/* Clear ISF BIT */
}

void Port_Trig_Echo_init(void)
{
	/* Initialization for GPIO Output (uWave) */
	PCC_PORTB |= (1<<CGC_BIT);				/* Enable clocks to peripherals (PORT modules) */
											/* Enable clock to PORT B */

	PORTB_PCR2 &= ~((0b111)<<MUX_BITS);		/* PORT B2: MUX = Alternative1 (GPIO) */
	PORTB_PCR2 |= ((0b001)<<MUX_BITS);

	GPIOB_PDDR &= ~(1<<PTB2);				/* PORT B2: GPIO input */

	PORTB_PCR2 &= ~((0b1111)<<IRQC_BITS);	/* PORT B2 IRQC: Interrupt on either edge */
	PORTB_PCR2 |= ((0b1011)<<IRQC_BITS);

	PCC_PORTC |= (1<<CGC_BIT);				/* Enable clocks to peripherals (PORT modules) */
											/* Enable clock to PORT C */

	PORTC_PCR2 &= ~((0b111)<<MUX_BITS);		/* PORT C0: MUX = Alternative1 (GPIO) */
	PORTC_PCR2 |= ((0b001)<<MUX_BITS);

	GPIOC_PDDR |= (1<<PTC2);				/* PORT C0: GPIO output */
}

void NVIC_LPIT_Ch1_PortB_init(void)
{
	NVIC_ICPR1 |= ((1<<(49 % 32)) | (1<<(60 % 32)));
	NVIC_ISER1 |= ((1<<(49 % 32)) | (1<<(60 % 32)));
	NVIC_IPR49 = 10;
	NVIC_IPR60 = 11;
}

void LPIT_Ch1_init(void)
{
	/* LPIT Clocking */
	PCC_LPIT &= ~((0b111)<<PCS_BITS);
	PCC_LPIT |= ((0b110)<<PCS_BITS);		/* Clock Src = 6 (SPLL2_DIV2_CLK) */
	PCC_LPIT |= (1<<CGC_BIT);				/* Enable clk to LPIT0 regs */

	/* LPIT Initialization */
	LPIT_MCR |= (1<<M_CEN_BIT);				/* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

	LPIT_MIER |= (1<<TIE1_BIT);				/* TIE1=1: Timer Interrupt Enabled for Chan 1 */

	LPIT_TVAL1 = 400;						/* Chan 1 Timeout period: (400 clocks)/(40MHz) = 10us */

	LPIT_TCTRL1 &= ~((0b11)<<MODE_BITS);	/* MODE=0: 32 periodic counter mode */
	LPIT_TCTRL1 |= (1<<T_EN_BIT);			/* T_EN=1: Timer channel is enabled */
}

void uWave_init(void)
{
	Port_Trig_Echo_init();					/* Initialize uWave's Trig/Echo Pin */
	NVIC_LPIT_Ch1_PortB_init();				/* Enable desired interrupts and priorities */
	LPIT_Ch1_init();						/* Initialize LPIT Ch1 for 10us timeout */
}

unsigned int uWave_get_distance(void)
{
	return distance;
}
