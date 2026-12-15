/******************************************************************************
* Software PWM Handler Library which supports multiple LEDs
*
* ADBeta
******************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "stm32g0xx.h"
#include "sw_pwm.h"
#include "gpio.h"


/*** Library Variables *******************************************************/
static sw_pwm_pin_t   *sw_pwm_pin_arr = NULL;
static size_t          sw_pwm_pin_num = 0;
static size_t          sw_pwm_min = 0, sw_pwm_max = 0;

static gpio_config_t led_config = {
	.mode =    GPIO_MODE_OUTPUT,
	.otype =   GPIO_OUTPUT_TYPE_PUSHPULL,
	.ospeed =  GPIO_OUTPUT_SPEED_LOW,
	.pupdr =   GPIO_PUPDR_NONE
};

/*** Function Definitions ****************************************************/
void sw_pwm_init(sw_pwm_pin_t *arr, size_t num, size_t min, size_t max)
{
	sw_pwm_pin_arr = arr;
	sw_pwm_pin_num = num;
	sw_pwm_min = min;
	sw_pwm_max = max;

	// Scan through all the outputs and Initialise them
	for(size_t i = 0; i < sw_pwm_pin_num; i++)
	{
		gpio_setup(&sw_pwm_pin_arr[i].pin, led_config); 
		gpio_write(&sw_pwm_pin_arr[i].pin, GPIO_LOW);
	}
}


void sw_pwm_reset(void)
{
	if(sw_pwm_pin_arr == NULL) return;
	for(size_t i = 0; i < sw_pwm_pin_num; i++)
	{
		sw_pwm_pin_arr[i].val = sw_pwm_min;
		gpio_write(&sw_pwm_pin_arr[i].pin, GPIO_LOW);
	}
}


void sw_pwm_timer_func(void)
{
	if(sw_pwm_pin_arr == NULL) return;

	static size_t pwm_val;

	// Scan through all the Outputs
	for(size_t i = 0; i < sw_pwm_pin_num; i++)
	{
		bool state = 	(sw_pwm_pin_arr[i].val == sw_pwm_max) || 
						(sw_pwm_pin_arr[i].val > pwm_val);
		
		gpio_write(&sw_pwm_pin_arr[i].pin, state ? GPIO_HIGH : GPIO_LOW);
	}

	if(++pwm_val > sw_pwm_max)
		 pwm_val =  sw_pwm_min;
}

