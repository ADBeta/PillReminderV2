/******************************************************************************
* Bare metal GPIO & ADC Init and abstraction library
*
* ADBeta
******************************************************************************/
#include "gpio.h"
#include "stm32g0xx.h"

#include <stdint.h>
#include <stddef.h>

/*** Helper Functions ********************************************************/
static const gpio_clock_map_t gpio_clock_map[] =
{
	{ GPIOA, &RCC->IOPENR, RCC_IOPENR_GPIOAEN },
	{ GPIOB, &RCC->IOPENR, RCC_IOPENR_GPIOBEN },
	{ GPIOC, &RCC->IOPENR, RCC_IOPENR_GPIOCEN },
	{ GPIOD, &RCC->IOPENR, RCC_IOPENR_GPIODEN },
	{ GPIOF, &RCC->IOPENR, RCC_IOPENR_GPIOFEN }
};

#define GPIO_CLOCK_MAP_SIZE \
	(sizeof(gpio_clock_map) / sizeof(gpio_clock_map[0]))


/// @brief Enables the relevant GPIO Clock for the given port
/// @param port, Pointer to the GPIO Port in question
/// @return none
static void gpio_clock_enable(GPIO_TypeDef *port)
{
	for(size_t i = 0; i < GPIO_CLOCK_MAP_SIZE; i++)
	{
		if(gpio_clock_map[i].port == port)
		{
			// Enable the clock then read-back to ensure it has been done
			*gpio_clock_map[i].clock_reg |= gpio_clock_map[i].clock_mask;
			(void)*gpio_clock_map[i].clock_reg;
			return;
		}
	}
}


/*** GPIO/ADC Init ***********************************************************/
void init_adc(void)
{
	// Enable the ADC Clock
	RCC->APBENR2 |= RCC_APBENR2_ADCEN;

	// Disable the ADC for configuration, wait if or it to be ready
	if(ADC1->CR & ADC_CR_ADEN)
	{
		ADC1->CR |= ADC_CR_ADDIS;
		while(ADC1->CR & ADC_CR_ADEN);
	}

	// Enable Internal VREF
	ADC1->CR    |=   ADC_CR_ADVREGEN;
	// Disable Auto-Off, Single Conversion Mode, Non-Sequence Channels
	ADC1->CFGR1 &= ~(ADC_CFGR1_AUTOFF | ADC_CFGR1_CONT | ADC_CFGR1_CHSELRMOD);
	// Set Resolution to 10-bit
	ADC1->CFGR1 |=   ADC_CFGR1_RES_0;
	ADC1->CFGR1 &=  ~ADC_CFGR1_RES_1;
	// Set clock mode to ADCCLK
	ADC1->CFGR2 &= ~(ADC_CFGR2_CKMODE_1 | ADC_CFGR2_CKMODE_0);
	// Set all Channels to use SMP1 Settings (12.5 Sample Cycles)
	ADC1->SMPR   =   0x00000003;

	// Clock Prescaler
	ADC->CCR  = 0x0000 << ADC_CCR_PRESC_Pos;
	// Enable Internal Regulator
	ADC->CCR |= ADC_CCR_VREFEN;
	// Calibrate the ADC and wait for it to be ready
	ADC1->CR      |= ADC_CR_ADCAL;
	while(ADC1->CR & ADC_CR_ADCAL);
	// Incriment the ADC CALFACT by 1
	ADC1->CALFACT += 1;

	// Enable the ADC
	ADC1->CR |= ADC_CR_ADEN;
	while(!(ADC1->ISR & ADC_ISR_ADRDY));
}


/*** ADC Functions ******************************************************/
uint16_t adc_read_channel(const uint8_t chan)
{
	// Select the ADC Channel
	ADC1->CHSELR = 0x00000001 << chan;
	while(!(ADC1->ISR & ADC_ISR_CCRDY));
	ADC1->ISR |= ADC_ISR_CCRDY;

	// Start conversion
	ADC1->CR |= ADC_CR_ADSTART;
	while(!(ADC1->ISR & ADC_ISR_EOC));
	ADC1->ISR = (ADC_ISR_EOC | ADC_ISR_EOS);

	return (uint16_t)ADC1->DR;
}


uint16_t adc_get_system_mv(void)
{
	// Shift the Maximum value << 10, which multiplies by 1024
	// Divide this by the VREFINT Value
	uint32_t vref_mult = ((uint32_t)ADC_VAL_MAXIMUM << 10) / adc_read_channel(ADC_CHAN_VREFINT);
	
	// System mV is equal to the Reference mV, Multiplied by vref_mult,
	// >> 10 which divides by 1024 to scale back to mV
	return (ADC_VREF_MILLIVOLTS * vref_mult) >> 10;
}


uint16_t adc_convert_to_mv(const uint16_t value, const uint16_t sys_mv)
{	
	// ADC is fed by a 1/2 Resistor Divider. Multiple input by 2
	// return ((uint32_t)value * sys_mv) / ADC_READ_MAXIMUM;
	return (((uint32_t)value * sys_mv) / ADC_VAL_MAXIMUM) * 2;
}



/*** GPIO Functions ******************************************************/
void gpio_setup(const gpio_pin_t *gpio, gpio_config_t config)
{
	gpio_clock_enable(gpio->port);

	const uint32_t twobit_shift  = gpio->pin * 2;
	const uint32_t twobit_mask   = ~(0x03 << twobit_shift);
	
	// Clear the registers
	gpio->port->MODER     &= twobit_mask;
	gpio->port->OTYPER    &= ~(0x01 << gpio->pin);
	gpio->port->OSPEEDR   &= twobit_mask;
	gpio->port->PUPDR     &= twobit_mask;
	
	// Set the Registers
	gpio->port->MODER     |= ((uint32_t)config.mode    << (twobit_shift));
	gpio->port->OTYPER    |= ((uint32_t)config.otype   <<  gpio->pin);
	gpio->port->OSPEEDR   |= ((uint32_t)config.ospeed  << (twobit_shift));
	gpio->port->PUPDR     |= ((uint32_t)config.pupdr   << (twobit_shift));
}


/*
// Old version of gpio_write which is slightly slower. 
// New version is inlined in header
void gpio_write(const gpio_pin_t *gpio, const gpio_state_t state)
{
	// Use BSRR Reg, if state is HIGH, use [PIN] Bit, if LOW use [PIN + 16] 
	if(state == GPIO_HIGH)
		gpio->port->BSRR = (1 << gpio->pin);
	else 
		gpio->port->BSRR = (1 << (gpio->pin + 16));
	gpio->port->BSRR = 0x01 << (gpio->pin + (state == GPIO_LOW ? 0x0F : 0x00));
}
*/


gpio_state_t gpio_read(const gpio_pin_t *gpio)
{
	// If the bit is set, return 1, otherwise 0
	if((gpio->port->IDR >> gpio->pin) & 0x01) return GPIO_HIGH;
	return GPIO_LOW;
}
