/*
 * FreeModbus Libary: STM32F103 Port (Critical Section Protected)
 * Adapted from MSP430 port for Modbus IR Controller project
 *
 * xMBPortEventPost and xMBPortEventGet are protected with
 * ENTER_CRITICAL_SECTION/EXIT_CRITICAL_SECTION to prevent
 * race conditions when Post is called from ISR context
 * (USART2 RX/TX, TIM4) while Get is called from main loop context (eMBPoll).
 */

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbport.h"
#include "port.h"

/* ----------------------- Variables ----------------------------------------*/
static eMBEventType eQueuedEvent;
static BOOL     xEventInQueue;

/* ----------------------- Start implementation -----------------------------*/
BOOL
xMBPortEventInit( void )
{
    xEventInQueue = FALSE;
    return TRUE;
}

BOOL
xMBPortEventPost( eMBEventType eEvent )
{
    ENTER_CRITICAL_SECTION();

    /*
     * Write data before signaling availability.
     * This ordering ensures that xMBPortEventGet() never observes
     * xEventInQueue == TRUE while eQueuedEvent still holds a stale value,
     * even if this function is preempted between the two assignments.
     */
    eQueuedEvent = eEvent;
    xEventInQueue = TRUE;

    EXIT_CRITICAL_SECTION();
    return TRUE;
}

BOOL
xMBPortEventGet( eMBEventType * eEvent )
{
    BOOL            xEventHappened = FALSE;

    ENTER_CRITICAL_SECTION();

    if( xEventInQueue )
    {
        *eEvent = eQueuedEvent;
        xEventInQueue = FALSE;
        xEventHappened = TRUE;
    }

    EXIT_CRITICAL_SECTION();

    return xEventHappened;
}
