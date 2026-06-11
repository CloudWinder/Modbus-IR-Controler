/*
 * FreeModbus Libary: STM32F103 (STM32Cube HAL) Port
 * Adapted from MSP430 port for Modbus IR Controller project
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * Hardware:   USART2 (PA2-TX, PA3-RX) via RS485 transceiver
 * RS485_EN:   PC2  (HAL_GPIO_WritePin: SET=TX, RESET=RX)
 * CubeMX:     USART2 configured at 9600-8N1 in usart.c
 *
 * NOTE: This port does NOT re-initialize USART2 hardware.
 *       Initialization is done by CubeMX (MX_USART2_UART_Init).
 *       If baudrate/parity changes are needed, reconfigure via CubeMX.
 */

/* ----------------------- Platform includes --------------------------------*/
#include "port.h"
#include "gpio.h"

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbport.h"

/* ----------------------- Defines ------------------------------------------*/
/* Dedicated Modbus USART instance */
#define MB_USART                    USART2

/* RS485 direction control - matches CubeMX pin config in main.h/gpio.c */
#define MB_RS485_TX_ENABLE()        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET)
#define MB_RS485_RX_ENABLE()        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET)

/* USART interrupt enable bits in CR1 register */
#define MB_USART_CR1_RXNEIE         ((uint32_t)0x00000020U)
#define MB_USART_CR1_TXEIE          ((uint32_t)0x00000080U)

/* ----------------------- Static variables ---------------------------------*/
static UCHAR   ucGIEWasEnabled = FALSE;
static UCHAR   ucCriticalNesting = 0x00;

/* ----------------------- Start implementation -----------------------------*/

BOOL
xMBPortSerialInit( UCHAR ucPort, ULONG ulBaudRate, UCHAR ucDataBits, eMBParity eParity )
{
    BOOL bResult = FALSE;

    /*
     * USART2 is pre-configured by CubeMX (MX_USART2_UART_Init in usart.c).
     * This function validates that the CubeMX configuration is compatible
     * with the requested Modbus parameters.
     */

    (void)ucPort;

    if ( ulBaudRate != 9600 )
    {
        return FALSE;
    }

    if ( ucDataBits != 8 )
    {
        return FALSE;
    }

    if ( eParity != MB_PAR_NONE )
    {
        return FALSE;
    }

    if ( MB_USART->CR1 & USART_CR1_UE )
    {
        bResult = TRUE;
    }

    return bResult;
}

void
vMBPortSerialEnable( BOOL xRxEnable, BOOL xTxEnable )
{
    ENTER_CRITICAL_SECTION();

    if ( xRxEnable )
    {
        MB_USART->CR1 |= MB_USART_CR1_RXNEIE;
    }
    else
    {
        MB_USART->CR1 &= ~MB_USART_CR1_RXNEIE;
    }

    if ( xTxEnable )
    {
        /*
         * Enable transmitter:
         *   1) Set RS485 DE high (driver enabled)
         *   2) Enable TXE interrupt
         *
         * The TXE flag is already set (DR empty), so the interrupt
         * fires immediately. In the ISR, prvvUART2TxISR() calls
         * pxMBFrameCBTransmitterEmpty(), which sends the first byte
         * (STATE_TX_START in mbrtu.c).
         */
        MB_USART->CR1 |= MB_USART_CR1_TXEIE;
    }
    else
    {
        MB_USART->CR1 &= ~MB_USART_CR1_TXEIE;
    }
    
    if ( xTxEnable )
    {
        MB_RS485_TX_ENABLE();
    }
    else
    {
        MB_RS485_RX_ENABLE();
    }

    EXIT_CRITICAL_SECTION();
}

BOOL
xMBPortSerialPutByte( CHAR ucByte )
{
    MB_USART->DR = ( uint16_t )( ucByte & 0xFF );
    return TRUE;
}

BOOL
xMBPortSerialGetByte( CHAR * pucByte )
{
    *pucByte = ( CHAR )( MB_USART->DR & 0xFF );
    return TRUE;
}

/* --- Interrupt helper functions (called from stm32f1xx_it.c) --- */
void
prvvUART2RxISR( void )
{
    if ( pxMBFrameCBByteReceived != NULL )
    {
        ( void )pxMBFrameCBByteReceived();
    }
}

void
prvvUART2TxISR( void )
{
    if ( pxMBFrameCBTransmitterEmpty != NULL )
    {
        ( void )pxMBFrameCBTransmitterEmpty();
    }
}

/* --- Critical Section Implementation (Nesting-Safe) --- */
void
EnterCriticalSection( void )
{
    if ( ucCriticalNesting == 0 )
    {
        ucGIEWasEnabled = ( __get_PRIMASK() == 0 ) ? TRUE : FALSE;
        __disable_irq();
    }
    ucCriticalNesting++;
}

void
ExitCriticalSection( void )
{
    ucCriticalNesting--;

    if ( ucCriticalNesting == 0 )
    {
        if ( ucGIEWasEnabled )
        {
            __enable_irq();
        }
    }
}
