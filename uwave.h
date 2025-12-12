/*
 * uwave.h
 *
 *  Created on: 2021. 12. 9.
 *      Author: JUNHO
 */

#ifndef UWAVE_H_
#define UWAVE_H_

// PCC Registers
#define PCC_BASE		(0x40065000)
#define PCC_LPIT		*((volatile unsigned*)(PCC_BASE + 0xDC))
#define PCC_PORTB		*((volatile unsigned*)(PCC_BASE + 0x128))
#define PCC_PORTC		*((volatile unsigned*)(PCC_BASE + 0x12C))

#define CGC_BIT			30
#define PCS_BITS		24

// LPIT Registers
#define LPIT_BASE		(0x40037000)
#define LPIT_MCR		*((volatile unsigned*)(LPIT_BASE + 0x8))
#define LPIT_MSR		*((volatile unsigned*)(LPIT_BASE + 0xC))
#define LPIT_MIER		*((volatile unsigned*)(LPIT_BASE + 0x10))
#define LPIT_TVAL1		*((volatile unsigned*)(LPIT_BASE + 0x30))
#define LPIT_CVAL1		*((volatile unsigned*)(LPIT_BASE + 0x34))
#define LPIT_TCTRL1		*((volatile unsigned*)(LPIT_BASE + 0x38))

#define M_CEN_BIT		0
#define TIF1_BIT		1
#define TIE1_BIT		1
#define MODE_BITS		2
#define T_EN_BIT		0

// NVIC Registers
#define NVIC_ISER_BASE	(0xE000E100)
#define NVIC_ISER1		*((volatile unsigned*)(NVIC_ISER_BASE + 0x4))

#define NVIC_ICPR_BASE	(0xE000E280)
#define NVIC_ICPR1		*((volatile unsigned*)(NVIC_ICPR_BASE + 0x4))

#define NVIC_IPR_BASE	(0xE000E400)
#define NVIC_IPR49		*((volatile unsigned char*)(NVIC_IPR_BASE + 0x31))
#define NVIC_IPR60		*((volatile unsigned char*)(NVIC_IPR_BASE + 0x3C))

// PORT Registers
#define PORTB_BASE		(0x4004A000)
#define PORTB_PCR2		*((volatile unsigned*)(PORTB_BASE + 0x8))

#define PORTC_BASE		(0x4004B000)
#define PORTC_PCR2		*((volatile unsigned*)(PORTC_BASE + 0x08))

#define ISF_BIT			24
#define IRQC_BITS		16
#define MUX_BITS		8

// GPIO Registers
#define GPIOB_BASE		(0x400FF040)
#define GPIOB_PSOR		*((volatile unsigned*)(GPIOB_BASE + 0x4))
#define GPIOB_PCOR		*((volatile unsigned*)(GPIOB_BASE + 0x8))
#define GPIOB_PDIR		*((volatile unsigned*)(GPIOB_BASE + 0x10))
#define GPIOB_PDDR		*((volatile unsigned*)(GPIOB_BASE + 0x14))

#define GPIOC_BASE		(0x400FF080)
#define GPIOC_PSOR		*((volatile unsigned*)(GPIOC_BASE + 0x4))
#define GPIOC_PCOR		*((volatile unsigned*)(GPIOC_BASE + 0x8))
#define GPIOC_PDDR		*((volatile unsigned*)(GPIOC_BASE + 0x14))

#define PTB2			2			// uWave ECHO
#define PTC2			2			// uWave TRIG


void uWave_init(void);
unsigned int uWave_get_distance(void);

#endif /* UWAVE_H_ */
