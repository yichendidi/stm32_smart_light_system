#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Key.h"

/* README 按键引脚定义：上拉输入，低电平有效 */
#define KEY_ZONE_GPIO        GPIOB
#define KEY_ZONE_PIN         GPIO_Pin_12
#define KEY_BRIGHT_UP_GPIO   GPIOB
#define KEY_BRIGHT_UP_PIN    GPIO_Pin_13
#define KEY_BRIGHT_DN_GPIO   GPIOB
#define KEY_BRIGHT_DN_PIN    GPIO_Pin_14
#define KEY_LAMP_TOGGLE_GPIO GPIOB
#define KEY_LAMP_TOGGLE_PIN  GPIO_Pin_15
#define KEY_MODE_GPIO        GPIOA
#define KEY_MODE_PIN         GPIO_Pin_15

/* 去抖：Key_Scan 建议 10ms 调用一次；阈值=2 -> 约 20ms 去抖 */
#define KEY_SCAN_PERIOD_MS   10
#define KEY_DEBOUNCE_TICKS   2

/* 低电平有效：raw=1 表示“按下” */
static uint8_t Key_ReadRawPressedBits(void)
{
	uint8_t b0 = (GPIO_ReadInputDataBit(KEY_ZONE_GPIO,        KEY_ZONE_PIN)        == 0);
	uint8_t b1 = (GPIO_ReadInputDataBit(KEY_BRIGHT_UP_GPIO,   KEY_BRIGHT_UP_PIN)   == 0);
	uint8_t b2 = (GPIO_ReadInputDataBit(KEY_BRIGHT_DN_GPIO,   KEY_BRIGHT_DN_PIN)   == 0);
	uint8_t b3 = (GPIO_ReadInputDataBit(KEY_LAMP_TOGGLE_GPIO, KEY_LAMP_TOGGLE_PIN) == 0);
	uint8_t b4 = (GPIO_ReadInputDataBit(KEY_MODE_GPIO,        KEY_MODE_PIN)        == 0);
	return (uint8_t)((b0 << 0) | (b1 << 1) | (b2 << 2) | (b3 << 3) | (b4 << 4));
}

/**
  * 函    数：按键初始化
  * 参    数：无
  * 返 回 值：无
  */
void Key_Init(void)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);		//PB12~PB15
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		//PA15
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,  ENABLE);		//关闭JTAG需要AFIO

	/* 关闭 JTAG，仅保留 SWD，释放 PA15 */
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);
	
	/*GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

	GPIO_InitStructure.GPIO_Pin = KEY_ZONE_PIN | KEY_BRIGHT_UP_PIN | KEY_BRIGHT_DN_PIN | KEY_LAMP_TOGGLE_PIN;
	GPIO_Init(GPIOB, &GPIO_InitStructure);						//PB12~PB15 上拉输入

	GPIO_InitStructure.GPIO_Pin = KEY_MODE_PIN;
	GPIO_Init(GPIOA, &GPIO_InitStructure);						//PA15 上拉输入
}

/**
  * 函    数：按键扫描（去抖 + 事件产生）
  * 参    数：无
  * 返 回 值：按键事件位图（bit0~bit4 对应 5 个按键，1=按下事件）
  *
  * 说明：
  * - 建议每 KEY_SCAN_PERIOD_MS 调用一次（默认 10ms）
  * - 内部用连续计数去抖：同一状态保持 KEY_DEBOUNCE_TICKS 次才认为稳定
  * - “按下事件”仅在从未按下->按下的稳定沿产生一次（按住不放不重复触发）
  */
uint8_t Key_Scan(void)
{
	static uint8_t stable_pressed = 0;          /* 稳定的“按下位图” */
	static uint8_t last_sample_pressed = 0;     /* 上一次采样的“按下位图” */
	static uint8_t same_cnt[5] = {0, 0, 0, 0, 0};/* 每个按键的“同状态连续计数” */

	uint8_t sample_pressed = Key_ReadRawPressedBits();
	uint8_t event = 0;

	for (uint8_t i = 0; i < 5; i++)
	{
		uint8_t mask = (uint8_t)(1U << i);
		uint8_t cur = (uint8_t)((sample_pressed & mask) ? 1 : 0);
		uint8_t last = (uint8_t)((last_sample_pressed & mask) ? 1 : 0);

		if (cur == last)
		{
			if (same_cnt[i] < 255) same_cnt[i]++;
		}
		else
		{
			same_cnt[i] = 0;
		}

		/* 达到去抖阈值后，认为状态稳定；若产生“按下沿”，输出事件 */
		if (same_cnt[i] >= KEY_DEBOUNCE_TICKS)
		{
			uint8_t was_pressed = (uint8_t)((stable_pressed & mask) ? 1 : 0);
			if (cur != was_pressed)
			{
				if (cur == 1)
				{
					event |= mask;   /* 新的按下事件 */
				}

				if (cur) stable_pressed |= mask;
				else     stable_pressed &= (uint8_t)(~mask);
			}
		}
	}

	last_sample_pressed = sample_pressed;
	return event;
}

/**
  * 函    数：按键获取键码（兼容接口）
  * 参    数：无
  * 返 回 值：键码值，范围 0~5（0 表示无事件）
  *
  * 注意事项：
  * - Key_Scan() 需要被周期性调用才能正确去抖并产生事件
  * - 若你只调用 Key_GetNum()，可在主循环里每次先 Delay_ms(KEY_SCAN_PERIOD_MS)
  */
uint8_t Key_GetNum(void)
{
	uint8_t ev = Key_Scan();

	/* 固定优先级返回一个键码 */
	if (ev & (1U << 0)) return 1;
	if (ev & (1U << 1)) return 2;
	if (ev & (1U << 2)) return 3;
	if (ev & (1U << 3)) return 4;
	if (ev & (1U << 4)) return 5;
	return 0;
}
