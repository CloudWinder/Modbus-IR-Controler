/**
  ******************************************************************************
  * @file    ir_midea.c
  * @brief   Midea AC IR protocol (RN02A/BG(X) variant)
  *           Encoding adapted from IRremoteESP8266 v2.x ir_Midea.cpp
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "ir/ir_midea.h"
#include "ir/ir_core.h"

/* Private constants ---------------------------------------------------------*/

/** @brief   Description */
#define MIDEA_DEFAULT_STATE     0xA1826FFFFF62ULL
/** @brief   Description */
#define MIDEA_CODE_POWER_OFF    0xB24D7B84E01FULL
/** @brief   Description */
#define MIDEA_CODE_23C_HIGHFAN  0xB24D3FC050AFULL
/** @brief 23C auto fan (captured) */
#define MIDEA_CODE_23C_AUTO     0xB24DBF4050AFULL
/** @brief 26C auto fan (captured) */
#define MIDEA_CODE_26C_AUTO     0xB24DBF40D02FULL
/** @brief 24C cool high fan (captured) */
#define MIDEA_CODE_24C_COOLHIGH 0xB24D3FC040BFULL

/** @brief func */

const uint64_t kMideaACToggleSwingV  = 0xA202FFFFFF7EULL;  /**< RN02A/BG(X)  KAYSUN  */
const uint64_t kMideaACToggleEcono   = 0xA202FFFFFF7EULL;
const uint64_t kMideaACToggleLight   = 0xA208FFFFFF75ULL;
const uint64_t kMideaACToggleTurbo   = 0xA209FFFFFF74ULL;
const uint64_t kMideaACToggleSelfClean = 0xA20DFFFFFF70ULL;
const uint64_t kMideaACToggle8CHeat  = 0xA20FFFFFFF73ULL;  /**< 8 */
const uint64_t kMideaACQuietOn       = 0xA212FFFFFF6EULL;
const uint64_t kMideaACQuietOff      = 0xA213FFFFFF6FULL;

/* Private function prototypes -----------------------------------------------*/

/** @brief -----------------------------------------------**/
 
/** @brief func */
 
/** @brief c) */

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  IR_MideaAC_Init — 初始化空调状态（开机、自动、25C）
 * @param  ac   状态结构体指针
 */
void IR_MideaAC_Init(IR_MideaAC_t *ac)
{
    if (ac == NULL) return;

    ac->checksum          = 0;
    ac->temp              = 25;
    ac->mode              = MIDEA_MODE_AUTO;
    ac->fan               = MIDEA_FAN_AUTO;
    ac->sleep             = false;
    ac->msg_type          = MIDEA_TYPE_COMMAND;
    ac->header            = 0x14;   /* 0b10100 */
}

/** @brief IR_MideaAC_SetPower */
void IR_MideaAC_SetPower(IR_MideaAC_t *ac, bool on)
{
    if (ac) ac->power = on;
}

/** @brief IR_MideaAC_GetPower */
bool IR_MideaAC_GetPower(const IR_MideaAC_t *ac)
{
    return (ac) ? ac->power : false;
}

/** @brief IR_MideaAC_SetMode */
void IR_MideaAC_SetMode(IR_MideaAC_t *ac, uint8_t mode)
{
    if (ac == NULL) return;

    switch (mode)
    {
    case MIDEA_MODE_AUTO:
    case MIDEA_MODE_COOL:
    case MIDEA_MODE_HEAT:
    case MIDEA_MODE_DRY:
    case MIDEA_MODE_FAN:
        ac->mode = mode;
        break;
    default:
        ac->mode = MIDEA_MODE_AUTO;
        break;
    }
}

/** @brief IR_MideaAC_GetMode */
uint8_t IR_MideaAC_GetMode(const IR_MideaAC_t *ac)
{
    return (ac) ? ac->mode : MIDEA_MODE_AUTO;
}

/** @brief IR_MideaAC_SetFan */
void IR_MideaAC_SetFan(IR_MideaAC_t *ac, uint8_t fan)
{
    if (ac == NULL) return;
    ac->fan = (fan > MIDEA_FAN_HIGH) ? MIDEA_FAN_AUTO : fan;
}

/** @brief IR_MideaAC_GetFan */
uint8_t IR_MideaAC_GetFan(const IR_MideaAC_t *ac)
{
    return (ac) ? ac->fan : MIDEA_FAN_AUTO;
}

/** @brief IR_MideaAC_SetTemp */
void IR_MideaAC_SetTemp(IR_MideaAC_t *ac, uint8_t temp)
{
    if (ac == NULL) return;

    if (temp < MIDEA_TEMP_MIN_C)
        temp = MIDEA_TEMP_MIN_C;
    if (temp > MIDEA_TEMP_MAX_C)
        temp = MIDEA_TEMP_MAX_C;

    ac->temp = temp;
}

/** @brief IR_MideaAC_GetTemp */
uint8_t IR_MideaAC_GetTemp(const IR_MideaAC_t *ac)
{
    return (ac) ? ac->temp : MIDEA_TEMP_MIN_C;
}

/** @brief IR_MideaAC_SetSleep */
void IR_MideaAC_SetSleep(IR_MideaAC_t *ac, bool on)
{
    if (ac) ac->sleep = on;
}

/** @brief IR_MideaAC_GetSleep */
bool IR_MideaAC_GetSleep(const IR_MideaAC_t *ac)
{
    return (ac) ? ac->sleep : false;
}

/**
 * @brief  IR_MideaAC_Encode — 将状态编码为 48bit 协议帧
 *
 * @param  ac   状态结构体指针
 * @retval 48-bit 编码值
 */
