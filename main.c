/*
 * main.c
 * Integrated System: Motor, uWave, Buzzer, LCD, Window, Wiper, Light
 */

#include "S32K144.h"
#include <stdint.h>
#include <stdio.h>          // sprintf 사용을 위해 추가
#include "clocks_and_modes.h"
#include "uwave.h"
#include "motor_driver.h"
#include "lcd.h"            // [추가] LCD 헤더

/* ========================================== */
/* 레지스터 정의 (Motor Driver와 통일) */
/* ========================================== */
#define PCC_BASE_ADDR_MAIN   (0x40065000u)
#define PORTD_BASE_MAIN      (0x4004C000u)
#define GPIOD_BASE_MAIN      (0x400FF0C0u)

#define PCC_BASE        (0x40065000)
#define PCC_FTM0        *((volatile unsigned*)(PCC_BASE + 0xE0))
#define PCC_PORTA       *((volatile unsigned*)(PCC_BASE + 0x124))
#define PCC_PORTC       *((volatile unsigned*)(PCC_BASE + 0x12C))
#define PCC_PORTD       *((volatile unsigned*)(PCC_BASE + 0x130))
#define PCC_ADC0        *((volatile unsigned*)(PCC_BASE + 0xEC))

#define PTD15  15

#define CGC_BIT         30
#define PCS_BITS        24


/* 외부 변수 */
extern unsigned int buzzer_timer; // uwave.c에서 0.1초마다 증가시키는 변수
extern void port_init_PWM();
extern void FTM0_CH3_PWM();
int distance;

/* 함수 선언 */
void buzzer_control_logic(int mode);
void Update_LCD_Message_Safe(int state, int dist_cm);

/* ... (기존 초기화 함수들 SOSC, PORT, ADC 등은 그대로 유지) ... */
/* 코드가 길어지므로 main과 로직 위주로 작성합니다 */

/* =============================================================== */
/* [핵심 1] 딜레이 없는 부저 제어 함수 */
/* while 루프를 모두 제거하고, 현재 buzzer_timer 값만 확인합니다. */
/* =============================================================== */

/* =============================================================== */
/* [핵심 2] LCD 갱신 최적화 */
/* 상태가 바뀌었을 때만 LCD를 지우고 다시 씁니다. */
/* =============================================================== */
static int prev_state = -1;
static int lcd_update_cnt = 0;

void Update_LCD_Message_Safe(int state, int dist_cm) {
    char buffer[17];

    // 1. 상태 메시지 (Danger/Safe 등)는 상태가 변했을 때만 갱신
    if (state != prev_state) {
        LCD_Clear(); // 이 함수가 느리므로 가급적 적게 호출해야 함
        if (state == 0) LCD_Print("DANGER! STOP");
        else if (state == 5) LCD_Print("SAFE DRIVE");
        else {
            sprintf(buffer, "WARNING! Lv%d", 5 - state);
            LCD_Print(buffer);
        }
        prev_state = state;
    }

    // 2. 거리 숫자는 매번 갱신하면 느려지므로, 루프 200번에 한 번만 갱신
    lcd_update_cnt++;
    if (lcd_update_cnt > 200) {
        lcd_update_cnt = 0;
        LCD_Set_Cursor(1, 0);
        sprintf(buffer, "Dist: %3d cm", dist_cm);
        LCD_Print(buffer);
    }
}



/* ---------------- PORT BASE ---------------- */
#define PORTA_BASE      (0x40049000)
#define PORTC_BASE      (0x4004B000)
#define PORTD_BASE      (0x4004C000)

/* Servo Switch */
#define PORTA_PCR2      *((volatile unsigned*)(PORTA_BASE + 0x8))

/* Window Switches */
#define PORTA_PCR3      *((volatile unsigned*)(PORTA_BASE + 0xC))
#define PORTC_PCR12     *((volatile unsigned*)(PORTC_BASE + 0x30))

/* ADC / LED pins on PORTC (PTC1 ADC, PTC7 LED) */
#define PORTC_PCR1      *((volatile unsigned*)(PORTC_BASE + 0x04)) // ADC (PTC1)
#define PORTC_PCR7      *((volatile unsigned*)(PORTC_BASE + 0x1C)) // LED (PTC7)

