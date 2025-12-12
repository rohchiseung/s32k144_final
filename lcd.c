/*
 * lcd.c
 * Description: S32K144 LCD Control (Hybrid: Port D for Data/RS, Port C for RW/E)
 */

#include "lcd.h"

/* ================================================= */
/* 핀 정의 */
/* ================================================= */
/* Port D 핀 (Data & RS) */
#define LCD_DATA_PORT  PTD
#define LCD_D4_PIN     6    // PTD6
#define LCD_D5_PIN     7    // PTD7
#define LCD_D6_PIN     8    // PTD8
#define LCD_D7_PIN     9    // PTD9
#define LCD_RS_PIN     17   // PTD17

/* Port C 핀 (Control) */
#define LCD_CTRL_PORT  PTC
#define LCD_RW_PIN     16   // PTC16
#define LCD_E_PIN      17   // PTC17

/* 딜레이 함수 */
static void LCD_Delay(volatile uint32_t count) {
    while(count--) {
        __asm("nop");
    }
}

/* 핀 초기화 */
void LCD_GPIO_Init(void) {
    /* 1. 클럭 활성화 (Port C, Port D 둘 다 켜야 함) */
    PCC->PCCn[PCC_PORTC_INDEX] |= PCC_PCCn_CGC_MASK;
    PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;

    /* 2. 핀 MUX 설정 (GPIO 모드 = 1) */
    /* Port D 설정 */
    PORTD->PCR[LCD_RS_PIN] = PORT_PCR_MUX(1);
    PORTD->PCR[LCD_D4_PIN] = PORT_PCR_MUX(1);
    PORTD->PCR[LCD_D5_PIN] = PORT_PCR_MUX(1);
    PORTD->PCR[LCD_D6_PIN] = PORT_PCR_MUX(1);
    PORTD->PCR[LCD_D7_PIN] = PORT_PCR_MUX(1);

    /* Port C 설정 */
    PORTC->PCR[LCD_RW_PIN] = PORT_PCR_MUX(1);
    PORTC->PCR[LCD_E_PIN]  = PORT_PCR_MUX(1);

    /* 3. 방향 설정 (Output = 1) */
    LCD_DATA_PORT->PDDR |= (1<<LCD_RS_PIN) |
                           (1<<LCD_D4_PIN) | (1<<LCD_D5_PIN) |
                           (1<<LCD_D6_PIN) | (1<<LCD_D7_PIN);

    LCD_CTRL_PORT->PDDR |= (1<<LCD_RW_PIN) | (1<<LCD_E_PIN);

    /* 4. 초기 상태 Clear */
    LCD_DATA_PORT->PCOR |= (1<<LCD_RS_PIN) |
                           (1<<LCD_D4_PIN) | (1<<LCD_D5_PIN) |
                           (1<<LCD_D6_PIN) | (1<<LCD_D7_PIN);

    LCD_CTRL_PORT->PCOR |= (1<<LCD_RW_PIN) | (1<<LCD_E_PIN);
}

/* 4비트 데이터 전송 (Port D 사용) */
static void LCD_Send_Nibble(uint8_t data) {
    /* 데이터 핀들만 먼저 Clear (PTD 6,7,8,9) */
    LCD_DATA_PORT->PCOR = (1<<LCD_D4_PIN) | (1<<LCD_D5_PIN) |
                          (1<<LCD_D6_PIN) | (1<<LCD_D7_PIN);

    /* 비트 매핑: D0->PTD6, D1->PTD7, D2->PTD8, D3->PTD9 */
    if(data & 0x01) LCD_DATA_PORT->PSOR = (1<<LCD_D4_PIN);
    if(data & 0x02) LCD_DATA_PORT->PSOR = (1<<LCD_D5_PIN);
    if(data & 0x04) LCD_DATA_PORT->PSOR = (1<<LCD_D6_PIN);
    if(data & 0x08) LCD_DATA_PORT->PSOR = (1<<LCD_D7_PIN);

    /* Enable Pulse (Port C 사용) */
    LCD_Delay(500);
    LCD_CTRL_PORT->PSOR = (1<<LCD_E_PIN); // E High
    LCD_Delay(2000);
    LCD_CTRL_PORT->PCOR = (1<<LCD_E_PIN); // E Low
    LCD_Delay(500);
}

/* 명령 전송 */
void LCD_Command(uint8_t command) {
    LCD_DATA_PORT->PCOR = (1<<LCD_RS_PIN); // RS=0 (Port D)
    LCD_CTRL_PORT->PCOR = (1<<LCD_RW_PIN); // RW=0 (Port C)

    LCD_Send_Nibble((command >> 4) & 0x0F); // 상위 4비트
    LCD_Send_Nibble(command & 0x0F);        // 하위 4비트

    if(command < 4) LCD_Delay(200000);
    else LCD_Delay(5000);
}

/* 데이터 전송 */
void LCD_Data(uint8_t data) {
    LCD_DATA_PORT->PSOR = (1<<LCD_RS_PIN); // RS=1 (Port D)
    LCD_CTRL_PORT->PCOR = (1<<LCD_RW_PIN); // RW=0 (Port C)

    LCD_Send_Nibble((data >> 4) & 0x0F);
    LCD_Send_Nibble(data & 0x0F);
    LCD_Delay(5000);
}

/* LCD 초기화 */
void LCD_Init(void) {
    LCD_GPIO_Init();
    LCD_Delay(1000000);

    /* 동기화 시퀀스 */
    LCD_DATA_PORT->PCOR = (1<<LCD_RS_PIN);
    LCD_CTRL_PORT->PCOR = (1<<LCD_RW_PIN);

    LCD_Send_Nibble(0x03); LCD_Delay(200000);
    LCD_Send_Nibble(0x03); LCD_Delay(100000);
    LCD_Send_Nibble(0x03); LCD_Delay(50000);
    LCD_Send_Nibble(0x02); LCD_Delay(50000);

    LCD_Command(0x28); // 4-bit, 2 Line, 5x8 Font
    LCD_Command(0x0C); // Display ON
    LCD_Command(0x06); // Entry Mode
    LCD_Command(0x01); // Clear Display
    LCD_Delay(200000);
}

void LCD_Print(char *str) {
    while(*str) {
        LCD_Data(*str++);
    }
}

void LCD_Clear(void) {
    LCD_Command(0x01);
    LCD_Delay(200000);
}

void LCD_Set_Cursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0) ? 0x80 : 0xC0;
    addr += col;
    LCD_Command(addr);
}
