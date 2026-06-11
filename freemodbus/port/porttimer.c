/*
 * FreeModbus Libary: STM32F103 (STM32Cube HAL) Port
 * Adapted from MSP430 port for Modbus IR Controller project
 *
 * Modbus 3.5 character timeout timer.
 * TIM4 is reconfigured from its CubeMX defaults (Prescaler=71, Period=65535)
 * to generate periodic interrupts at 50¦Ìs per tick.
 *
 * Timer Configuration:
 *   TIM4 clock: 72 MHz (APB1 = 36MHz, timer clock = 2 * APB1)
 *   PSC = 3599 ¡ú counter clock = 72MHz / 3600 = 20 kHz = 50 ¦Ìs/tick
 *   ARR = usTim1Timeout50us - 1  (timeout value provided by FreeModbus core)
 *
 * For 9600 baud (3.5 char ¡Ö 4ms):
 *   usTim1Timeout50us ¡Ö 80  ¡ú  ARR = 79  ¡ú  timeout = 80 * 50¦Ìs = 4.0ms
 */

/* ----------------------- Platform includes --------------------------------*/
#include "port.h"

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbport.h"

/* ----------------------- Defines ------------------------------------------*/
/* Timer clock frequency = 72 MHz (APB1 prescaler=2, so TIM clk = 2 * APB1) */
#define MB_TIM_CLK_HZ               ((uint32_t)72000000)

/* Desired tick = 50 ¦Ìs = 20 kHz ¡ú PSC = (72MHz / 20kHz) - 1 = 3599 */
#define MB_TIM_PSC                  ((uint16_t)3599)

/* TIM4 is the dedicated Modbus timeout timer */
#define MB_TIM                      TIM4
#define MB_TIM_DIER_UIE             ((uint16_t)0x0001)  /* Bit 0: Update interrupt enable */
#define MB_TIM_SR_UIF               ((uint16_t)0x0001)  /* Bit 0: Update interrupt flag */
#define MB_TIM_CR1_CEN              ((uint16_t)0x0001)  /* Bit 0: Counter enable */
#define MB_TIM_EGR_UG               ((uint16_t)0x0001)  /* Bit 0: Update generation */

/* ----------------------- Start implementation -----------------------------*/

BOOL
xMBPortTimersInit( USHORT usTim1Timeout50us )
{
    BOOL bInitialized = TRUE;

    /*
     * Reconfigure TIM4 for Modbus 3.5 character timeout.
     * CubeMX initially configures TIM4 with Prescaler=71, Period=65535.
     * We override those values here for the Modbus tick rate.
     * Subsequent calls to eMBInit may re-enter this function with a
     * different timeout value (e.g., after baud rate change).
     */

    /* 1. Stop the timer before reconfiguration */
    MB_TIM->CR1 &= ~MB_TIM_CR1_CEN;

    /* 2. Set prescaler for 50 ¦Ìs per tick:
     *    PSC = (timer_clock / desired_freq) - 1
     *        = (72000000 / 20000) - 1
     *        = 3600 - 1 = 3599
     */
    MB_TIM->PSC = MB_TIM_PSC;

    /* 3. Set auto-reload value:
     *    The timeout is usTim1Timeout50us ticks at 50 ¦Ìs/tick.
     *    ARR = usTim1Timeout50us - 1  (counter counts from 0 to ARR)
     */
    if ( usTim1Timeout50us > 1 )
    {
        MB_TIM->ARR = ( uint16_t )( usTim1Timeout50us - 1 );
    }
    else
    {
        /* Minimum timeout of 1 tick (50 ¦Ìs) */
        MB_TIM->ARR = 0;
    }

    /* 4. Generate update event to load PSC and ARR shadow registers */
    MB_TIM->EGR = MB_TIM_EGR_UG;

    /* 5. Clear any pending update interrupt flag */
    MB_TIM->SR = ( uint16_t )( ~MB_TIM_SR_UIF );

    return bInitialized;
}

void
vMBPortTimersEnable( void )
{
    /*
     * Enable the Modbus timeout timer.
     * Order matters:
     *   1) Reset counter to zero (fresh timeout interval)
     *   2) Enable update interrupt
     *   3) Start counter
     */

    /* Reset counter to ensure full timeout interval from now */
    MB_TIM->CNT = 0;

    /* Enable update interrupt (UIE bit in DIER) */
    MB_TIM->DIER |= MB_TIM_DIER_UIE;

    /* Start the counter (CEN bit in CR1) */
    MB_TIM->CR1 |= MB_TIM_CR1_CEN;
}

void
vMBPortTimersDisable( void )
{
    /*
     * Disable the Modbus timeout timer.
     * Order: disable interrupt first, then stop the counter.
     */

    /* Disable update interrupt */
    MB_TIM->DIER &= ~MB_TIM_DIER_UIE;

    /* Stop the counter */
    MB_TIM->CR1 &= ~MB_TIM_CR1_CEN;
}

void
xMBPortTimersClose( void )
{
    vMBPortTimersDisable();
}

/* ---------------------------------------------------------------------------
 * Timer Interrupt Service Helper
 *
 * Called from TIM4_IRQHandler() in stm32f1xx_it.c (USER CODE section).
 * Checks UIF flag, clears it, and notifies the Modbus protocol stack.
 * -------------------------------------------------------------------------*/
void
prvvTIM4TimerISR( void )
{
    if ( MB_TIM->SR & MB_TIM_SR_UIF )
    {
        /*
         * Clear UIF by writing 0 to it.
         * Writing 1 to other status bits in SR has no effect
         * (they are read-only via write-1-unaffected scheme).
         * Writing ~UIF = 0xFFFE preserves all other bits.
         */
        MB_TIM->SR = ( uint16_t )( ~MB_TIM_SR_UIF );

        /* Notify the Modbus protocol stack that the timer expired */
        if ( pxMBPortCBTimerExpired != NULL )
        {
            ( void )pxMBPortCBTimerExpired();
        }
    }
}

/* ---------------------------------------------------------------------------
 * Blocking Millisecond Delay
 *
 * Used by the ASCII mode's wait-before-send mechanism
 * (MB_ASCII_TIMEOUT_WAIT_BEFORE_SEND_MS).  Not called in RTU mode.
 * Implementation delegates to HAL_Delay for simplicity.
 * -------------------------------------------------------------------------*/
void
vMBPortTimersDelay( USHORT usTimeOutMS )
{
    HAL_Delay( ( uint32_t )usTimeOutMS );
}