/* Step Motor Pins */
#define PORTD_PCR0      *((volatile unsigned*)(PORTD_BASE + 0x0))
#define PORTD_PCR1      *((volatile unsigned*)(PORTD_BASE + 0x4))
#define PORTD_PCR2      *((volatile unsigned*)(PORTD_BASE + 0x8))
#define PORTD_PCR3      *((volatile unsigned*)(PORTD_BASE + 0xC))

/* Servo PWM */
#define PORTD_PCR16     *((volatile unsigned*)(PORTD_BASE + 0x40))

#define MUX_BITS        8
#define IRQC_BITS       16
#define ISF_BIT         24

/* ---------------- GPIO ---------------- */
#define GPIOA_BASE      (0x400FF000)
#define GPIOC_BASE      (0x400FF080)
#define GPIOD_BASE      (0x400FF0C0)

#define GPIOA_PDIR      *((volatile unsigned*)(GPIOA_BASE + 0x10))
#define GPIOC_PDIR      *((volatile unsigned*)(GPIOC_BASE + 0x10))
#define GPIOA_PDDR      *((volatile unsigned*)(GPIOA_BASE + 0x14))
#define GPIOC_PDDR      *((volatile unsigned*)(GPIOC_BASE + 0x14))

#define GPIOD_PDDR      *((volatile unsigned*)(GPIOD_BASE + 0x14))
#define GPIOD_PSOR      *((volatile unsigned*)(GPIOD_BASE + 0x4))
#define GPIOD_PCOR      *((volatile unsigned*)(GPIOD_BASE + 0x8))

/* GPIOC set/clear/toggle for LED */
#define GPIOC_PSOR      *((volatile unsigned*)(GPIOC_BASE + 0x4))
#define GPIOC_PCOR      *((volatile unsigned*)(GPIOC_BASE + 0x8))
#define GPIOC_PTOR      *((volatile unsigned*)(GPIOC_BASE + 0xC))

/* ---------------- FTM0 ---------------- */
#define FTM0_BASE       (0x40038000)
#define FTM0_SC         *((volatile unsigned*)(FTM0_BASE + 0x0))
#define FTM0_MOD        *((volatile unsigned*)(FTM0_BASE + 0x8))
#define FTM0_C1SC       *((volatile unsigned*)(FTM0_BASE + 0x14))
#define FTM0_C1V        *((volatile unsigned*)(FTM0_BASE + 0x18))
#define FTM0_CNTIN      *((volatile unsigned*)(FTM0_BASE + 0x4C))

#define PWMEN1_BIT      17
#define CLKS_BITS       3
#define PS_BITS         0
#define MSB_BIT         5
#define ELSB_BIT        3
#define ELSA_BIT        2

/* ---------------- NVIC ---------------- */
#define NVIC_ISER_BASE  (0xE000E100)
#define NVIC_ISER1      *((volatile unsigned int*)(NVIC_ISER_BASE + 0x4))
#define NVIC_ICPR_BASE  (0xE000E280)
#define NVIC_ICPR1      *((volatile unsigned int*)(NVIC_ICPR_BASE + 0x4))
#define NVIC_IPR_BASE   (0xE000E400)
#define NVIC_IPR59      *((volatile unsigned char*)(NVIC_IPR_BASE + 0x3B))

/* ---------------- ADC0 ---------------- */
#define ADC0_BASE       (0x4003B000)
#define ADC0_SC1A       *((volatile unsigned*)(ADC0_BASE + 0x00))
#define ADC0_CFG1       *((volatile unsigned*)(ADC0_BASE + 0x40))
#define ADC0_CFG2       *((volatile unsigned*)(ADC0_BASE + 0x44))
#define ADC0_RA         *((volatile unsigned*)(ADC0_BASE + 0x48))
#define ADC0_SC2        *((volatile unsigned*)(ADC0_BASE + 0x90))
#define ADC0_SC3        *((volatile unsigned*)(ADC0_BASE + 0x94))

#define ADCH_BITS       0
#define COCO_BIT        7
#define MODE_BITS       2
#define ADIV_BITS       5
#define SMPLTS_BITS     0
#define ADTRG_BIT       6

/* ADC 채널: PTC1 핀은 ADC0_SE9 (채널 9번) */
#define ADC0_SE9        9

#define PTC1            1   // 조도 센서 (ADC Input)
#define PTC7            7   // LED (Output)

#define THRESHOLD_DARK   1500

volatile int g_wiper_on = 0;

