/*****************************************************************************
* Version 2 of the Pill Reminder box.
* Illuminates an LED when the specified number of hours have elapsed, until the
* Dismiss Button is pressed.
*
* The Reset Button can be used to re-zero the RTC
*
* The device is in DeepSleep mode while Idle, and between the LED reminders.
* This is to allow it to be powered by a sandard Li-Ion Battery.
* The Low Power LED Will blink when the Battery is low.
*
*** Pinout ********************************************************************
* PA0 - Reminder LED 0
* PA1 - Reminder LED 1
* PA2 - Reminder LED 2
* PA3 - Reminder LED 3
*
* PA4 - Indicator LED
* PA5 - Multi-function Button
* PA6 - Battery Status1 Feedback
*
*
*** Notes *********************************************************************
*
*
*
*** TODO **********************************************************************
*
* V1.0
* (c) ADBeta 2026
******************************************************************************/
#include "stm32g0xx.h"
#include "sysinit.h"
#include <stdint.h>
#include <stdbool.h>

#include "gpio.h"
#include "rtc.h"
#include "sw_pwm.h"


//#include <stdio.h>



/*** Configuration Variables *************************************************/
#define REMINDER_HOURS                12
#define WAKEUP_SECS_REMINDER          10



/*** Types and Structs *******************************************************/
/// @brief System State Enumeration Values
typedef enum {
	SYSTEM_STATE_RUNNING      = 0,
	SYSTEM_STATE_BTN_PRESS,
	SYSTEM_STATE_BTN_HOLD,
	SYSTEM_STATE_REMIND
} system_state_t;


// @brief Software PWM Ramp Settings
typedef struct {
	volatile size_t   *v1_ptr;
	size_t             t1;
	volatile size_t   *v2_ptr;
	size_t             t2;
} sw_pwm_ramp_settings_t;



/*** Global variables ********************************************************/
static volatile system_state_t g_sys_state = SYSTEM_STATE_RUNNING; 

/// @brief GPIO Config for Pullup Input
gpio_config_t btn_config = {
	.mode =    GPIO_MODE_INPUT,
	.otype =   GPIO_OUTPUT_TYPE_PUSHPULL,
	.ospeed =  GPIO_OUTPUT_SPEED_LOW,
	.pupdr =   GPIO_PUPDR_PULLUP
};


/// @brief GPIO Config for floating Input
gpio_config_t float_input_config = {
	.mode =    GPIO_MODE_INPUT,
	.otype =   GPIO_OUTPUT_TYPE_PUSHPULL,
	.ospeed =  GPIO_OUTPUT_SPEED_LOW,
	.pupdr =   GPIO_PUPDR_PULLUP
};


/// @brief GPIO config for LED Outputs
gpio_config_t led_config = {
	.mode =    GPIO_MODE_OUTPUT,
	.otype =   GPIO_OUTPUT_TYPE_PUSHPULL,
	.ospeed =  GPIO_OUTPUT_SPEED_LOW,
	.pupdr =   GPIO_PUPDR_NONE
};


/// @brief Current RTC Time and Date values
static const rtc_timedate_t timedate = {
	.year     = 26,
	.month    = 01,
	.day      = 01,
	.weekday  = RTC_WEEKDAY_MONDAY,

	.is_24hr  = true,
	.is_pm    = false,
	.hour     = 00,
	.min      = 00,
	.sec      = 00
};


/// @brief Alarm Configuration for Alarm A
static const rtc_alarm_config_t alarm_config = {
	.weekday      = false,
	.mask_date    = true,
	.mask_hour    = false,
	.mask_min     = true,
	.mask_sec     = true
};


// Reminder LED Variables
#define SW_PWM_MIN       0
#define SW_PWM_MAX       255
#define LED_PIN_COUNT    4
static sw_pwm_pin_t pin_led_array[LED_PIN_COUNT] =	{
	{{GPIOA, 0}, 0},
	{{GPIOA, 1}, 0},
	{{GPIOA, 2}, 0},
	{{GPIOA, 3}, 0}
};


// Misc GPIO Variabled
gpio_pin_t pin_indicator_led   = {GPIOA, 4};
gpio_pin_t pin_function_btn    = {GPIOA, 5};
gpio_pin_t pin_battery_status  = {GPIOA, 6};

