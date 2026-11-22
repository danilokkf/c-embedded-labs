#include "stm32f407xx.h"

static volatile uint32_t milliseconds;

void SysTick_Handler(void)
{
    ++milliseconds;
}

uint32_t now_ms(void)
{
    return milliseconds;
}

void start_tick(void)
{
    SysTick_Config(16000000u / 1000u);
}

void delay_ms(uint32_t interval)
{
    uint32_t start = now_ms();
    while (now_ms() - start < interval)
        __WFI();
}