/* 함수 선언 */
void SOSC_init_8MHz(void);
void SPLL_init_160MHz(void);
void NormalRUNmode_80MHz(void);
void PORT_init(void);
void FTM0_Servo_Init(void);
void NVIC_init_IRQs(void);
void delay_ms(volatile int ms);

/* ADC/Light */
void ADC0_init(void);
void adc_start(void);
uint32_t read_adc_chx(void);
void Action_Light_Control(void);

/* Step Motor Functions */
void Motor_Stop(void);
void Window_UP(void);
void Window_DOWN(void);

/* Helper Macros */
#define REG32_MAIN(addr)     (*(volatile uint32_t*)(addr))

/* PCC & PORT & GPIO */
#define PCC_PORTD_MAIN       REG32_MAIN(PCC_BASE_ADDR_MAIN + 0x130)
#define PORTD_PCR15          REG32_MAIN(PORTD_BASE_MAIN + 0x3C) /* PTD15 PCR */

#define GPIOD_PSOR           REG32_MAIN(GPIOD_BASE_MAIN + 0x04)
#define GPIOD_PCOR           REG32_MAIN(GPIOD_BASE_MAIN + 0x08)
#define GPIOD_PDDR           REG32_MAIN(GPIOD_BASE_MAIN + 0x14)

/* FTM0 (Buzzer) */
#define FTM0_BASE	(0x40038000)
#define FTM0_C3V	*((volatile unsigned*)(FTM0_BASE + 0x28))

/* LED Pin Definition */
#define PTD15 15

extern void port_init_PWM();
extern void FTM0_CH3_PWM();
extern unsigned int buzzer_timer;
int distance;

/* 부저 함수 선언 */
void buzzerVersion1();
void buzzerVersion2();
void buzzerVersion3();
void buzzerVersion4();
void buzzerVersion5();

/* [추가] LCD 상태 관리를 위한 변수 */
static int prev_range_state = -1;
// state: 0(Danger), 1(Lv4), 2(Lv3), 3(Lv2), 4(Lv1), 5(Safe)

/* =============================================================== */
/* 구현부 */
/* =============================================================== */

void PORT_init(void)
{
    PCC_PORTA |= (1<<CGC_BIT);
    PCC_PORTC |= (1<<CGC_BIT);
    PCC_PORTD |= (1<<CGC_BIT);

    /* Servo Switch (INTERRUPT) - PORTA2 */
    PORTA_PCR2 &= ~((0b111)<<MUX_BITS);
    PORTA_PCR2 |= ((0b001)<<MUX_BITS);    // GPIO
    PORTA_PCR2 &= ~((0b1111)<<IRQC_BITS);
    PORTA_PCR2 |= ((0b1010)<<IRQC_BITS);  // Falling Edge
    GPIOA_PDDR &= ~(1<<2);

    /* Step Motor Switch (UP) - PORTA3 */
    PORTA_PCR3 &= ~((0b111)<<MUX_BITS);
    PORTA_PCR3 |= ((0b001)<<MUX_BITS);    // GPIO
    PORTA_PCR3 |= (1<<1) | (1<<0);        // Pullup
    GPIOA_PDDR &= ~(1<<3);

    /* Step Motor Switch (DOWN) - PTC12 */
    PORTC_PCR12 &= ~((0b111)<<MUX_BITS);
    PORTC_PCR12 |= ((0b001)<<MUX_BITS);   // GPIO
    PORTC_PCR12 |= (1<<1) | (1<<0);
    GPIOC_PDDR &= ~(1<<12);

    /* ADC pin PTC1 설정 (Analog, mux 0) */
    PORTC_PCR1 &= ~((0b111)<<MUX_BITS);   // ALT0 = analog

    /* LED PTC7 설정 (GPIO) */
    PORTC_PCR7  &= ~((0b111)<<MUX_BITS);
    PORTC_PCR7  |=  (1<<MUX_BITS); // ALT1 = GPIO

    /* Step Motor Outputs (PTD0..3) */
    PORTD_PCR0 |= (1<<MUX_BITS);
    PORTD_PCR1 |= (1<<MUX_BITS);
    PORTD_PCR2 |= (1<<MUX_BITS);
    PORTD_PCR3 |= (1<<MUX_BITS);
    GPIOD_PDDR |= (1<<0)|(1<<1)|(1<<2)|(1<<3);

    /* Servo Motor PWM pin (PTD16) */
    PORTD_PCR16 &= ~((0b111)<<MUX_BITS);
    PORTD_PCR16 |= ((0b010)<<MUX_BITS);  // ALT2 = FTM0_CH1

    /* LED direction (output) */
    GPIOC_PDDR |= (1<<PTC7);

    /* LED 초기값 (OFF) */
    GPIOC_PSOR |= (1<<PTC7);
}