uint64_t IR_MideaAC_Encode(const IR_MideaAC_t *ac)
{
    if (ac == NULL) return 0;

    uint64_t state = 0;

    /* ===  5-4: RN02A/BG(X)  ===
     *  byte5=0xB2(Header=0x16,Type=Special)
     * byte4=0x4D  byte3~byte1
     *  Type=Command  */
    uint8_t byte5 = 0xB2;
    uint8_t byte4 = 0x4D;

    /* ===  3 (bits 31:24) === */
        /* byte3: RN02A/BG(X) Special encoding - bit7 = mode (0=Cool, 1=Auto) */
    /* byte3/byte2: fan speed encoding (verified by 12 captures) */
    uint8_t byte3, byte2;
    if (ac->mode == MIDEA_MODE_AUTO || ac->mode == MIDEA_MODE_DRY) {
        byte3 = 0x1F; byte2 = 0xE0;
    } else {
        switch (ac->fan) {
            case MIDEA_FAN_AUTO: byte3 = 0xBF; byte2 = 0x40; break;
            case MIDEA_FAN_LOW:  byte3 = 0x9F; byte2 = 0x60; break;
            case MIDEA_FAN_MED:  byte3 = 0x5F; byte2 = 0xA0; break;
            case MIDEA_FAN_HIGH: byte3 = 0x3F; byte2 = 0xC0; break;
        }
    }
 
    /* byte1: temperature encoding (from 14 captured data points) */
    static const uint8_t temp_lookup[14] = {
        0x00, 0x10, 0x30, 0x20, 0x60, 0x70, 0x50,
        0x40, 0xC0, 0xD0, 0x90, 0x80, 0xB0, 0xA0
    };
    uint8_t idx = (ac->temp < 17) ? 0 : ((ac->temp > 30) ? 13 : (ac->temp - 17));
    uint8_t byte1 = temp_lookup[idx];
    /* Mode byte1 adjustment (verified by captured data) */
    if (ac->mode == MIDEA_MODE_AUTO) { byte1 = byte1 | 0x08; }
    else if (ac->mode == MIDEA_MODE_DRY) { byte1 = byte1 | 0x04; }
    else if (ac->mode == MIDEA_MODE_HEAT) { byte1 = byte1 | 0x0C; }
    else if (ac->mode == MIDEA_MODE_FAN) { byte1 = 0xE4; }

    /*  48-bit MSB  */
    /* state = byte5 << 40 | byte4 << 32 | byte3 << 24 | byte2 << 16 | byte1 << 8 | byte0 */
    /*  byte0checksum */
    state = ((uint64_t)byte5 << 40)
          | ((uint64_t)byte4 << 32)
          | ((uint64_t)byte3 << 24)
          | ((uint64_t)byte2 << 16)
          | ((uint64_t)byte1 << 8);

    /*  0  XOR(byte1,byte2,byte3) */
    uint8_t cksum = (uint8_t)(((state >> 8) & 0xFF) ^ ((state >> 16) & 0xFF) ^ ((state >> 24) & 0xFF));
    state |= (uint64_t)cksum;

    return state;
}

/**
 * @brief  IR_MideaAC_CalcChecksum — 计算 Midea 校验和（RN02A/BG(X) 变体）
 *         采用 XOR(byte1, byte2, byte3) 方式
 * @param  state  48bit 状态值
 * @retval 校验和字节
 */
uint8_t IR_MideaAC_CalcChecksum(uint64_t state)
{
    /* RN02A/BG(X)  XOR(byte1, byte2, byte3)  */
    return (uint8_t)(((state >> 8) & 0xFF) ^ ((state >> 16) & 0xFF) ^ ((state >> 24) & 0xFF));
}

/**
 * @brief  IR_MideaAC_Send — 发送 Midea 空调指令
 *
 * 等效 IRremoteESP8266 sendMidea。发送序列（每次重复）:
 *   Phase 0,1: HDR_MARK + HDR_SPACE
 *            + 6 bytes data (8bit MSB per byte)
 *            + BIT_MARK + MIN_GAP
 *   间隔: 100ms
 *
 * @param  state   48bit 编码值
 * @param  repeat  重复次数（实际发送 = repeat+1）
 */
void IR_MideaAC_Send(uint64_t state, uint16_t repeat)
{
    for (uint16_t r = 0; r <= repeat; r++)
    {
        uint64_t data = state;

        for (uint8_t phase = 0; phase < 2; phase++)
        {

            IR_Mark(MIDEA_HDR_MARK);
            IR_Space(MIDEA_HDR_SPACE);

            /* MSB  */
            for (int16_t i = (int16_t)(MIDEA_BITS - 8); i >= 0; i -= 8)
            {
                uint8_t segment = (uint8_t)((data >> (uint8_t)i) & 0xFF);
                IR_SendData(MIDEA_BIT_MARK, MIDEA_ONE_SPACE,
                            MIDEA_BIT_MARK, MIDEA_ZERO_SPACE,
                            (uint64_t)segment, 8, true);
            }


            IR_Mark(MIDEA_BIT_MARK);
            IR_Space(MIDEA_MIN_GAP);

            /* RN02A/BG(X) variant: no inversion, both phases send same data */
        }


        IR_Space(IR_DEFAULT_MESSAGE_GAP);
    }
}

/** @brief IR_MideaAC_SendState */
void IR_MideaAC_SendState(IR_MideaAC_t *ac, uint16_t repeat)
{
    if (ac == NULL) return;

    uint64_t state = IR_MideaAC_Encode(ac);
    IR_MideaAC_Send(state, repeat);
}

/** @brief IR_MideaAC_SendSpecial */
void IR_MideaAC_SendSpecial(uint64_t special_cmd, uint16_t repeat)
{
    IR_MideaAC_Send(special_cmd, repeat);
}







