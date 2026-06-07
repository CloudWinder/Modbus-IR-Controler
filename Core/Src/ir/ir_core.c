/**
  ******************************************************************************
  * @file    ir_core.c
  * @brief   红外发送核心引擎实现
  *          等效于 IRremoteESP8266 的 IRsend 类底层方法
  *
  * 硬件依赖：
  *   - TIM2：1us/tick 自由运行，更新中断用于 32bit 拓展
  *   - TIM3：CH1(PA6) 38kHz PWM, 50% 占空比
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "ir/ir_core.h"

/* External timer handles ----------------------------------------------------*/
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

/* Private variables ---------------------------------------------------------*/

/** @brief TIM2 溢出计数器，用于 32bit 时间拓展 */

/** @brief 当前 32bit 系统微秒（中断中更新） */

/** @brief IR 发送忙标志 */
static volatile bool ir_busy = false;

/* ------------------------------------------------------------------*/
/*  延时函数
 *
 *  匹配已验证工作方案的 IR_DelayUs：
 *    - 直接读 TIM2->CNT（72MHz/72=1MHz → 1 tick = 1 us）
 *    - 16bit 无符号减法自动处理回绕
 *    - 每 60000us 为一组，避免超过 TIM2 16bit 范围
 *    - 不关中断，工作方案证明此方式可靠
 * ------------------------------------------------------------------*/
static void IR_Delay_us(uint32_t us)
{
    while (us > 0)
    {
        uint32_t chunk = (us < 60000U) ? us : 60000U;
        uint16_t start = TIM2->CNT;
        while ((uint16_t)(TIM2->CNT - start) < (uint16_t)chunk) { }
        us -= chunk;
    }
}

/* ------------------------------------------------------------------*/
/*  PWM 载波控制
 *  TIM3 始终保持运行，通过 CCR 值切换占空比：
 *    CCR = 947 → 50% duty（载波输出）
 *    CCR = 0   → 0%  duty（无载波）
 *  参考工作方案：IR_CCR_MARK = Period × 50% = 1894 × 0.5 = 947
 * ------------------------------------------------------------------*/
static void IR_PWM_On(void)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 947);
}

static void IR_PWM_Off(void)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
}

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  初始化红外发送硬件
  *         - TIM2 自由运行（1us/tick），更新中断用于 32bit 拓展
  *         - TIM3 PWM 一次性启动，后续通过 CCR 控制红外输出
  */
void IR_Core_Init(void)
{
    /* 启动 TIM2（1us/tick），使能更新中断用于 32bit 拓展 */
    HAL_TIM_Base_Start(&htim2);

    /* 启动 TIM3 PWM，一次性启动后始终保持运行
     * 后续通过 CCR 值切换占空比（947=50%载波, 0=无载波）
     * 对应工作方案的 IR_Send_Init() + HAL_TIM_PWM_Start() */
    TIM3->CR1  |= TIM_CR1_CEN;      /* 使能 TIM3 计数器 */
    TIM3->CCER |= TIM_CCER_CC1E;    /* 使能 CH1 输出（始终使能） */
    IR_PWM_Off();                    /* 初始状态：无载波 */

    ir_busy             = false;
}


/**
  * @brief  发送载波信号（MARK）
  * @param  us  持续时间（微秒）
  */
void IR_Mark(uint16_t us)
{
    IR_PWM_On();
    IR_Delay_us(us);
}

/**
  * @brief  发送空闲信号（SPACE）
  * @param  us  持续时间（微秒）
  */
void IR_Space(uint32_t us)
{
    IR_PWM_Off();
    IR_Delay_us(us);
}

/**
  * @brief  发送原始 mark/space 序列（阻塞式）
  */
void IR_SendRaw(const uint16_t *buf, uint16_t len, uint16_t hz)
{
    (void)hz;

    ir_busy = true;

    for (uint16_t i = 0; i < len; i++)
    {
        if (i % 2 == 0)
            IR_Mark(buf[i]);
        else
            IR_Space(buf[i]);
    }

    IR_PWM_Off();
    ir_busy = false;
}

/**
  * @brief  发送数据比特流（等效于 IRremoteESP8266 的 sendData）
  */
void IR_SendData(uint16_t onemark,  uint32_t onespace,
                 uint16_t zeromark, uint32_t zerospace,
                 uint64_t data,     uint16_t nbits,
                 bool MSBfirst)
{
    ir_busy = true;

    for (uint16_t i = 0; i < nbits; i++)
    {
        uint8_t bit;
        if (MSBfirst)
            bit = (data >> (nbits - 1 - i)) & 0x01;
        else
            bit = (data >> i) & 0x01;

        if (bit)
        {
            IR_Mark(onemark);
            IR_Space(onespace);
        }
        else
        {
            IR_Mark(zeromark);
            IR_Space(zerospace);
        }
    }

    ir_busy = false;
}

/**
  * @brief  通用红外报文发送（等效于 IRremoteESP8266 的 sendGeneric）
  */
void IR_SendGeneric(uint16_t hdr_mark,  uint32_t hdr_space,
                    uint16_t one_mark,  uint32_t one_space,
                    uint16_t zero_mark, uint32_t zero_space,
                    uint16_t ft_mark,   uint32_t gap,
                    uint64_t data,      uint16_t nbits,
                    uint16_t freq_hz,   bool MSBfirst,
                    uint16_t repeat)
{
    (void)freq_hz;

    for (uint16_t r = 0; r <= repeat; r++)
    {
        if (hdr_mark > 0)  IR_Mark(hdr_mark);
        if (hdr_space > 0) IR_Space(hdr_space);

        IR_SendData(one_mark, one_space,
                    zero_mark, zero_space,
                    data, nbits, MSBfirst);

        if (ft_mark > 0) IR_Mark(ft_mark);
        IR_Space(gap);
    }
}

/**
  * @brief  停止当前发送
  */
void IR_Stop(void)
{
    IR_PWM_Off();
    ir_busy = false;
}

/**
  * @brief  TIM2 更新中断处理
  *         - 递增 16bit 溢出计数器，合成 32bit 时间戳
  *         需从 stm32f1xx_it.c 的 TIM2_IRQHandler 调用
  */


