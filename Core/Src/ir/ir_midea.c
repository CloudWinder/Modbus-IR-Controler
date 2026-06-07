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
  *         -  48bit
  */
const uint64_t kMideaACToggleSwingV  = 0xA202FFFFFF7EULL;  /**< RN02A/BG(X)  KAYSUN  */
const uint64_t kMideaACToggleEcono   = 0xA202FFFFFF7EULL;
const uint64_t kMideaACToggleLight   = 0xA208FFFFFF75ULL;
const uint64_t kMideaACToggleTurbo   = 0xA209FFFFFF74ULL;
const uint64_t kMideaACToggleSelfClean = 0xA20DFFFFFF70ULL;
const uint64_t kMideaACToggle8CHeat  = 0xA20FFFFFFF73ULL;  /**< 8 */
const uint64_t kMideaACQuietOn       = 0xA212FFFFFF6EULL;
const uint64_t kMideaACQuietOff      = 0xA213FFFFFF6FULL;

/* Private function prototypes -----------------------------------------------*/

/** @brief -----------------------------------------------*/ */
static uint8_t ReverseBits(uint8_t x)
{
    /*  US Patent 5,200,919  */
    x = ((x & 0x55) << 1) | ((x >> 1) & 0x55);
    x = ((x & 0x33) << 2) | ((x >> 2) & 0x33);
    x = ((x & 0x0F) << 4) | ((x >> 4) & 0x0F);
    return x;
}
 
/** @brief func */
 static uint8_t CelsiusToFahrenheit(uint8_t c)
 {
     return (uint8_t)((uint16_t)c * 9U / 5U + 32U);
 }
 
/** @brief c) */
 static uint8_t FahrenheitToCelsius(uint8_t f)
 {
     return (uint8_t)(((uint16_t)f - 32U) * 5U / 9U);
 }

/* Exported functions --------------------------------------------------------*/

/** @brief IR_MideaAC_Init */
  *         Power On, Mode Auto, Fan Auto, Temp 25
  * @param  ac   Parameter description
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

/** @brief func */
  * LSB  MSB  7
  *   Byte 5: [Header(5)[Type(3)          bits 47:40
  *   Byte 4: [Power(1)[Sleep(1)[0[Fan(2)[Mode(3)   bits 39:32
  *   Byte 3: [0[0[useF(1)[Temp(5)      bits 31:24
  *   Byte 2: [0[BeepD(1)[OffTimer(6)[0  bits 23:16
  *   Byte 1: [0[disableS(1)[SensorTemp(7)  bits 15:8
  *   Byte 0: [Checksum(8)                  bits 7:0
  *
  * @param  ac   Parameter description
  * @retval Return value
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
    uint8_t byte3 = 0x3F;
    byte3 |= ((ac->mode == MIDEA_MODE_AUTO) ? 1U : 0U) << 7;

    /* byte2: bit7 = fan (0=Auto, 1=High), bit6 = ON indicator */
    uint8_t byte2 = 0x40;
    byte2 |= ((ac->fan == MIDEA_FAN_HIGH) ? 1U : 0U) << 7;

    /* byte1: temperature encoding (from 8 captured data points) */
    static const uint8_t temp_lookup[14 = {
        0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x50,
        0x40, 0xC0, 0xD0, 0x90, 0x90, 0x90, 0x90
    };
    uint8_t idx = (ac->temp < 17) ? 0 : ((ac->temp > 30) ? 13 : (ac->temp - 17));
    uint8_t byte1 = temp_lookup[idx;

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

/** @brief func */
  *  IR_MideaAC::calcChecksum
  *   1.  state  1~5 0
  *   2.
  *   3.
  *   4. sum = 256 - sum
  *   5.  sum
  *
  * @param  state   Parameter description
  * @retval Return value
  */
uint8_t IR_MideaAC_CalcChecksum(uint64_t state)
{
    /* RN02A/BG(X)  XOR(byte1, byte2, byte3)  */
    return (uint8_t)(((state >> 8) & 0xFF) ^ ((state >> 16) & 0xFF) ^ ((state >> 24) & 0xFF));
}

/** @brief func */
  *  IRremoteESP8266 sendMidea
  *   for repeat:
  *     for phase = 0, 1:
  *       HEADER: mark(MIDEA_HDR_MARK) + space(MIDEA_HDR_SPACE)
  *       DATA:    8bit MSB  BIT_MARK + ONE/ZERO_SPACE
  *       FOOTER: mark(MIDEA_BIT_MARK) + space(MIDEA_MIN_GAP)
 *       RN02A/BG(X)
  *     gap(100ms)
  *
  * @param  state   Parameter description
  * @param  repeat   Parameter description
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








