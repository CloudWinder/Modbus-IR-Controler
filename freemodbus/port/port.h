/*
 * FreeModbus Libary: STM32F103 (STM32Cube HAL) Port
 * Adapted from MSP430 port for Modbus IR Controller project
 *
 * Platform type definitions and critical section abstraction.
 * All MCU-specific types (BOOL, UCHAR, USHORT, etc.) are preserved
 * from the original FreeModbus port layer for full compatibility.
 */

#ifndef _PORT_H
#define _PORT_H

/* ----------------------- Platform includes --------------------------------*/

#include "main.h"

/* ----------------------- Defines ------------------------------------------*/
#define INLINE inline

#ifdef __cplusplus
#define PR_BEGIN_EXTERN_C           extern "C" {
#define PR_END_EXTERN_C             }
#else
#define PR_BEGIN_EXTERN_C
#define PR_END_EXTERN_C
#endif

#define ENTER_CRITICAL_SECTION( )   EnterCriticalSection( )
#define EXIT_CRITICAL_SECTION( )    ExitCriticalSection( )
#define assert( expr )

/* ----------------------- Type definitions ---------------------------------*/

#ifndef BOOL
typedef char    BOOL;
#endif

typedef unsigned char UCHAR;

typedef char    CHAR;

typedef unsigned short USHORT;
typedef short   SHORT;

typedef unsigned long ULONG;
typedef long    LONG;

#ifndef TRUE
#define TRUE            1
#endif

#ifndef FALSE
#define FALSE           0
#endif

/* ----------------------- Function prototypes ------------------------------*/

void            EnterCriticalSection( void );
void            ExitCriticalSection( void );

#endif
