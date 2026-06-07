/**
  ******************************************************************************
  * @file    ir_midea.h
  * @brief   美的空调红外协议（基�?IRremoteESP8266 IRMideaAC�?
  *
 * 协议特性（RN02A/BG(X) 适配版）�?
 *   - 载波�?8kHz，数据位�?8bit�?字节�?
 *   - 两相发送相同数据（无取反）
 *   - 仅使�?Type=Special（标�?Command 不被此机型识别）
 *   - byte5(0xB2)、byte4(0x4D) 固定，功能编码在 byte3~byte1
 *   - byte3 bit7=mode(0=Cool,1=Auto), byte2 bit7=fan(0=Auto,1=High)
 *   - byte1 = 温度编码（查表），byte0 = XOR(byte1,byte2,byte3)
 */

#ifndef IR_MIDEA_H
#define IR_MIDEA_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

/* Exported constants --------------------------------------------------------*/

/** @brief Midea 协议位数�?8bit = 6 字节�?*/
#define MIDEA_BITS              48U

/** @brief Midea 最小重复次�?*/
#define MIDEA_MIN_REPEAT        0U

/** @brief Midea 定时器单位（us�?*/
#define MIDEA_TICK              80U

/** @brief Midea 协议时序（基�?MIDEA_TICK = 80us�?*/
#define MIDEA_HDR_MARK          4401U  /* 抓取�? ~4400 us (RN02A/BG(X) 实测) */
#define MIDEA_HDR_SPACE         4383U  /* 抓取�? ~4380 us */
#define MIDEA_BIT_MARK          482U   /* 抓取�? ~482 us（有效脉冲宽度） */
#define MIDEA_ONE_SPACE         1710U  /* 抓取�? ~1710 us */
#define MIDEA_ZERO_SPACE        591U   /* 抓取�? ~591 us */
#define MIDEA_MIN_GAP           5288U  /* 抓取�? ~5288 us */

/* Exported constants (special command codes, defined in ir_midea.c) --------------------*/
extern const uint64_t kMideaACToggleSwingV;    /**< 摆风切换 */
extern const uint64_t kMideaACToggleEcono;     /**< 节能模式 */
extern const uint64_t kMideaACToggleLight;     /**< 灯光切换 */
extern const uint64_t kMideaACToggleTurbo;     /**< 强劲模式 */
extern const uint64_t kMideaACToggleSelfClean; /**< 自清�?*/
extern const uint64_t kMideaACToggle8CHeat;    /**< 8℃保�?*/
extern const uint64_t kMideaACQuietOn;         /**< 静音开 */
extern const uint64_t kMideaACQuietOff;        /**< 静音�?*/

/* Exported capture codes for RN02A/BG(X) ---------------------------------*/
/** @brief Power off code (captured, verified working) */
#define MIDEA_CODE_POWER_OFF    0xB24D7B84E01FULL
/** @brief 23C high fan (captured) */
#define MIDEA_CODE_23C_HIGHFAN  0xB24D3FC050AFULL
/** @brief 23C auto fan (captured) */
#define MIDEA_CODE_23C_AUTO     0xB24DBF4050AFULL
/** @brief 26C auto fan (captured) */
#define MIDEA_CODE_26C_AUTO     0xB24DBF40D02FULL
/** @brief 24C cool high fan (captured) */
#define MIDEA_CODE_24C_COOLHIGH 0xB24D3FC040BFULL

/** @brief 温度范围（摄氏度�?*/
#define MIDEA_TEMP_MIN_C        17U
#define MIDEA_TEMP_MAX_C        30U

/** @brief 温度范围（华氏度�?*/
#define MIDEA_TEMP_MIN_F        62U
#define MIDEA_TEMP_MAX_F        86U

/* Exported enums ------------------------------------------------------------*/

/** @brief 空调运行模式（协议编码值，�?IR 位模式） */
typedef enum {
    MIDEA_MODE_COOL = 0,    /**< 制冷 */
    MIDEA_MODE_DRY  = 1,    /**< 除湿 */
    MIDEA_MODE_AUTO = 2,    /**< 自动 */
    MIDEA_MODE_HEAT = 3,    /**< 制热 */
    MIDEA_MODE_FAN  = 4     /**< 送风 */
} IR_MideaMode_t;

/** @brief 风�?*/
typedef enum {
    MIDEA_FAN_AUTO = 0,     /**< 自动 */
    MIDEA_FAN_LOW  = 1,     /**< 低风 */
    MIDEA_FAN_MED  = 2,     /**< 中风 */
    MIDEA_FAN_HIGH = 3      /**< 高风 */
} IR_MideaFan_t;

/** @brief 报文类型 */
typedef enum {
    MIDEA_TYPE_COMMAND = 1, /**< 普通指�?*/
    MIDEA_TYPE_SPECIAL = 2, /**< 特殊指令 */
    MIDEA_TYPE_FOLLOW  = 4  /**< 跟随�?*/
} IR_MideaMsgType_t;

/* Exported structures --------------------------------------------------------*/

