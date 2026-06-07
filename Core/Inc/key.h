/**
  ******************************************************************************
  * @file    key.h
  * @brief   按键驱动头文件
  *          支持单击、双击、长按事件检测，基于 SysTick 时间戳消抖
  ******************************************************************************
  */

#ifndef __KEY_H__
#define __KEY_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

/* Exported defines ----------------------------------------------------------*/

/** @brief 按键1 GPIO 定义（PA0） */
#define KEY1_GPIO               GPIOA
#define KEY1_PIN                GPIO_PIN_0

/** @brief 按键2 GPIO 定义（PC13 -- 开发板上的蓝色按键） */
#define KEY2_GPIO               GPIOC
#define KEY2_PIN                GPIO_PIN_13

/** @brief 长按判定阈值（ms） */
#define LONG_PRESS_MS           1000U

/** @brief 双击间隔窗口（ms） */
#define DOUBLE_CLICK_GAP        500U

/** @brief 消抖稳定时间（ms） */
#define DEBOUNCE_STABLE_MS      20U

/* 读取按键原始电平的便捷宏 */
#define KEY1_ReadPIN()          HAL_GPIO_ReadPin(KEY1_GPIO, KEY1_PIN)
#define KEY2_ReadPIN()          HAL_GPIO_ReadPin(KEY2_GPIO, KEY2_PIN)

/* 系统运行时间戳（ms），用于按键消抖和事件超时判断 */
#define sysTickUptime           HAL_GetTick()

/* Exported types ------------------------------------------------------------*/

/** @brief 按键标识枚举 */
typedef enum {
    KEY_1 = 0,
    KEY_2,
    KEY_COUNT           /**< 按键总数，用于数组维度 */
} KeyName_t;

/** @brief 按键事件类型 */
typedef enum {
    EVENT_NONE = 0,             /**< 无事件 */
    EVENT_CLICK,                /**< 单击 */
    EVENT_DOUBLE_CLICK,         /**< 双击 */
    EVENT_LONG_PRESS            /**< 长按 */
} KeyEvent;

/** @brief 按键内部状态机状态 */
typedef enum {
    KEY_STATE_IDLE = 0,         /**< 空闲 */
    KEY_STATE_PRESS,            /**< 第一次按下 */
    KEY_STATE_WAIT_RELEASE,     /**< 长按已触发，等待释放 */
    KEY_STATE_DOUBLE_WAIT,      /**< 第一次释放，等待第二次按下 */
    KEY_STATE_DOUBLE_PRESS      /**< 第二次按下中 */
} KeyPressState_t;

/** @brief 按键消抖状态结构体 */
typedef struct {
    uint32_t last_tick;         /**< 上次电平变化的时间戳 */
    bool     stable;            /**< 当前稳定状态（true: 按下） */
    bool     last_raw;          /**< 上次原始电平 */
} KeyDebounceState_t;

/** @brief 按键事件状态机结构体 */
typedef struct {
    uint32_t        press_time;       /**< 按下时间戳 */
    uint32_t        release_time;     /**< 释放时间戳 */
    bool            long_triggered;   /**< 长按是否已触发 */
    KeyPressState_t key_state;        /**< 当前状态 */
} KeyEventState_t;

/* Exported functions prototypes ---------------------------------------------*/

/** @brief 读取按键的稳定消抖状态 */
bool Key_ReadStable(KeyName_t key);

/** @brief 获取按键事件（单击/双击/长按）并驱动状态机 */
KeyEvent Key_GetEvent(KeyName_t key);

#ifdef __cplusplus
}
#endif

#endif /* __KEY_H__ */
