#pragma once
#include "stm32f407xx.h"

static inline void pin_mode(GPIO_TypeDef *port, unsigned pin, unsigned mode)
{
    unsigned shift = 2u * pin;
    port->MODER = (port->MODER & ~(3u << shift)) | (mode << shift);
}

static inline void alternate(GPIO_TypeDef *port, unsigned pin, unsigned function)
{
    unsigned bank = pin / 8u;
    unsigned shift = (pin % 8u) * 4u;
    port->AFR[bank] = (port->AFR[bank] & ~(15u << shift)) | (function << shift);
    pin_mode(port, pin, 2);
}

static inline void leds_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    (void)RCC->AHB1ENR;
    for (unsigned pin = 12; pin <= 15; ++pin)
        pin_mode(GPIOD, pin, 1);
}

static inline void leds(unsigned mask)
{
    mask &= 15u;
    GPIOD->BSRR = (mask << 12) | ((15u ^ mask) << 28);
}
