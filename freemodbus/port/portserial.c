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
        MB_USART->CR1 |= MB_USART_CR1_TXEIE;

        /* Set RS485 to TX mode BEFORE enabling TXE interrupt.
         * This ensures the transceiver is driving before any byte
         * reaches the wire (the TXE flag is already set when DR is
         * empty, so the ISR fires almost immediately).
         */
        MB_RS485_TX_ENABLE();
    }
    else
    {
        MB_USART->CR1 &= ~MB_USART_CR1_TXEIE;

        /* ----------------------------------------------------------------
         * FIX: Wait for Transmission Complete before switching to RX mode
         *
         * The TXE interrupt fires when the data register (DR) is empty,
         * meaning the byte has been moved to the shift register.  However,
         * the byte is still being shifted out on the wire — the last stop
         * bit has NOT yet been sent.
         *
         * If we switch RS485 to RX mode (driver disabled) at this point,
         * the tail of the last byte is electrically truncated on the bus,
         * causing the master to receive a short/corrupted frame.
         *
         * The TC flag is set by hardware only after the shift register
         * empties AND the last stop bit has been sent.  Spin-wait for it.
         *
         * At 9600 baud (11 bits/byte) the wait is ~1.15 ms per byte —
         * acceptable in this ISR context.
         * -------------------------------------------------------------- */
        while ( !( MB_USART->SR & USART_SR_TC ) )
        {
        }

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
