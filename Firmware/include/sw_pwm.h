/******************************************************************************
* Software PWM Handler Library which supports multiple LEDs
*
* Version 1.0
* 05 Nov 2026
* ADBeta
******************************************************************************/
#ifndef SW_PWM_H
#define SW_PWM_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "stm32g0xx.h"
#include "gpio.h"


/*** Types and Enums *********************************************************/
/// @brief Structure that holds a GPIO Port & Pin, and the Software Controlled
/// PWM Value it should have
typedef struct {
	gpio_pin_t       pin;  // GPIO Pin to use
	volatile size_t  val;  // PWM Value
} sw_pwm_pin_t;


/*** Function Declarations ***************************************************/
/// @brief INitialises the SW PWM Array
/// @param arr, Pointer to the array of PWM Outputs
/// @param num, Number of Outputs in the array
/// @param min, Minimum PWM Value
/// @param max, Maximum PWM Value
/// @return None
void sw_pwm_init(sw_pwm_pin_t *arr, size_t num, size_t min, size_t max);


/// @brief Resets all the SW PWM Outputs to minimum, and turns the outputs off
/// @param None
/// @return None
void sw_pwm_reset(void);


/// @brief PWM Timer Function. Call this in an Timer NVIC IRQ ---- Freq?????
/// @param None
/// @return None
void sw_pwm_timer_func(void);


#endif
