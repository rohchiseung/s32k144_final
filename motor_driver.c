/* motor_driver.c */
#include "motor_driver.h"

/* ================= 레지스터 주소 정의 ================= */
#define PCC_BASE_ADDR   (0x40065000u)
#define PORTB_BASE      (0x4004A000u)
#define PORTD_BASE      (0x4004C000u)
#define PORTE_BASE      (0x4004D000u)
#define GPIOB_BASE      (0x400FF040u)
#define GPIOD_BASE      (0x400FF0C0u)
#define GPIOE_BASE      (0x400FF100u)
#define ADC0_BASE       (0x4003B000u)
#define FTM2_BASE       (0x4003A000u)

/* Helper Macros */
#define REG32(addr)     (*(volatile uint32_t*)(addr))

/* PCC */
#define PCC_FTM2        REG32(PCC_BASE_ADDR + 0xE8)
#define PCC_ADC0        REG32(PCC_BASE_ADDR + 0xEC)
#define PCC_PORTB       REG32(PCC_BASE_ADDR + 0x128)
#define PCC_PORTD       REG32(PCC_BASE_ADDR + 0x130)
#define PCC_PORTE       REG32(PCC_BASE_ADDR + 0x134)

/* ADC0 */
#define ADC0_SC1A       REG32(ADC0_BASE + 0x00)
#define ADC0_CFG1       REG32(ADC0_BASE + 0x40)
#define ADC0_CFG2       REG32(ADC0_BASE + 0x44)
#define ADC0_RA         REG32(ADC0_BASE + 0x48)
#define ADC0_SC2        REG32(ADC0_BASE + 0x90)

/* FTM2 */
#define FTM2_SC         REG32(FTM2_BASE + 0x00)
#define FTM2_MOD        REG32(FTM2_BASE + 0x08)
#define FTM2_C0SC       REG32(FTM2_BASE + 0x0C)
#define FTM2_C0V        REG32(FTM2_BASE + 0x10)
#define FTM2_CNTIN      REG32(FTM2_BASE + 0x4C)

/* GPIO Helper */
#define PORT_PCR(base, n) REG32((base) + 0x0 + 4u*(n))
#define GPIO_PSOR(base)   REG32((base) + 0x04)
#define GPIO_PCOR(base)   REG32((base) + 0x08)
#define GPIO_PDDR(base)   REG32((base) + 0x14)

