/******************************************************************************
* Bare metal System Initialisation functions. e.g
* System Clock
* Option Bytes
* Boot Modes
* Peripheral Init
*
* ADBeta
******************************************************************************/
#include "stm32g030xx.h"
#include "sysinit.h"

/*** Variables ***************************************************************/
volatile uint32_t _systick_ms = 0;


/*** Static Functions ********************************************************/
void SysTick_Handler(void)
{ ++_systick_ms; }


/*** Initialisation Functions ************************************************/
void init_sysclk(void)
{
	// Enable HSI16 Source and wait for it to be ready
	RCC->CR |= RCC_CR_HSION;
	while((RCC->CR & RCC_CR_HSIRDY) == 0);

	// Set the AHB/APB Prescaler (AHB=2 = 8MHz   APB = AHB/1 = 8MHz)
	RCC->CFGR &= ~(RCC_CFGR_HPRE_Msk | RCC_CFGR_PPRE_Msk);
	RCC->CFGR |= RCC_CFGR_HPRE_3;

	// Select HSI as the SYSCLK and wait for it to finish selecting
	RCC->CFGR &= ~RCC_CFGR_SW;
	RCC->CFGR |=  RCC_CFGR_SW_HSISYS;
	while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSISYS);	
}


void init_systick(void)
{
	// Set SysTick to highest priority
	NVIC_SetPriority(SysTick_IRQn, 0);

	// Set the SysTick to 1ms
	SysTick->LOAD = (MCU_SYSCLK_HZ / 1000) - 1;

	// Reset the Current Value
	SysTick->VAL = 0;

	// Set the CLK to HCLK, Enable Interrupt, and Enable Counter
	SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}



void init_rtc(void)
{
	// Enable the PWR Peripheral Clock
	RCC->APBENR1 |= RCC_APBENR1_PWREN;

	// Enable the RTC APB Clock
	RCC->APBENR1 |= RCC_APBENR1_RTCAPBEN;
	
	// Set the DBP Bit to allow access RTC domain
	PWR->CR1 |= PWR_CR1_DBP;
	
	// Enable the LSE Clock and wait for it to enable
	RCC->BDCR |= RCC_BDCR_LSEON;
	while((RCC->BDCR & RCC_BDCR_LSERDY) == 0);
	
	// Select the RTC Clock source
	RCC->BDCR &= ~RCC_BDCR_RTCSEL_Msk;
	RCC->BDCR |=  RCC_BDCR_RTCSEL_0;

	// Enable RTC Clock
	RCC->BDCR |= RCC_BDCR_RTCEN;

	// Unlock RTC registers
	RTC->WPR = 0xCA;
	RTC->WPR = 0x53;

	// Enter RTC initialization mode
	RTC->ICSR |= RTC_ICSR_INIT;
	while((RTC->ICSR & RTC_ICSR_INITF) == 0);

	// Set the Prescaler
	// [LSE] 32768 / ([ASync] 128 * [Sync] 256) = 1 Hz
	// NOTE: MUST be done in two writes
	RTC->PRER = (127U << RTC_PRER_PREDIV_A_Pos);
	RTC->PRER = (127U << RTC_PRER_PREDIV_A_Pos)	| (255U << RTC_PRER_PREDIV_S_Pos);

	// Exit initialization mode
	RTC->ICSR &= ~RTC_ICSR_INIT;

	// Lock RTC registers again
	RTC->WPR = 0xFF;
}


/*** Helper Functions ********************************************************/
void delay_systick_ms(const uint32_t ms)
{
	uint32_t start_ms = _systick_ms;
	while((_systick_ms - start_ms) < ms);
}