void FTM0_Servo_Init(void)
{
    PCC_FTM0 &= ~(1<<CGC_BIT);
    PCC_FTM0 &= ~((0b111)<<PCS_BITS);
    PCC_FTM0 |= ((0b010)<<PCS_BITS);
    PCC_FTM0 |= (1<<CGC_BIT);

    FTM0_SC |= (1<<PWMEN1_BIT);          // PWM enable for channel1
    FTM0_SC &= ~((0b111)<<PS_BITS);
    FTM0_SC |= ((0b011)<<PS_BITS);       // prescaler

    FTM0_MOD = 20000 - 1;                // period
    FTM0_CNTIN = 0;

    FTM0_C1SC |= (1<<MSB_BIT) | (1<<ELSB_BIT); // Edge aligned PWM high-true
    FTM0_C1SC &= ~(1<<ELSA_BIT);

    FTM0_C1V = 1500;                     // neutral

    FTM0_SC |= ((0b11)<<CLKS_BITS);      // system clock
}

void NVIC_init_IRQs(void)
{
    NVIC_ICPR1 |= (1 << (59 % 32));
    NVIC_ISER1 |= (1 << (59 % 32));
    NVIC_IPR59 = 5;
}

void PORTA_IRQHandler(void)
{
    if (PORTA_PCR2 & (1<<ISF_BIT))
    {
        PORTA_PCR2 |= (1<<ISF_BIT);  // clear flag
        g_wiper_on ^= 1;             // toggle
    }
}

void delay_ms(volatile int ms)
{
    volatile int i;
    while(ms--) { for(i=0; i<4000; i++); }
}

/* ---------------- Step Motor ---------------- */
void Motor_Stop(void)
{
    GPIOD_PCOR |= (1<<0)|(1<<1)|(1<<2)|(1<<3);
}

void Window_UP(void)
{
    GPIOD_PSOR |= (1<<0); GPIOD_PCOR |= (1<<1)|(1<<2)|(1<<3); delay_ms(10);
    GPIOD_PSOR |= (1<<1); GPIOD_PCOR |= (1<<0)|(1<<2)|(1<<3); delay_ms(10);
    GPIOD_PSOR |= (1<<2); GPIOD_PCOR |= (1<<0)|(1<<1)|(1<<3); delay_ms(10);
    GPIOD_PSOR |= (1<<3); GPIOD_PCOR |= (1<<0)|(1<<1)|(1<<2); delay_ms(10);
}

void Window_DOWN(void)
{
    GPIOD_PSOR |= (1<<3); GPIOD_PCOR |= (1<<0)|(1<<1)|(1<<2); delay_ms(10);
    GPIOD_PSOR |= (1<<2); GPIOD_PCOR |= (1<<0)|(1<<1)|(1<<3); delay_ms(10);
    GPIOD_PSOR |= (1<<1); GPIOD_PCOR |= (1<<0)|(1<<2)|(1<<3); delay_ms(10);
    GPIOD_PSOR |= (1<<0); GPIOD_PCOR |= (1<<1)|(1<<2)|(1<<3); delay_ms(10);
}

/* ---------------- ADC ---------------- */
void ADC0_init(void)
{
    PCC_ADC0 &= ~(1<<CGC_BIT);
    PCC_ADC0 &= ~((0b111)<<PCS_BITS);
    PCC_ADC0 |= ((0b001)<<PCS_BITS); // select clock
    PCC_ADC0 |=  (1<<CGC_BIT);

    ADC0_SC1A |= ((0b111111)<<ADCH_BITS); // disable channel

    ADC0_CFG1 &= ~((0b11)<<ADIV_BITS);
    ADC0_CFG1 |=  ((0b01)<<MODE_BITS);    // 12-bit mode

    ADC0_CFG2 &= ~(255<<SMPLTS_BITS);
    ADC0_CFG2 |=  (12<<SMPLTS_BITS);      // sample time

    ADC0_SC2 &= ~(1<<ADTRG_BIT);          // software trigger
}