/* 전역 변수 */
static uint8_t g_mux_idx = 0;
static uint8_t digits[6] = {0,0,0,0,0,0};
static const uint8_t NUM_PAT[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

/* 내부 함수: Segment Write */
static void Seg_Write(uint8_t pattern) {
    /* Clear Data Pins */
    GPIO_PCOR(GPIOD_BASE) = (1u<<4)|(1u<<11)|(1u<<12)|(1u<<5)|(1u<<13)|(1u<<14);
    GPIO_PCOR(GPIOE_BASE) = (1u<<10)|(1u<<16);

    /* Set Data Pins */
    if(pattern & 0x01) GPIO_PSOR(GPIOD_BASE) = (1u<<4);  // A
    if(pattern & 0x02) GPIO_PSOR(GPIOD_BASE) = (1u<<11); // B
    if(pattern & 0x04) GPIO_PSOR(GPIOD_BASE) = (1u<<12); // C
    if(pattern & 0x08) GPIO_PSOR(GPIOD_BASE) = (1u<<5);  // D
    if(pattern & 0x10) GPIO_PSOR(GPIOD_BASE) = (1u<<13); // E
    if(pattern & 0x20) GPIO_PSOR(GPIOD_BASE) = (1u<<14); // F
    if(pattern & 0x40) GPIO_PSOR(GPIOE_BASE) = (1u<<10); // G
    if(pattern & 0x80) GPIO_PSOR(GPIOE_BASE) = (1u<<16); // DP
}

/* 내부 함수: COM Select */
static void Com_Select(uint8_t idx) {
    GPIO_PCOR(GPIOB_BASE) = 0x3F00; // Clear PTB8~13

    if(idx==0) GPIO_PSOR(GPIOB_BASE) = (1u<<8);
    else if(idx==1) GPIO_PSOR(GPIOB_BASE) = (1u<<9);
    else if(idx==2) GPIO_PSOR(GPIOB_BASE) = (1u<<10);
    else if(idx==3) GPIO_PSOR(GPIOB_BASE) = (1u<<11);
    else if(idx==4) GPIO_PSOR(GPIOB_BASE) = (1u<<12);
    else if(idx==5) GPIO_PSOR(GPIOB_BASE) = (1u<<13);
}

/* 초기화 함수 */
void Motor_Display_Init(void) {
    /* 1. Clock Enable */
    PCC_PORTB |= (1u<<30);
    PCC_PORTD |= (1u<<30);
    PCC_PORTE |= (1u<<30);
    PCC_ADC0 &= ~(1u<<30); PCC_ADC0 = (1u<<30) | (1u<<24);
    PCC_FTM2 = (1u<<30) | (1u<<24);

    /* 2. Pin Mux Setting */
    /* VR (PTB0) -> Analog */
    PORT_PCR(PORTB_BASE, 0) &= ~(0x7u << 8);
    /* Motor PWM (PTD10) -> Alt2 */
    PORT_PCR(PORTD_BASE, 10) = (2u << 8);

    /* 7-Segment Data */
    PORT_PCR(PORTD_BASE, 4) = (1u<<8); PORT_PCR(PORTD_BASE, 11) = (1u<<8);
    PORT_PCR(PORTD_BASE, 12) = (1u<<8); PORT_PCR(PORTD_BASE, 5) = (1u<<8);
    PORT_PCR(PORTD_BASE, 13) = (1u<<8); PORT_PCR(PORTD_BASE, 14) = (1u<<8);
    PORT_PCR(PORTE_BASE, 10) = (1u<<8); PORT_PCR(PORTE_BASE, 16) = (1u<<8);

    /* 7-Segment COM */
    for(int i=8; i<=13; i++) PORT_PCR(PORTB_BASE, i) = (1u<<8);

    /* 3. GPIO Direction */
    GPIO_PDDR(GPIOD_BASE) |= (1u<<4)|(1u<<11)|(1u<<12)|(1u<<5)|(1u<<13)|(1u<<14);
    GPIO_PDDR(GPIOE_BASE) |= (1u<<10)|(1u<<16);
    GPIO_PDDR(GPIOB_BASE) |= 0x3F00;

    /* 4. ADC Init */
    ADC0_SC1A = 0x1F;
    ADC0_CFG1 = 0x04;
    ADC0_CFG2 = 0x0C;
    ADC0_SC2 = 0x00;

    /* 5. PWM Init (FTM2) */
    FTM2_SC = 0;
    FTM2_MOD = 16000 - 1;
    FTM2_CNTIN = 0;
    FTM2_C0SC = 0x28;
    FTM2_C0V = 0;
    FTM2_SC = 0x00010008;
}

/* VR 읽기 (수정됨) */
uint32_t ADC_Read_VR(void) {
    /* [수정] PTB0는 ADC0_SE4 입니다. (기존 8 -> 4 변경) */
    ADC0_SC1A = 4;
    while(!(ADC0_SC1A & 0x80)); // Wait for COCO
    return ADC0_RA;
}

void Motor_Set_Duty(uint32_t duty) {
    if(duty > 16000) duty = 16000;
    FTM2_C0V = duty;
}

void Set_Display_Speed(uint32_t speed) {
    digits[0]=0; digits[1]=0; digits[2]=0;
    digits[3] = (speed / 100) % 10;
    digits[4] = (speed / 10) % 10;
    digits[5] = (speed % 10);
}

void Display_Update_Loop(void) {
    Com_Select(255);
    uint8_t d = digits[g_mux_idx];
    uint8_t pat = NUM_PAT[d % 10];

    Seg_Write(pat);
    Com_Select(g_mux_idx);

    g_mux_idx++;
    if(g_mux_idx >= 6) g_mux_idx = 0;
}
