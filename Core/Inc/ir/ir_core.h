/**
  ******************************************************************************
  * @file    ir_core.h
  * @brief   红外发送核心引擎 —— 基于 TIM2(us定时器) + TIM3(38kHz PWM)
  *          架构上等效于 IRremoteESP8266 的 IRsend 类
  ******************************************************************************
  */

#ifndef IR_CORE_H
#define IR_CORE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

/* Exported defines ----------------------------------------------------------*/

/** @brief IR 载波频率（Hz） */
#define IR_DEFAULT_FREQ_HZ          38000U

/** @brief IR 载波占空比（百分比） */
#define IR_DEFAULT_DUTY_PERCENT     33U

/** @brief 默认报文间隔（us） */
#define IR_DEFAULT_MESSAGE_GAP      100000UL

/* Exported types ------------------------------------------------------------*/

/**
  * @brief IR 发送缓冲项：交替的 mark/space 持续时间（微秒）
  *        每个偶数索引为 mark，奇数索引为 space
  */
typedef struct {
    const uint16_t *durations;  /**< mark/space 交替数组 */
    uint16_t        count;      /**< 持续时间个数 */
    uint16_t        freq_hz;    /**< 载波频率 */
} IR_RawBuf_t;

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  初始化红外发送硬件
  *         - TIM2 配置为 1us/tick 自由运行计数，开启溢出中断实现 32bit 拓展
  *         - TIM3 CH1(PA6) 配置为 38kHz PWM
  */
void IR_Core_Init(void);


/**
  * @brief  阻塞式发送载波信号（MARK）
  * @param  us  持续时间（微秒）
  */
void IR_Mark(uint16_t us);

/**
  * @brief  阻塞式发送空闲信号（SPACE）
  * @param  us  持续时间（微秒），支持 32bit 长范围
  */
void IR_Space(uint32_t us);

/**
  * @brief  发送原始 mark/space 序列（阻塞式）
  * @param  buf  指向 mark/space 交替数组
  * @param  len  数组元素个数
  * @param  hz   载波频率（Hz）
  */
void IR_SendRaw(const uint16_t *buf, uint16_t len, uint16_t hz);

/**
  * @brief  发送数据比特流
  * @param  onemark     bit=1 时 mark 宽度
  * @param  onespace    bit=1 时 space 宽度
  * @param  zeromark    bit=0 时 mark 宽度
  * @param  zerospace   bit=0 时 space 宽度
  * @param  data        待发送数据（低 nbits 位有效）
  * @param  nbits       数据位数
  * @param  MSBfirst    true = MSB 优先，false = LSB 优先
  */
void IR_SendData(uint16_t onemark, uint32_t onespace,
                 uint16_t zeromark, uint32_t zerospace,
                 uint64_t data, uint16_t nbits, bool MSBfirst);

/**
  * @brief  通用红外报文发送
  *         格式 = header_mark + header_space + 数据比特流 + footer_mark + gap
  * @param  hdr_mark    引导码 mark
  * @param  hdr_space   引导码 space
  * @param  one_mark    bit=1 mark
  * @param  one_space   bit=1 space
  * @param  zero_mark   bit=0 mark
  * @param  zero_space  bit=0 space
  * @param  ft_mark     结束码 mark
  * @param  gap         结束 gap
  * @param  data        数据
  * @param  nbits       数据位数
  * @param  freq_hz     载波频率
  * @param  MSBfirst    MSB/LSB 优先
  * @param  repeat      重复次数（额外发送次数）
  */
void IR_SendGeneric(uint16_t hdr_mark, uint32_t hdr_space,
                    uint16_t one_mark,  uint32_t one_space,
                    uint16_t zero_mark, uint32_t zero_space,
                    uint16_t ft_mark,   uint32_t gap,
                    uint64_t data,      uint16_t nbits,
                    uint16_t freq_hz,   bool MSBfirst,
                    uint16_t repeat);

/**
  * @brief  停止当前发送
  */
void IR_Stop(void);

/**
  * @brief  TIM2 更新中断处理函数（用于 32bit 计时拓展和 IR 发送状态机）
  */

#ifdef __cplusplus
}
#endif

#endif /* IR_CORE_H */

