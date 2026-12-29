/******************************************************************************
*
*
*
*
*
******************************************************************************/
#include "stm32g0xx.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "rtc.h"


/*** Static helper functions *************************************************/
/// @brief Clamps a value between a minimum and maximum
/// @param x Input value
/// @param min Minimum allowed value
/// @param max Maximum allowed value
#define CLAMP(x, min, max) \
	(((x) < (min)) ? (min) : (((x) > (max)) ? (max) : (x)))


/// @brief Converts a given uint8 to a BCD Hex number
/// @param u8, value to convert to BCD
#define U8_TO_BCD(u8) \
	((((u8) / 10U) << 4) | ((u8) % 10U))


/// @brief Converts a given BCD Hex Value to a uint8 value
/// @param bcd, Hex BCD Value to convert
#define BCD_TO_U8(bcd) \
	((((bcd) >> 4) & 0x0F) * 10 + ((bcd) & 0x0F))



/*** Function Definitions ****************************************************/
void rtc_enable_lcso(void)
{
	// Enable GPIOA, and set up PA2 as AF0
	RCC->IOPENR   |= RCC_IOPENR_GPIOAEN;
	GPIOA->MODER  &= ~(3UL << GPIO_MODER_MODE2_Pos);
	GPIOA->MODER  |=  (2UL << GPIO_MODER_MODE2_Pos);
	GPIOA->AFR[0] &= ~(0xFUL << GPIO_AFRL_AFSEL2_Pos);

	// Push-pull, no pull-up/down
	GPIOA->OTYPER &= ~(1UL << 2);
	GPIOA->PUPDR  &= ~(3UL << GPIO_PUPDR_PUPD2_Pos);

	// Enable PWR Peripheral Clock
	RCC->APBENR1 |= RCC_APBENR1_PWREN;

	// Enable access to backup domain and wait until it is ready
	PWR->CR1 |= PWR_CR1_DBP;
	while((PWR->CR1 & PWR_CR1_DBP) == 0);

	// Wait for LSE oscillator
	while((RCC->BDCR & RCC_BDCR_LSERDY) == 0);
	
	// Select LSE as the source for LCSO, and enable LCSO
	RCC->BDCR |= RCC_BDCR_LSCOSEL;
	RCC->BDCR |= RCC_BDCR_LSCOEN;
}


void rtc_disable_lsco(void)
{
	// Disable LSCO
	RCC->BDCR &= ~RCC_BDCR_LSCOEN;

	// Set PA2 to analog mode
	GPIOA->MODER &= ~(3UL << GPIO_MODER_MODE2_Pos);
	GPIOA->MODER |=  (3UL << GPIO_MODER_MODE2_Pos);
}


void rtc_set_calibration(const int32_t ppm_milli)
{
	// Convert millippm to calibration pulses, rounded to intage
	// 1ppm = 1.048576 pulses
	const int64_t numerator = (int64_t)ppm_milli * 1048576LL;
	const int32_t pulses = (int32_t)((numerator + 
				            (numerator >= 0 ? 500000000LL : -500000000LL)) / 1000000000LL);

	// Check the calibration is within range
	if(pulses < -511 || pulses > 512)
		return;

	// Wait for previous calibration to finish
	while(RTC->ICSR & RTC_ICSR_RECALPF);


	// Calculate the Calibration Register
	const uint32_t cal_reg = (pulses > 0)
                           ? (RTC_CALR_CALP | (512U - (uint32_t)pulses))
                           : (uint32_t)(-pulses);

	// Unlock RTC registers
	RTC->WPR = 0xCA;
	RTC->WPR = 0x53;

	// Set the Calibration Register
	RTC->CALR = cal_reg;
	
	// Lock RTC registers again
	RTC->WPR = 0xFF;
}


