#include "stm32f10x.h"                  // Device header
#include "Delay.h"

/**
  * 声光报警（README 引脚分配）
  * - 蜂鸣器：PB8（GPIO 输出），高电平响
  * - 报警指示灯：PB9（GPIO 输出），低电平亮
  *
  * 本文件仅保留声光报警逻辑：
  * - Alarm_Init()：初始化 GPIO，并设置默认“关闭报警”
  * - Alarm_BeepFlash()：每 500ms 亮/响，500ms 灭/停（阻塞式）
  */
#define ALARM_BUZZER_GPIO      GPIOB
#define ALARM_BUZZER_PIN       GPIO_Pin_8
#define ALARM_LED_GPIO         GPIOB
#define ALARM_LED_PIN          GPIO_Pin_9

/**
  * 函    数：声光报警初始化
  * 参    数：无
  * 返 回 值：无
  *
  * 说明：根据 README 的电路约定
  * - 蜂鸣器 PB8：高电平响，因此默认输出低电平为“静音”
  * - 报警 LED PB9：低电平亮，因此默认输出高电平为“熄灭”
  */
void Alarm_Init(void)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);		//开启GPIOB时钟

	/*GPIO初始化：推挽输出*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = ALARM_BUZZER_PIN | ALARM_LED_PIN;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	/*默认关闭报警：蜂鸣器不响、报警灯不亮*/
	GPIO_ResetBits(ALARM_BUZZER_GPIO, ALARM_BUZZER_PIN);		//PB8=0，静音
	GPIO_SetBits(ALARM_LED_GPIO, ALARM_LED_PIN);				//PB9=1，LED灭（低亮）
}

/**
  * 函    数：声光报警（500ms 亮/响，500ms 灭/停）
  * 参    数：cycles 循环次数，1 次 = 亮/响 500ms + 灭/停 500ms
  * 返 回 值：无
  *
  * 注意：该函数为阻塞式，会占用 CPU；适合故障告警或调试场景。
  */
void Alarm_BeepFlash(uint32_t cycles)
{
	while (cycles--)
	{
		/*亮灯+蜂鸣 500ms*/
		GPIO_SetBits(ALARM_BUZZER_GPIO, ALARM_BUZZER_PIN);		//PB8=1，蜂鸣器响
		GPIO_ResetBits(ALARM_LED_GPIO, ALARM_LED_PIN);			//PB9=0，LED亮（低亮）
		Delay_ms(500);

		/*灭灯+静音 500ms*/
		GPIO_ResetBits(ALARM_BUZZER_GPIO, ALARM_BUZZER_PIN);	//PB8=0，蜂鸣器停
		GPIO_SetBits(ALARM_LED_GPIO, ALARM_LED_PIN);			//PB9=1，LED灭
		Delay_ms(500);
	}
}