void adc_start(void)
{
    ADC0_SC1A &= ~((0b111111) << ADCH_BITS);
    ADC0_SC1A |= (ADC0_SE9 << ADCH_BITS); // start conversion on SE9 (PTC1)
}

uint32_t read_adc_chx(void)
{
    while((ADC0_SC1A & (1<<COCO_BIT)) == 0) { }
    return ADC0_RA;
}

void Action_Light_Control(void)
{
    uint32_t adcResult;
    adc_start();
    adcResult = read_adc_chx();

    if(adcResult < THRESHOLD_DARK) {
        GPIOC_PCOR = (1<<PTC7); // LED ON
    }
    else {
        GPIOC_PSOR = (1<<PTC7); // LED OFF
    }
}

void Action_Window_Control(void)
{
    if (!(GPIOA_PDIR & (1<<3)))       // UP 버튼 (PTA3)
    {
        Window_UP();
    }
    else if (!(GPIOC_PDIR & (1<<12))) // DOWN 버튼 (PTC12)
    {
        Window_DOWN();
    }
    else
    {
        Motor_Stop();
    }
}

void Action_Wiper_Control(void)
{
    static int wiper_timer_cnt = 0;
    static int wiper_position = 0;

    if (g_wiper_on == 1)
    {
        wiper_timer_cnt++;
        if (wiper_timer_cnt > 100)
        {
            wiper_timer_cnt = 0;
            if (wiper_position == 0) {
                FTM0_C1V = 2400; // 180도
                wiper_position = 1;
            } else {
                FTM0_C1V = 600;  // 0도
                wiper_position = 0;
            }
        }
    }
    else
    {
        FTM0_C1V = 600;
        wiper_timer_cnt = 0;
        wiper_position = 0;
    }
}

void led_init(void) {
    PCC_PORTD_MAIN |= (1u << 30);
    PORTD_PCR15 &= ~(0x7u << 8); // Clear MUX
    PORTD_PCR15 |= (1u << 8);    // Set MUX to GPIO
    GPIOD_PDDR |= (1u << PTD15);
    GPIOD_PSOR |= (1u << PTD15); // OFF
}

/* [추가] LCD 메시지 업데이트 함수 (깜빡임 방지용) */
void Update_LCD_Message(int state, int dist_cm) {
    char buffer[17];

    // 상태가 변했을 때만 전체 지우고 다시 쓰기 (속도 최적화)
    if (state != prev_range_state) {
        LCD_Clear();
        if (state == 0) {
            LCD_Print("DANGER! STOP");
        } else if (state == 5) {
            LCD_Print("SAFE DRIVE");
        } else {
            sprintf(buffer, "WARNING! Lv%d", 5 - state); // Lv4 ~ Lv1
            LCD_Print(buffer);
        }
        prev_range_state = state;
    }

    // 거리 정보는 두 번째 줄에 매번 갱신 (커서만 이동)
    LCD_Set_Cursor(1, 0);
    sprintf(buffer, "Dist: %3d cm", dist_cm);
    LCD_Print(buffer);
}