/*** SW PWM Animation Ramp Settings ***/
sw_pwm_ramp_settings_t sw_pwm_anim_healthy[6] = {
	{ .v1_ptr = &pin_led_array[0].val, .t1 = SW_PWM_MAX, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[1].val, .t1 = SW_PWM_MAX, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[2].val, .t1 = SW_PWM_MAX, .v2_ptr = &pin_led_array[0].val, .t2 = SW_PWM_MIN },
	{ .v1_ptr = &pin_led_array[3].val, .t1 = SW_PWM_MAX, .v2_ptr = &pin_led_array[1].val, .t2 = SW_PWM_MIN },
	{ .v1_ptr = &pin_led_array[2].val, .t1 = SW_PWM_MIN, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[3].val, .t1 = SW_PWM_MIN, .v2_ptr = NULL }
};


sw_pwm_ramp_settings_t sw_pwm_anim_low_battery[8] = {
	{ .v1_ptr = &pin_led_array[0].val, .t1 = SW_PWM_MAX, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[0].val, .t1 = SW_PWM_MIN, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[3].val, .t1 = SW_PWM_MAX, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[3].val, .t1 = SW_PWM_MIN, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[0].val, .t1 = SW_PWM_MAX, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[0].val, .t1 = SW_PWM_MIN, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[3].val, .t1 = SW_PWM_MAX, .v2_ptr = NULL },
	{ .v1_ptr = &pin_led_array[3].val, .t1 = SW_PWM_MIN, .v2_ptr = NULL },
};



/*** Task Function Declarations **********************************************/
/// @brief Handles Button Press and Hold
/// @param None
/// @return None
void task_button_press(void);


// @brief Handles the Reminder LED Animation
// @param None
// @return None
void task_handle_reminder_leds(void);



/*** Function Declarations ***************************************************/
/// @brief RTC Alarm A Trigger IRQ
/// @param None
/// @return None
void RTC_TAMP_IRQHandler(void);


/// @brief Configures TIM14 to generate a basic interrupt to run the Software
/// PWM Handler Function
/// @param None
/// @return None
static void setup_sw_pwm_timer(void);


/// @brief Configures PA5 to be a EXTI Falling Edge Interrupt for the 
/// multifunction button detection
/// @param None
/// @return None
static void setup_pa5_exti(void);


/// @brief Enable or Disable the SW PWM Timer
/// @param en, True = Enabled   False = Disabled
/// @return None
static void enable_sw_pwm(bool en);


/// @brief Incriments the Alarm A time but the given number of hours to prepare
/// for the next interrupt
/// @param None
/// @return None
static void incriment_alarm(void);


/// @brief Puts the MCU into a deepsleep low-power state until IRQ fires
/// @param None
/// @return None
static void deepsleep(void);


/// @brief Flashes the Indicator LED a given number of times
/// @param, flashes, number of times to flash the LED
/// @return None
void flash_indicator_led(uint16_t flashes);


/// @brief Ramps one or two values to the given targets, NULL val ptr skips that
/// value to ramp
/// @param settings, pointer to ramp settings stuct
/// @return bool done state    true = done     false = not done
bool sw_pwm_ramp_step(sw_pwm_ramp_settings_t *settings);



