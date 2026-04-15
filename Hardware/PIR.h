#ifndef __PIR_H
#define __PIR_H

#include <stdint.h>

/**
  * 热释电/有人活动输入（README 引脚分配）
  * - PIR/开关1：PA11
  * - PIR/开关2：PB10
  * - PIR/开关3：PB11
  *
  * 电平约定（与当前 Proteus 电路一致：上拉 + 低有效）：
  * - 默认状态：引脚被上拉为高电平（无人）
  * - 有人触发：开关闭合到 GND，引脚读到低电平（有人）
  *
  * 本模块对外统一返回“业务语义”：
  * - 1：检测到有人活动
  * - 0：无人活动
  *
  * 说明：
  * - 本模块只做 GPIO 数字输入读取，不走 ADC。
  * - 若你后续改成“高电平有效”，只需移除 PIR_Read() 内的取反逻辑并调整输入模式。
  */

/**
  * 函    数：PIR 初始化
  * 参    数：无
  * 返 回 值：无
  *
  * 默认配置：
  * - PA11/PB10/PB11 配置为上拉输入（GPIO_Mode_IPU）
  *   这样在开关断开（悬空）时默认为 1，开关闭合到 GND 时读到 0（低有效）。
  */
void PIR_Init(void);

/**
  * 函    数：读取指定分区的 PIR 状态
  * 参    数：zone 分区编号，范围 1~3
  * 返 回 值：1 有人活动；0 无人活动；zone 非法时返回 0
  */
uint8_t PIR_Read(uint8_t zone);

/**
  * 函    数：读取 3 路 PIR 状态（位图）
  * 参    数：无
  * 返 回 值：位图 bit0~bit2 分别对应 zone1~zone3（1=有人，0=无人）
  */
uint8_t PIR_ReadAll(void);

#endif