/** @brief Midea 空调状态（对应 IRremoteESP8266 �?MideaProtocol union�?*/
typedef struct {
    /* === 字节 0：校验和（自动计算） === */
    uint8_t checksum;

    /* === 字节 1：传感器温度 / 开定时�?=== */
    uint8_t sensor_temp;        /**< 传感器温度（℃） */
    bool    disable_sensor;     /**< true=禁用传感�?*/

    /* === 字节 2：关定时�?=== */
    uint8_t off_timer_half_hrs; /**< 关定时器（半小时为单位，0=关闭�?*/
    bool    beep_disable;       /**< true=禁用蜂鸣�?*/

    /* === 字节 3：温�?=== */
    uint8_t temp;               /**< 目标温度（摄氏度�?7-30�?*/
    bool    use_fahrenheit;     /**< true=华氏�?*/

    /* === 字节 4：模�?& 风扇 & 功能 === */
    uint8_t mode;               /**< IR_MideaMode_t */
    uint8_t fan;                /**< IR_MideaFan_t */
    bool    sleep;              /**< 睡眠模式 */
    bool    power;              /**< 开关机 */

    /* === 字节 5：报文类�?& 头部 === */
    uint8_t msg_type;           /**< IR_MideaMsgType_t */
    uint8_t header;             /**< 头部标志（通常 0b10100 = 0x14�?*/
} IR_MideaAC_t;

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  初始�?Midea 空调状态为默认�?
  *         （开机，自动模式，自动风�?5℃，禁用特殊功能�?
  * @param  ac  状态结构体指针
  */
void IR_MideaAC_Init(IR_MideaAC_t *ac);

/**
  * @brief  设置电源开�?
  * @param  ac   状态结构体指针
  * @param  on   true=开机，false=关机
  */
void IR_MideaAC_SetPower(IR_MideaAC_t *ac, bool on);

/**
  * @brief  获取电源状�?
  * @param  ac   状态结构体指针
  * @retval true=开机，false=关机
  */
bool IR_MideaAC_GetPower(const IR_MideaAC_t *ac);

/**
  * @brief  设置运行模式
  * @param  ac    状态结构体指针
  * @param  mode  IR_MideaMode_t
  */
void IR_MideaAC_SetMode(IR_MideaAC_t *ac, uint8_t mode);

/**
  * @brief  获取运行模式
  * @param  ac  状态结构体指针
  * @retval IR_MideaMode_t
  */
uint8_t IR_MideaAC_GetMode(const IR_MideaAC_t *ac);

/**
  * @brief  设置风�?
  * @param  ac   状态结构体指针
  * @param  fan  IR_MideaFan_t
  */
void IR_MideaAC_SetFan(IR_MideaAC_t *ac, uint8_t fan);

/**
  * @brief  获取风�?
  * @param  ac  状态结构体指针
  * @retval IR_MideaFan_t
  */
uint8_t IR_MideaAC_GetFan(const IR_MideaAC_t *ac);

/**
  * @brief  设置目标温度（摄氏度�?
  * @param  ac    状态结构体指针
  * @param  temp  温度值（17-30℃）
  */
void IR_MideaAC_SetTemp(IR_MideaAC_t *ac, uint8_t temp);

/**
  * @brief  获取目标温度（摄氏度�?
  * @param  ac  状态结构体指针
  * @retval 温度值（℃）
  */
uint8_t IR_MideaAC_GetTemp(const IR_MideaAC_t *ac);

/**
  * @brief  设置睡眠模式
  * @param  ac   状态结构体指针
  * @param  on   true=开�?
  */
void IR_MideaAC_SetSleep(IR_MideaAC_t *ac, bool on);

/**
  * @brief  获取睡眠模式状�?
  * @param  ac  状态结构体指针
  * @retval true=开�?
  */
bool IR_MideaAC_GetSleep(const IR_MideaAC_t *ac);

/**
  * @brief  将状态编码为 48bit�? 字节）protocol �?
  * @param  ac  状态结构体指针
  * @retval 48bit 编码�?
  */
uint64_t IR_MideaAC_Encode(const IR_MideaAC_t *ac);

/**
  * @brief  计算 Midea 校验�?
  *         对状态值字�?1~5 逐字节位反转求和�?56 - 和，再位反转
  * @param  state  48bit 状态值（含字�?0 的旧校验和位�?
  * @retval 校验和字�?
  */
uint8_t IR_MideaAC_CalcChecksum(uint64_t state);

/**
  * @brief  发�?Midea 空调指令
  *         等效�?IRremoteESP8266 �?IRsend::sendMidea()
  *
  * 发送序列（每重复一次）�?
  *   �?1：引导码 + 原始数据字节（每字节 8bit MSB�? 结束�?
  *   �?2：引导码 + 取反数据字节 + 结束�?
  *   间隔�?00ms�?
  *
  * @param  state   48bit 编码后的状态�?
  * @param  repeat  重复次数（实际发�?= repeat + 1 次）
  */
void IR_MideaAC_Send(uint64_t state, uint16_t repeat);

/**
  * @brief  便捷函数：设置参数并发�?
  * @param  ac      已设置好参数�?IR_MideaAC_t
  * @param  repeat  重复次数
  */
void IR_MideaAC_SendState(IR_MideaAC_t *ac, uint16_t repeat);

/**
  * @brief  发�?Midea 特殊指令（如 SwingVToggle、Turbo 等）
  * @param  special_cmd  特殊指令�?48bit �?
  * @param  repeat       重复次数
  */
void IR_MideaAC_SendSpecial(uint64_t special_cmd, uint16_t repeat);

#ifdef __cplusplus
}
#endif

#endif /* IR_MIDEA_H */