/*** Main ********************************************************************/
int main(void)
{
	init_sysclk();
	init_systick();
	init_adc();
	init_rtc();


	/*** GPIO **********************/
	sw_pwm_init(pin_led_array, LED_PIN_COUNT, SW_PWM_MIN, SW_PWM_MAX);
	gpio_setup(&pin_indicator_led,	led_config);
	gpio_setup(&pin_function_btn,	btn_config);
	gpio_setup(&pin_battery_status,	float_input_config);


	/*** Realtime Clock **************/
	// Configure the RTC time
	rtc_set_timedate(&timedate);
	// Set Alarm A
	incriment_alarm();
	//rtc_set_alarm(RTC_ALARM_A, &timedate, &alarm_config);
	
	// Set the Alarm time, and set the Wakeup timer
	rtc_set_wakeup_timer(WAKEUP_SECS_REMINDER);

	// Enable the Alarm, and Disable the Wakeup Timer. 
	// Timer is enabled when the reminder alarm is triggered
	rtc_enable_alarm(RTC_ALARM_A, true);
	rtc_enable_wakeup_timer(false);

	// Enable RTC interrupts in NVIC
	NVIC_EnableIRQ(RTC_TAMP_IRQn);


	/*** Timers and IRQs ***************/
	setup_sw_pwm_timer();
	enable_sw_pwm(false);

	setup_pa5_exti();

	/*** Bootup *************************/
	// Signal that the system is running by blinking the LEDs
	flash_indicator_led(4);

	g_sys_state = SYSTEM_STATE_REMIND;
	

	/*** Infinite Runtime Loop ***********************************************/
	while(true)
	{
		/*** Reminder ****************************************************/
		if(g_sys_state == SYSTEM_STATE_REMIND)
			task_handle_reminder_leds();


		/*** Button Press or hold ********************************************/
		if(g_sys_state == SYSTEM_STATE_BTN_PRESS)
			task_button_press();


		// Go into a low-power sleep until the next interrupt. Execution will
		// continue from here when IRQ wakes the system
		deepsleep();
	}

	return 0;
}
















/*** Task Functions **********************************************************/
void task_button_press(void)
{
	// Disable the wakeup timer
	rtc_enable_wakeup_timer(false);

	// Detect if the button was held for 1 second
	uint32_t hold_ms = _systick_ms;
	while(gpio_read(&pin_function_btn) == GPIO_LOW)
		if((_systick_ms - hold_ms) >= 1000)
			{ g_sys_state = SYSTEM_STATE_BTN_HOLD; break; }

	// Disable the Software PWM and Reset the SW PWM values
	enable_sw_pwm(false);
	sw_pwm_reset();
	
	// Handle the button state the system is in
	switch(g_sys_state)
	{
		case SYSTEM_STATE_BTN_PRESS:
			flash_indicator_led(3);
			break;

		case SYSTEM_STATE_BTN_HOLD:
			// Reset the RTC time to 00:00:00, and reset the Alarm time
			rtc_set_timedate(&timedate);
			//delay_systick_ms(100);
			//rtc_set_alarm(RTC_ALARM_A, &timedate, &alarm_config);
			incriment_alarm();

			flash_indicator_led(10);
			break;

		default:
			break;
	}


	g_sys_state = SYSTEM_STATE_RUNNING;
}


void task_handle_reminder_leds(void)
{
	size_t  anim_steps    = 0; 	
	uint8_t anim_current  = 0;
	sw_pwm_ramp_settings_t *settings;

	enable_sw_pwm(true);

	if(gpio_read(&pin_battery_status) == GPIO_LOW)
	{
		settings = sw_pwm_anim_low_battery;
		anim_steps = sizeof(sw_pwm_anim_low_battery) / sizeof(sw_pwm_anim_low_battery[0]);
	} else {
		settings = sw_pwm_anim_healthy;
		anim_steps = sizeof(sw_pwm_anim_healthy) / sizeof(sw_pwm_anim_healthy[0]);
	}


	while(g_sys_state == SYSTEM_STATE_REMIND)
	{
		// Animation is finished
		if(anim_current >= anim_steps) break;

		if(sw_pwm_ramp_step(&settings[anim_current]) == true) anim_current++;
	
		for (volatile uint32_t i = 0; i < 250; i++)
			__NOP();
	}

	enable_sw_pwm(false);
}



/*** Function Definitions ****************************************************/
void RTC_TAMP_IRQHandler(void)
{
	// Alarm A Triggered
	// Sets the System Mode to REMINDER, and increases the wakeup speed
	if((RTC->SR & RTC_SR_ALRAF) != 0)
	{
		// Clear the Alarm A flag
		RTC->SCR = RTC_SCR_CALRAF;
	

		// Incriment the Alarm time and enable the reminder wakeup
		incriment_alarm();
		rtc_enable_wakeup_timer(true);
		g_sys_state = SYSTEM_STATE_REMIND;
    }


	// WakeupTimer Triggered
	// Wakes up and performs a main loop execution
	if((RTC->SR & RTC_SR_WUTF) != 0)
	{
		// Clear the WakeupTimer flag
		RTC->SCR = RTC_SCR_CWUTF;
	}
}


