// base setting
#define PCC_BASE	(0x40065000)
#define PORTC_BASE	(0x4004B000)
#define PCC_PORTC 	*((volatile unsigned int*)(PCC_BASE + 0x12C))

#define CGC_BIT 30
#define MUX_BIT 8

// FTM setting
#define PCC_FTM0	*((volatile unsigned*)(PCC_BASE + 0xE0)) // FTM0 PCC

#define FTM0_BASE	(0x40038000) // FTM0 Base
#define FTM0_SC		*((volatile unsigned*)(FTM0_BASE + 0x0))
#define FTM0_MOD	*((volatile unsigned*)(FTM0_BASE + 0x8))
#define FTM0_CNTIN	*((volatile unsigned*)(FTM0_BASE + 0x4C))
#define FTM0_C3SC	*((volatile unsigned*)(FTM0_BASE + 0x24))
// CH3 Value Offset: 0x28
#define FTM0_C3V	*((volatile unsigned*)(FTM0_BASE + 0x28))

#define PWMEN1_BIT	19

#define	CLKS_BITS	3
#define PS_BITS		0
#define MSB_BIT		5
#define MSA_BIT		4
#define ELSB_BIT	3
#define ELSA_BIT	2
#define PCS_BITS	24

// PORTB setting for PWM
#define PORTC3		*((volatile unsigned int*)(PORTC_BASE + 0x0C))

#define GPIOD_BASE      (0x400FF0C0)
#define GPIOD_PCOR      *((volatile unsigned*)(GPIOD_BASE + 0x8))
#define GPIOD_PSOR      *((volatile unsigned*)(GPIOD_BASE + 0x4))
extern unsigned int buzzer_timer; // "uwave.c에 있는 저 변수 내가 쓸게"
#define PTD15	15

//port init for PWM accept pin
void port_init_PWM()
{
	PCC_PORTC = (1<<CGC_BIT);

	PORTC3 &= ~((0b111)<<MUX_BIT);
	PORTC3 |= ((0b010)<<MUX_BIT);
}

//PWM for buzzer
void FTM0_CH3_PWM()
{
	// FTM clock enable & clock setting
	PCC_FTM0 &= ~(1<<CGC_BIT);
	PCC_FTM0 &= ~((0b111)<<PCS_BITS);
	PCC_FTM0 |= ((0b010)<<PCS_BITS);
	PCC_FTM0 |= (1<<CGC_BIT);

	FTM0_SC	|= (1<<PWMEN1_BIT);
	FTM0_SC	&= ~((0b111)<<PS_BITS); // clock divide
	FTM0_SC	|= ((0b010)<<PS_BITS);

	FTM0_MOD = 40000 - 1;
	FTM0_CNTIN = 0;

	// FTM PWM mode setting
	FTM0_C3SC |= (1<<MSB_BIT);
	FTM0_C3SC |= (1<<ELSB_BIT);
	FTM0_C3SC |= (0<<ELSA_BIT);

	FTM0_C3V = 0;

	// external clock accept
	FTM0_SC |= ((0b01)<<CLKS_BITS);
}

void buzzer_control_logic(int mode) {
    // mode: 1(Lv4), 2(Lv3), 3(Lv2), 4(Lv1), 5(Danger)

    // buzzer_timer는 uWave 인터럽트에서 0~10까지 0.1초마다 자동으로 바뀝니다.
    // 따라서 여기서 while로 기다릴 필요가 없습니다.

    int threshold = 0;

    if (mode == 5) {
        // 위험: 계속 울림
        FTM0_C3V = 40000;
        GPIOD_PCOR |= (1u<<PTD15); // LED ON
        return;
    }
    else if (mode == 4) threshold = 8; // 느림
    else if (mode == 3) threshold = 6;
    else if (mode == 2) threshold = 4;
    else if (mode == 1) threshold = 2; // 빠름

    // 타이머 값에 따라 ON/OFF 결정 (PWM 듀티비 조절)
    if(buzzer_timer < threshold){
        FTM0_C3V = 40000;          // 소리 ON
        GPIOD_PCOR |= (1u<<PTD15); // LED ON
    }
    else {
        FTM0_C3V = 0;              // 소리 OFF
        GPIOD_PSOR |= (1u<<PTD15); // LED OFF
    }
}