int main(void) {
    uint32_t adc_val = 0;
    uint32_t motor_duty = 0;
    uint32_t speed_kmh = 0;

    int current_state = 5; // 0:Danger, 1~4:Warn, 5:Safe

    /* 초기화 */
    SOSC_init_8MHz();
    SPLL_init_160MHz();
    NormalRUNmode_80MHz();

    port_init_PWM();
    FTM0_CH3_PWM();
    uWave_init();
    PORT_init();
    FTM0_Servo_Init();
    NVIC_init_IRQs();
    ADC0_init();

    Motor_Display_Init();
    led_init();
    LCD_Init();

    LCD_Print("System Ready");

    /* * [슈퍼 루프 시작]
     * 여기에는 delay_ms()와 같은 멈추는 함수가 절대 있으면 안 됩니다.
     */
    for(;;) {
        /* --------------------------------------------------------
         * 1. 디스플레이 갱신 (가장 중요, 매 루프 실행)
         * -------------------------------------------------------- */
        Display_Update_Loop();

        /* --------------------------------------------------------
         * 2. 센서 데이터 확보 (인터럽트 변수 읽기)
         * -------------------------------------------------------- */
        distance = uWave_get_distance();

        /* --------------------------------------------------------
         * 3. 기능 수행 (Non-blocking)
         * -------------------------------------------------------- */
        Action_Light_Control();
        Action_Window_Control();
        Action_Wiper_Control();

        // VR 읽기
        adc_val = ADC_Read_VR();
        motor_duty = (adc_val * 16000) / 4095;
        speed_kmh = (adc_val * 200) / 4095;

        /* --------------------------------------------------------
         * 4. 상태 판단 로직
         * -------------------------------------------------------- */
        if(distance > 0 && distance < 10) {
            current_state = 0; // Danger
        }
        else if(distance >= 10 && distance < 20) current_state = 1;
        else if(distance >= 20 && distance < 30) current_state = 2;
        else if(distance >= 30 && distance < 40) current_state = 3;
        else if(distance >= 40 && distance <= 50) current_state = 4;
        else current_state = 5; // Safe

        /* --------------------------------------------------------
         * 5. 액추에이터 제어 (부저/모터/LCD)
         * -------------------------------------------------------- */

        // (A) 모터/속도 표시
        if (current_state == 0) {
            Motor_Set_Duty(0);
            Set_Display_Speed(0);
        } else {
            Motor_Set_Duty(motor_duty);
            Set_Display_Speed(speed_kmh);
        }

        // (B) 부저 제어 (새로 만든 Non-blocking 함수 사용)
        if (current_state == 5) {
             FTM0_C3V = 0; // Off
             GPIOD_PSOR |= (1u<<PTD15);
        } else {
             // current_state가 1~4일 때 타이머에 맞춰 소리냄
             buzzer_control_logic(current_state);
        }

        // (C) LCD 갱신 (내부적으로 속도 조절됨)
        Update_LCD_Message_Safe(current_state, distance);

        /* --------------------------------------------------------
         * 6. 루프 속도 미세 조정
         * 7-Seg 밝기를 위해 아주 짧은 지연은 괜찮습니다 (약 1~2ms)
         * -------------------------------------------------------- */
        for(volatile int i=0; i<1000; i++);
    }
}

/* =============================================================== */
/* Buzzer Logic (with 7-Seg Refresh) */
/* =============================================================== */

void buzzerVersion1(){
	while(buzzer_timer < 2){
		FTM0_C3V = 40000;
		GPIOD_PCOR |= (1u<<PTD15); // LED ON
		distance = uWave_get_distance();
        Display_Update_Loop();
        for(volatile int i=0; i<1000; i++);
	}
	while(buzzer_timer >= 2){
		FTM0_C3V = 0;
		GPIOD_PSOR |= (1u<<PTD15); // LED OFF
		distance = uWave_get_distance();
        Display_Update_Loop();
        for(volatile int i=0; i<1000; i++);
	}
}

void buzzerVersion2(){
	while(buzzer_timer < 4){
		FTM0_C3V = 40000;
		GPIOD_PCOR |= (1u<<PTD15);
		distance = uWave_get_distance();
        Display_Update_Loop();
        for(volatile int i=0; i<1000; i++);
	}
	while(buzzer_timer >= 4){
		FTM0_C3V = 0;
		GPIOD_PSOR |= (1u<<PTD15);
		distance = uWave_get_distance();
        Display_Update_Loop();
        for(volatile int i=0; i<1000; i++);
	}
}

void buzzerVersion3(){
	while(buzzer_timer < 6){
		FTM0_C3V = 40000;
		GPIOD_PCOR |= (1u<<PTD15);
		distance = uWave_get_distance();
        Display_Update_Loop();
        for(volatile int i=0; i<1000; i++);
	}
	while(buzzer_timer >= 6){
		FTM0_C3V = 0;
		GPIOD_PSOR |= (1u<<PTD15);
		distance = uWave_get_distance();
        Display_Update_Loop();
        for(volatile int i=0; i<1000; i++);
	}
}

void buzzerVersion4(){
	while(buzzer_timer < 8){
		FTM0_C3V = 40000;
		GPIOD_PCOR |= (1u<<PTD15);
		distance = uWave_get_distance();
        Display_Update_Loop();
        for(volatile int i=0; i<1000; i++);
	}
	while(buzzer_timer >= 8){
		FTM0_C3V = 0;
		GPIOD_PSOR |= (1u<<PTD15);
		distance = uWave_get_distance();
        Display_Update_Loop();
        for(volatile int i=0; i<1000; i++);
	}
}

void buzzerVersion5(){
	FTM0_C3V = 40000;
	GPIOD_PCOR |= (1u<<PTD15);
	distance = uWave_get_distance();
}