// Software PWM Timer
void TIM14_IRQHandler(void)
{
	if(TIM14->SR & TIM_SR_UIF)
	{
		// Clear update interrupt flag
		TIM14->SR &= ~TIM_SR_UIF;

		// Update the Software PWM Handler
		sw_pwm_timer_func();
	}
}


// Input Button IRQ
void EXTI4_15_IRQHandler(void)
{
	// EXTI 5
	if(EXTI->FPR1 & EXTI_FPR1_FPIF5)
	{
		// Clear Flag
		EXTI->FPR1 = EXTI_FPR1_FPIF5;
		g_sys_state = SYSTEM_STATE_BTN_PRESS;
	}
}


static void setup_pa5_exti(void)
{
	// Set PORTA as source for EXTI Line 5 (0b0000)
	EXTI->EXTICR[1] &= ~EXTI_EXTICR2_EXTI5_Msk;

	// Set EXTI Line 5 to falling edge trigger
	EXTI->FTSR1 |=  EXTI_FTSR1_FT5;
	EXTI->RTSR1 &= ~EXTI_RTSR1_RT5;

	// Clear any pending interrupts, then unmask EXTI 5
	EXTI->FPR1 =  EXTI_FPR1_FPIF5;
	EXTI->IMR1 |= EXTI_IMR1_IM5;

	// Enable EXTI4_15 interrupt in NVIC
	NVIC_SetPriority(EXTI4_15_IRQn, 2);
	NVIC_EnableIRQ(EXTI4_15_IRQn);
}


static void enable_sw_pwm(bool en)
{
	TIM14->CR1 = (TIM14->CR1 & ~TIM_CR1_CEN) | (-((uint32_t)en) & TIM_CR1_CEN);
}


static void setup_sw_pwm_timer(void)
{
	// Enable TIM14 Clock
	RCC->APBENR2 |= RCC_APBENR2_TIM14EN;
	
	// Disable TIM14 while configuring
	TIM14->CR1 &= ~TIM_CR1_CEN;

	// Set TIM14 to trigger at ~25.6KHz to produce around a 100Hz Refresh Rate
	TIM14->PSC = 0;
	TIM14->ARR = 467;
	TIM14->CNT = 0;

	// Enable Interrupts, Clear flags etc
	TIM14->DIER |= TIM_DIER_UIE;
	TIM14->EGR = TIM_EGR_UG;
	TIM14->SR &= ~TIM_SR_UIF;
	NVIC_SetPriority(TIM14_IRQn, 2);
	NVIC_ClearPendingIRQ(TIM14_IRQn);
	NVIC_EnableIRQ(TIM14_IRQn);
}


static void incriment_alarm(void)
{
	// Read the Current Timedate
	rtc_timedate_t td;
	rtc_read_timedate(&td);

	// Icrimeint it by the timer hours, wrap if needed
	td.hour = (td.hour + REMINDER_HOURS) % 24;
	rtc_set_alarm(RTC_ALARM_A, &td, &alarm_config);
}


static void deepsleep(void)
{
	// Select Stop1 Mode for sleep
	PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS_Msk) | (0x01 << PWR_CR1_LPMS_Pos);
	SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;

	// Sleep
	__DSB();
	__WFI();

	// Resume Execution here. Clear DEEPSLEEP incase another mode is needed
	SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;

	// Restore System Clock and SysTick
	init_sysclk();
	init_systick();
}


void flash_indicator_led(uint16_t flashes)
{
	static gpio_state_t state = GPIO_HIGH;

	flashes = flashes * 2;
	while(flashes--)
	{
		gpio_write(&pin_indicator_led, state);
	
		state = !state;
		delay_systick_ms(50);
	}
}


bool sw_pwm_ramp_step(sw_pwm_ramp_settings_t *settings)
{
	bool done = true;

	if(*settings->v1_ptr != settings->t1)
	{
		*settings->v1_ptr += (*settings->v1_ptr < settings->t1) ? 1 : -1;
		done = false;
	}

	
	if(settings->v2_ptr != NULL && *settings->v2_ptr != settings->t2)
	{
		*settings->v2_ptr += (*settings->v2_ptr < settings->t2) ? 1 : -1;
		done = false;
	}

	return done;
}
