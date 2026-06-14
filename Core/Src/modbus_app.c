/*
 * modbus_app.c - FreeModbus Application Layer Callbacks
 *
 * Holding register map for AC IR Controller:
 *   0x0001  AC_BRAND   R/W   Brand selection (0=Midea)
 *   0x0002  AC_CTRL    R/W   Control word (bit-packed)
 *   0x0003  AC_TEMP    R/W   Target temperature (16~30)
 *   0x0004  AC_SEND     W    Write 1 to trigger IR send
 *
 * Strategy: config-first, then trigger.
 * Master writes AC_CTRL + AC_TEMP, then writes AC_SEND=1
 * to send exactly one IR transmission.
 */

/* ----------------------- Includes -----------------------------------------*/
#include "mb.h"
#include "ir/ir_midea.h"

/* ----------------------- Register address defines -------------------------*/
#define REG_AC_BRAND                    ((USHORT)0x0001)
#define REG_AC_CTRL                     ((USHORT)0x0002)
#define REG_AC_TEMP                     ((USHORT)0x0003)
#define REG_AC_SEND                     ((USHORT)0x0004)

/* ----------------------- AC_CTRL bit field masks --------------------------*/
#define CTRL_POWER                      ((USHORT)0x0001)  /* bit0  */
#define CTRL_MODE                       ((USHORT)0x000E)  /* bit1-3 */
#define CTRL_FAN_SPD                    ((USHORT)0x0030)  /* bit4-5 */
#define CTRL_SLEEP                      ((USHORT)0x0040)  /* bit6  */
#define CTRL_SWING                      ((USHORT)0x0080)  /* bit7  */
#define CTRL_TURBO                      ((USHORT)0x0100)  /* bit8  */
#define CTRL_LIGHT                      ((USHORT)0x0200)  /* bit9  */
#define CTRL_ECO                        ((USHORT)0x0400)  /* bit10 */

/* ----------------------- Register storage ---------------------------------*/
static USHORT   usRegAC_BRAND   = 0;
static USHORT   usRegAC_CTRL    = 0;
static USHORT   usRegAC_TEMP    = 25;  /* default 25C */
static USHORT   usRegAC_SEND    = 0;

/* ----------------------- Callback implementations -------------------------*/

eMBErrorCode
eMBRegHoldingCB( UCHAR * pucRegBuffer, USHORT usAddress,
                 USHORT usNRegs, eMBRegisterMode eMode )
{
    eMBErrorCode eStatus = MB_ENOERR;
    USHORT i;

    if ( eMode == MB_REG_WRITE )
    {
        /* Master is writing registers: update local storage */
        for ( i = 0; i < usNRegs; i++ )
        {
            USHORT usRegAddr = usAddress + i;
            USHORT usValue   = ( USHORT )( pucRegBuffer[2 * i] << 8 ) |
                               ( USHORT )( pucRegBuffer[2 * i + 1] );

            switch ( usRegAddr )
            {
            case REG_AC_BRAND:
                usRegAC_BRAND = usValue;
                break;

            case REG_AC_CTRL:
                usRegAC_CTRL = usValue;
                break;

            case REG_AC_TEMP:
                if ( usValue >= 16 && usValue <= 30 )
                {
                    usRegAC_TEMP = usValue;
                }
                break;

            case REG_AC_SEND:
            {
                /* Only trigger IR send on non-zero write */
                if ( usValue != 0 )
                {
                switch ( usRegAC_BRAND )
                {
                case 0:  /* Midea */
                {
                    IR_MideaAC_t ac;
                    IR_MideaAC_Init( &ac );

                    /* Parse AC_CTRL bit fields */
                    IR_MideaAC_SetPower( &ac,
                        ( usRegAC_CTRL & CTRL_POWER ) ? true : false );
                    IR_MideaAC_SetMode( &ac,
                        ( uint8_t )( ( usRegAC_CTRL & CTRL_MODE ) >> 1 ) );
                    IR_MideaAC_SetFan( &ac,
                        ( uint8_t )( ( usRegAC_CTRL & CTRL_FAN_SPD ) >> 4 ) );
                    IR_MideaAC_SetTemp( &ac, ( uint8_t )usRegAC_TEMP );
                    IR_MideaAC_SetSleep( &ac,
                        ( usRegAC_CTRL & CTRL_SLEEP ) ? true : false );

                    /* Send IR signal (repeat=1: send twice as standard) */
                    IR_MideaAC_SendState( &ac, 1 );
                    break;
                }

                default:
                    /* Unknown brand: do nothing */
                    break;
                }
                }  /* close if (usValue != 0) */
                break;
            }

            default:
                eStatus = MB_ENOREG;
                break;
            }
        }
    }
    else
    {
        /* Master is reading registers: copy local storage to buffer */
        for ( i = 0; i < usNRegs; i++ )
        {
            USHORT usRegAddr = usAddress + i;
            USHORT usValue   = 0;

            switch ( usRegAddr )
            {
            case REG_AC_BRAND:  usValue = usRegAC_BRAND; break;
            case REG_AC_CTRL:   usValue = usRegAC_CTRL;  break;
            case REG_AC_TEMP:   usValue = usRegAC_TEMP;  break;
            case REG_AC_SEND:   usValue = 0;              break;
            default:
                eStatus = MB_ENOREG;
                break;
            }

            pucRegBuffer[2 * i]     = ( UCHAR )( usValue >> 8 );
            pucRegBuffer[2 * i + 1] = ( UCHAR )( usValue & 0xFF );
        }
    }

    return eStatus;
}

/* ----------------------- Input register callback --------------------------*/

eMBErrorCode
eMBRegInputCB( UCHAR * pucRegBuffer, USHORT usAddress,
               USHORT usNRegs )
{
    /* TODO: return sensor/status data */
    return MB_ENOERR;
}