void rtc_set_timedate(const rtc_timedate_t *timedate)
{
	if(timedate == NULL) return;

	// Registers are created before writing
	uint32_t tr = 0, dr = 0;

	
	/*** Time Register ********************/
	// 24 Hour Mode
	if(timedate->is_24hr)
		tr = U8_TO_BCD(CLAMP(timedate->hour, 0, 23)) << RTC_TR_HT_Pos;
	
	// 12 Hour Mode
	if(!timedate->is_24hr) 
	{
		if(timedate->is_pm)   tr |= RTC_TR_PM;
		tr |= U8_TO_BCD(CLAMP(timedate->hour, 1, 12)) << RTC_TR_HT_Pos;
	}

	// Add the Mins and Secs to the time register
	tr |= U8_TO_BCD(CLAMP(timedate->min, 0, 59)) << RTC_TR_MNT_Pos
       |  U8_TO_BCD(CLAMP(timedate->sec, 0, 59)) << RTC_TR_ST_Pos;


	/*** Date Register *********************/
	dr  = U8_TO_BCD(CLAMP(timedate->year,  0, 99U)) << RTC_DR_YT_Pos
	    | (uint32_t)timedate->weekday               << RTC_DR_WDU_Pos
		| U8_TO_BCD(CLAMP(timedate->month, 1, 12U)) << RTC_DR_MT_Pos
		| U8_TO_BCD(CLAMP(timedate->day,   1, 31U)) << RTC_DR_DT_Pos;


	/*** Write Config **********************/
	// Unlock RTC registers
	RTC->WPR = 0xCA;
	RTC->WPR = 0x53;

	// Enter RTC initialization mode
	RTC->ICSR |= RTC_ICSR_INIT;
	while((RTC->ICSR & RTC_ICSR_INITF) == 0);

	// Set the Format bit
	RTC->CR = (RTC->CR & ~RTC_CR_FMT) | ((!timedate->is_24hr) << RTC_CR_FMT_Pos);
	// Set time
	RTC->TR = tr;
	// Set date
	RTC->DR = dr;

	// Exit initialization mode and wait for it to finish
	RTC->ICSR &= ~RTC_ICSR_INIT;
	while(RTC->ICSR & RTC_ICSR_INITF);

	// Clear the Registers Synchronized Flag and wait for Sync
	RTC->ICSR &= ~RTC_ICSR_RSF;
	while((RTC->ICSR & RTC_ICSR_RSF) == 0);
	
	// Lock RTC registers again
	RTC->WPR = 0xFF;
}



void rtc_read_timedate(rtc_timedate_t *timedate)
{
	if(timedate == NULL) return;

	uint32_t tr = RTC->TR;
	uint32_t dr = RTC->DR;

	/*** Time Register *************/
	timedate->is_24hr = ((RTC->CR & RTC_CR_FMT) == 0);

	timedate->hour = BCD_TO_U8(((tr & RTC_TR_HT_Msk) >> (RTC_TR_HT_Pos - 4))
                             | ((tr & RTC_TR_HU_Msk) >> RTC_TR_HU_Pos));

	timedate->min  = BCD_TO_U8(((tr & RTC_TR_MNT_Msk) >> (RTC_TR_MNT_Pos - 4))
                             | ((tr & RTC_TR_MNU_Msk) >> RTC_TR_MNU_Pos));

	timedate->sec  = BCD_TO_U8(((tr & RTC_TR_ST_Msk) >> (RTC_TR_ST_Pos - 4))
                             | ((tr & RTC_TR_SU_Msk) >> RTC_TR_SU_Pos));	

	timedate->is_pm = ((tr & RTC_TR_PM) != 0);


	/*** Date Register **************/
	timedate->year  = BCD_TO_U8(((dr & RTC_DR_YT_Msk)  >> (RTC_DR_YT_Pos  - 4))
                              | ((dr & RTC_DR_YU_Msk) >> RTC_DR_YU_Pos));

	timedate->month = BCD_TO_U8(((dr & RTC_DR_MT_Msk)  >> (RTC_DR_MT_Pos  - 4))
                              | ((dr & RTC_DR_MU_Msk) >> RTC_DR_MU_Pos));
	
	timedate->day   = BCD_TO_U8(((dr & RTC_DR_DT_Msk)  >> (RTC_DR_DT_Pos  - 4))
                              | ((dr & RTC_DR_DU_Msk) >> RTC_DR_DU_Pos));
	
	timedate->weekday = (dr & RTC_DR_WDU_Msk) >> RTC_DR_WDU_Pos;
}



