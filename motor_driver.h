/*
 * motor_driver.h
 *
 *  Created on: 2025. 12. 5.
 *      Author: Suin
 */

#ifndef MOTOR_DRIVER_H_
#define MOTOR_DRIVER_H_

#include <stdint.h>
#include <stdbool.h>

/* 함수 선언 (목차) */
void Motor_Display_Init(void);      // 초기화 함수
uint32_t ADC_Read_VR(void);         // 가변저항 값 읽기
void Motor_Set_Duty(uint32_t duty); // 모터 속도 조절
void Set_Display_Speed(uint32_t speed); // 7-Segment에 표시할 숫자 설정
void Display_Update_Loop(void);     // 7-Segment 화면 갱신 (Main에서 계속 호출)

#endif /* MOTOR_DRIVER_H_ */
