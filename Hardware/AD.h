#ifndef __AD_H
#define __AD_H

#include <stdint.h>

/**
  * ADC 通道约定（README 引脚分配）
  * - 光敏1：PA0 -> ADC1_IN0
  * - 光敏2：PA1 -> ADC1_IN1
  * - 光敏3：PA2 -> ADC1_IN2
  * - 断路检测1：PA3 -> ADC1_IN3
  * - 断路检测2：PA4 -> ADC1_IN4
  * - 断路检测3：PA5 -> ADC1_IN5
  */
/**
  * 函    数：AD 初始化（ADC1）
  * 参    数：无
  * 返 回 值：无
  *
  * 说明：
  * - 初始化 ADC1 + PA0~PA5 为模拟输入
  * - 使用软件触发、单次转换模式（每次调用 AD_GetValue() 都会触发一次转换）
  * - 内部会执行 ADC 校准流程
  */
void AD_Init(void);

/**
  * 函    数：获取指定 ADC 通道的转换值
  * 参    数：ADC_Channel 指定通道（库函数定义的 ADC_Channel_x）
  * 返 回 值：转换结果（0~4095，对应 12bit ADC）
  *
  * 注意事项：
  * - 本工程采用“每次读取前配置规则组通道”的方式，便于灵活读取多个通道
  * - 采样时间在实现中固定为 ADC_SampleTime_55Cycles5
  */
uint16_t AD_GetValue(uint8_t ADC_Channel);

/* 光敏/断路检测的便捷接口（index/zone: 1~3） */

/**
  * 函    数：获取光敏传感器 ADC 值
  * 参    数：index 光敏编号，范围 1~3（对应 PA0/PA1/PA2）
  * 返 回 值：ADC 值（0~4095）；index 非法时返回 0
  */
uint16_t AD_GetLightValue(uint8_t index);

/**
  * 函    数：获取断路检测 ADC 值
  * 参    数：zone 分区编号，范围 1~3（对应 PA3/PA4/PA5）
  * 返 回 值：ADC 值（0~4095）；zone 非法时返回 0
  */
uint16_t AD_GetDetectValue(uint8_t zone);

/**
  * 断路检测状态机更新（软件侧判定接口）
  *
  * 判定原则（简化版）：
  * - 仅在灯处于“应该点亮”的状态（lamp_on=1 且 brightness_percent>0）时参与判断
  * - 当检测 ADC 值持续低于阈值（adc_min）达到 N 次时，认为断路/异常
  * - 当检测 ADC 值持续高于等于阈值达到 M 次时，清除异常
  *
  * 返回值：
  * - 0：正常
  * - 1：断路/异常
  */
uint8_t AD_OpenCircuitUpdate(uint8_t zone,
                             uint8_t lamp_on,
                             uint8_t brightness_percent,
                             uint16_t detect_adc_value,
                             uint16_t adc_min,
                             uint8_t assert_count_n,
                             uint8_t clear_count_m);

#endif