void rtc_set_alarm(const rtc_alarm_select_t alarm, const rtc_timedate_t *timedate, const rtc_alarm_config_t *conf)
{
	if(timedate == NULL || conf == NULL) return;

	
	/*** Create ALRMxR **********/
	uint32_t alrmr = 0;
	// 24 Hour Mode
	if(timedate->is_24hr)
		alrmr = U8_TO_BCD(CLAMP(timedate->hour, 0, 23)) << RTC_ALRMAR_HU_Pos;
	
	// 12 Hour Mode
	if(!timedate->is_24hr)
	{
		if(timedate->is_pm)   alrmr |= RTC_ALRMAR_PM;
		alrmr |= U8_TO_BCD(CLAMP(timedate->hour, 1, 12)) << RTC_ALRMAR_HU_Pos;
	}

	// Add the Mins and Secs to the time register
	alrmr |= U8_TO_BCD(CLAMP(timedate->min, 0, 59)) << RTC_ALRMAR_MNU_Pos
          |  U8_TO_BCD(CLAMP(timedate->sec, 0, 59)) << RTC_ALRMAR_SU_Pos;
	

	/*** Date Register *********************/
	// Alarm On Weekday
	if(conf->weekday)
	{
		alrmr |= RTC_ALRMAR_WDSEL;
		alrmr |= ((uint32_t)timedate->weekday << RTC_ALRMAR_DU_Pos);
	} else {
	// Alarm On Date
		alrmr |= U8_TO_BCD(CLAMP(timedate->day, 1, 31)) << RTC_ALRMAR_DU_Pos;
	}

	/*** Field Masks **********************/
	if(conf->mask_sec)   alrmr |= RTC_ALRMAR_MSK1;
	if(conf->mask_min)   alrmr |= RTC_ALRMAR_MSK2;
	if(conf->mask_hour)  alrmr |= RTC_ALRMAR_MSK3;
	if(conf->mask_date)  alrmr |= RTC_ALRMAR_MSK4;


	/*** Write to Alarm Register **********/
	// Select the given alarm registers
	volatile uint32_t *alarm_reg;
	uint32_t alarm_en, alarm_wf, alarm_scr;


	switch(alarm)
	{
		case RTC_ALARM_A:
			alarm_reg = &RTC->ALRMAR;
			alarm_en  =  RTC_CR_ALRAE | RTC_CR_ALRAIE;
			alarm_wf  =  RTC_ICSR_ALRAWF;
			alarm_scr =  RTC_SCR_CALRAF;
			break;
		case RTC_ALARM_B:
			alarm_reg = &RTC->ALRMBR;
			alarm_en  =  RTC_CR_ALRBE | RTC_CR_ALRBIE;
			alarm_wf  =  RTC_ICSR_ALRBWF;
			alarm_scr =  RTC_SCR_CALRBF;
			break;
		default:
			return;
	}
	
	// Remember if the alarm was enabled before config
	bool was_enabled = (RTC->CR & alarm_en) != 0x00;

	// Unlock RTC registers
	RTC->WPR = 0xCA;
	RTC->WPR = 0x53;

	// Diaable the given alarm while configuring. Wait for it to be ready
	RTC->CR &= ~alarm_en;
	while((RTC->ICSR & alarm_wf) == 0x00);

	// Write the reigster data
	*alarm_reg = alrmr;
	
	// Clear alarm flags and re-enable the alarm
	RTC->SCR  = alarm_scr;
	if(was_enabled) RTC->CR |= alarm_en;

	// Lock RTC registers again
	RTC->WPR = 0xFF;
}


