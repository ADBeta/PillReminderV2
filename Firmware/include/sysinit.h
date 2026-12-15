/******************************************************************************
* Bare metal System Initialisation functions. e.g
* System Clock
* Option Bytes
* Boot Modes
* Peripheral Init
*
* Version 1.0
* 06 Sep 2026
* ADBeta
******************************************************************************/
#ifndef H_SYSINIT
#define H_SYSINIT

#include "stm32g030xx.h"

/*** Definitions *************************************************************/
#define MCU_SYSCLK_HZ 8000000UL




/*** Variables ***************************************************************/
extern volatile uint32_t _systick_ms;


/*** Initialisation Functions ************************************************/
/// @brief Initialises the RCC and System Clock
/// @param None
/// @return None
void init_sysclk(void);


/// @brief Initialises the SysTick to provide a 1ms tick
/// @param None
/// @return None
void init_systick(void);


/// @brief Initialises the RTC
/// @param None
/// @return None
void init_rtc(void);



/*** Helper Functions ********************************************************/
/// @brief Delays the system for the given number of Milliseoncds
/// @param ms, Milliseconds to delay
/// @return None
void delay_systick_ms(const uint32_t ms);


#endif
