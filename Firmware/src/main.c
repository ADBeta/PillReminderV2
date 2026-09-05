#include "stm32g0xx.h"

int main(void)
{
    /* Enable GPIOA clock */
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN;

    /* Configure PA5 as general-purpose output */
    GPIOA->MODER &= ~(3U << (5U * 2U));
    GPIOA->MODER |=  (1U << (5U * 2U));

    while (1)
    {
        GPIOA->ODR ^= (1U << 5U);

        for (volatile uint32_t i = 0; i < 100000U; i++)
        {
            /* crude delay */
        }
    }
}