void rtc_read_alarm(const rtc_alarm_select_t alarm, rtc_timedate_t *timedate)
{
	if(timedate == NULL) return;

	uint32_t alrmr;

	// Select which alarm register to use
	switch(alarm)
	{
		case RTC_ALARM_A:
			alrmr = RTC->ALRMAR;
			break;
	
		case RTC_ALARM_B:
			alrmr = RTC->ALRMBR;
			break;

		default:
			return;
	}

	/*** Time Register *************/
	timedate->is_24hr = ((RTC->CR & RTC_CR_FMT) == 0);

	timedate->hour = BCD_TO_U8(((alrmr & RTC_ALRMAR_HT_Msk) >> (RTC_ALRMAR_HT_Pos - 4))
                             | ((alrmr & RTC_ALRMAR_HU_Msk) >> RTC_ALRMAR_HU_Pos));

	timedate->min  = BCD_TO_U8(((alrmr & RTC_ALRMAR_MNT_Msk) >> (RTC_ALRMAR_MNT_Pos - 4))
                             | ((alrmr & RTC_ALRMAR_MNU_Msk) >> RTC_ALRMAR_MNU_Pos));

	timedate->sec  = BCD_TO_U8(((alrmr & RTC_ALRMAR_ST_Msk) >> (RTC_ALRMAR_ST_Pos - 4))
                             | ((alrmr & RTC_ALRMAR_SU_Msk) >> RTC_ALRMAR_SU_Pos));

	timedate->is_pm = ((alrmr & RTC_ALRMAR_PM) != 0);


	/*** Date Register *************/
	// Alarm on weekday
	if(alrmr & RTC_ALRMAR_WDSEL)
	{
		timedate->weekday = (alrmr & RTC_ALRMAR_DU_Msk) >> RTC_ALRMAR_DU_Pos;
		timedate->day = 0;
	} else {
		timedate->day = BCD_TO_U8(((alrmr & RTC_ALRMAR_DT_Msk) >> (RTC_ALRMAR_DT_Pos - 4))
                                | ((alrmr & RTC_ALRMAR_DU_Msk) >> RTC_ALRMAR_DU_Pos));

		timedate->weekday = 0;
	}
	
	// Year and Month are not supported in Alarms
	timedate->year  = 0;
	timedate->month = 0;
}


void rtc_enable_alarm(const rtc_alarm_select_t alarm, const bool en)
{
	// Select the given alarm registers
	uint32_t alarm_en, alarm_flag;


	switch(alarm)
	{
		case RTC_ALARM_A:
			alarm_en   =  RTC_CR_ALRAE | RTC_CR_ALRAIE;
			alarm_flag =  RTC_SCR_CALRAF;
			break;
		case RTC_ALARM_B:
			alarm_en   =  RTC_CR_ALRBE | RTC_CR_ALRBIE;
			alarm_flag =  RTC_SCR_CALRBF;
			break;
		default:
			return;
	}

	// Unlock RTC registers
	RTC->WPR = 0xCA;
	RTC->WPR = 0x53;

	if(en)
	{
		RTC->SCR  =   alarm_flag;
		RTC->CR  |=   alarm_en;
	} else {
		RTC->CR  &= ~(alarm_en);;
	}

	// Lock RTC registers again
	RTC->WPR = 0xFF;
}


void rtc_set_wakeup_timer(const uint16_t seconds)
{
	if(seconds == 0) return;

	// Store the current state of the WUTR enable bits
	const uint32_t en_bits = (RTC->CR & RTC_CR_WUTE) | (RTC->CR & RTC_CR_WUTIE);

	// Unlock RTC registers
	RTC->WPR = 0xCA;
	RTC->WPR = 0x53;

	// Disable the WUTR and WURT Interrupt. Wait for the reg to be writeable
	RTC->CR &= ~(RTC_CR_WUTE | RTC_CR_WUTIE);
	while ((RTC->ICSR & RTC_ICSR_WUTWF) == 0x00);	

	// Clear the Wakeup Timer clock and set it to 1Hz
	RTC->CR &= ~RTC_CR_WUCKSEL;
    RTC->CR |=  RTC_CR_WUCKSEL_2;

	// Set the Wakeup Timer (Seconds -1)
	RTC->WUTR = (uint32_t)seconds - 0x01;

	// Clear pending wakeup flags
	RTC->SCR = RTC_SCR_CWUTF;

	EXTI->RTSR1 |= (1UL << 19);
	EXTI->IMR1  |= (1UL << 19);

	// Re-enable WUTR and Interrupt if it was enabled
	RTC->CR |= en_bits;

	// Re-enable write protection
	RTC->WPR = 0xFF;
}



void rtc_enable_wakeup_timer(const bool en)
{
	// Unlock RTC registers
	RTC->WPR = 0xCA;
	RTC->WPR = 0x53;

	if(en)
	{
		RTC->SCR  =   RTC_SCR_CWUTF;
		RTC->CR  |=   RTC_CR_WUTIE | RTC_CR_WUTE;
	} else {
		RTC->CR  &= ~(RTC_CR_WUTIE | RTC_CR_WUTE);
	}

	// Lock RTC registers again
	RTC->WPR = 0xFF;

}
