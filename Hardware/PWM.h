#ifndef __PWM_H
#define __PWM_H

#include <stdint.h>

/**
  * 分区照明 PWM（README 引脚分配）
  * - 分区1：PA6  TIM3_CH1
  * - 分区2：PA7  TIM3_CH2
  * - 分区3：PB0  TIM3_CH3
  *
  * 亮度约定：
  * - brightness_percent：0~100（百分比）
  * - 0 表示灭灯；100 表示全亮
  */
void PWM_Init(void);

void PWM_ZoneOn(uint8_t zone);                       // zone: 1~3
void PWM_ZoneOff(uint8_t zone);                      // zone: 1~3
void PWM_SetZoneBrightness(uint8_t zone, uint8_t brightness_percent); // zone: 1~3, 0~100
uint8_t PWM_GetZoneBrightness(uint8_t zone);         // zone: 1~3, return 0~100

#endif
