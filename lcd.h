/*
 * lcd.h
 * Description: S32K144 Text LCD Control (4-bit mode)
 * Pin Map: RS=PTA0, RW=PTA1, E=PTA4, D4=PTA5, D5=PTA6, D6=PTA12, D7=PTA13
 */

#ifndef LCD_H_
#define LCD_H_

#include "device_registers.h" /* S32K144 레지스터 정의 포함 */

/* 함수 선언 */
void LCD_Init(void);                // LCD 초기화
void LCD_Command(uint8_t command);  // 명령 전송
void LCD_Data(uint8_t data);        // 데이터(문자) 전송
void LCD_Print(char *str);          // 문자열 출력
void LCD_Clear(void);               // 화면 지우기
void LCD_Set_Cursor(uint8_t row, uint8_t col); // 커서 위치 이동

#endif /* LCD_H_ */
