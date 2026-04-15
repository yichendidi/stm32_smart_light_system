#ifndef __LED_H
#define __LED_H

#include <stdint.h>

/**
  * 声光报警模块（README 引脚分配）
  * - 蜂鸣器：PB8，高电平响
  * - 报警指示灯：PB9，低电平亮
  *
  * 说明：
  * - Alarm_Init() 只负责 GPIO 初始化与默认关闭状态
  * - Alarm_BeepFlash() 为阻塞式报警：亮/响 500ms，灭/停 500ms，循环指定次数
  */
void Alarm_Init(void);
void Alarm_BeepFlash(uint32_t cycles);

#endif
