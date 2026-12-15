/******************************************************************************
* Bare metal GPIO & ADC Init and abstraction library
*
* Version 1.0
* 05 Nov 2026
* ADBeta
******************************************************************************/
#ifndef GPIO_CTRL_H
#define GPIO_CTRL_H

#include "stm32g0xx.h"
#include <stdint.h>



// ADC Definitions and fixed values
#define ADC_CHAN_VREFINT      13
#define ADC_VAL_MAXIMUM       1024
#define ADC_VREF_MILLIVOLTS   1200



/*** Types and Structs ********************************************************/
typedef struct {
	GPIO_TypeDef        *port;
	uint16_t             pin;
} gpio_pin_t;


typedef struct
{
    GPIO_TypeDef *port;
    volatile uint32_t *clock_reg;
    uint32_t clock_mask;
} gpio_clock_map_t;

typedef enum {
	GPIO_MODE_INPUT                     = 0x00,
	GPIO_MODE_OUTPUT                    = 0x01,
	GPIO_MODE_AF                        = 0x02,
	GPIO_MODE_ANALOG                    = 0x03
} gpio_mode_t;

typedef enum {
	GPIO_OUTPUT_TYPE_PUSHPULL           = 0x00,
	GPIO_OUTPUT_TYPE_OPENDRAIN          = 0x01,
} gpio_output_type_t;


typedef enum {
	GPIO_OUTPUT_SPEED_VERY_LOW          = 0x00,
	GPIO_OUTPUT_SPEED_LOW               = 0x01,
	GPIO_OUTPUT_SPEED_HIGH              = 0x02,
	GPIO_OUTPUT_SPEED_VERY_HIGH         = 0x03	
} gpio_output_speed_t;


typedef enum {
	GPIO_PUPDR_NONE                     = 0x00,
	GPIO_PUPDR_PULLUP                   = 0x01,
	GPIO_PUPDR_PULLDOWN                 = 0x02
} gpio_pupdr_t;


typedef enum {
	GPIO_LOW                            = 0x00,
	GPIO_HIGH                           = 0x01
} gpio_state_t;


typedef struct {
	gpio_mode_t           mode;
	gpio_output_type_t    otype;
	gpio_output_speed_t  ospeed;
	gpio_pupdr_t         pupdr;
} gpio_config_t;



/*** GPIO/ADC Init ************************************************************/
/// @brief Initialises the ADC Peripheral and Settings. Requires init_gpio()
/// @param None
/// @return None
void init_adc(void);


/*** ADC Functions ************************************************************/
/// @brief Reads the specified ADC Channel
/// @param chan, which channel to read
/// @return ADC Data
uint16_t adc_read_channel(const uint8_t chan);


/// @brief Calculates the system Millivolts using the ADC VREF
/// @param None
/// @return millivolts
uint16_t adc_get_system_mv(void);

/// @brief Converts an ADC Reading from raw data into millivolts
/// @param value, ADC Raw value to convert
/// @param sys_mv, System mV to use in conversion (use adc_get_system_mv())
/// @return millivolts of the signal input
uint16_t adc_convert_to_mv(const uint16_t value, const uint16_t sys_mv);


/*** GPIO Functions ***********************************************************/
/// @brief Sets the GPIO Mode, Output Type, Speed and PushPull of the GPIO pin
/// @param gpio, GPIO Struct pointer to modify
/// @param config, Configuration to use for the given pin
/// @return None
void gpio_setup(const gpio_pin_t *gpio, gpio_config_t config);


/// @brief Writes a value to the given GPIO PORT/PIN
/// @param gpio, GPIO Struct pointer to modify
/// @param state, State to write the PORT/PIN to
/// @return None
static inline void gpio_write(const gpio_pin_t *gpio, const gpio_state_t state)
{
	gpio->port->BSRR = 0x01 << (gpio->pin + (state == GPIO_LOW ? 0x10 : 0x00));
}


/// @brief Reads a GPIO PORT/PIN and returns its state
/// @param gpio, GPIO Struct pointer to modify
/// @return state of the pin being read
gpio_state_t gpio_read(const gpio_pin_t *gpio);

#endif
