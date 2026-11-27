#include "pins.h"

/* C/Embedded, Timer4Task.pdf, page 1, row 12. */
enum { timer_hz = 16000000, target_hz = 8470,
       period = (timer_hz + target_hz / 2) / target_hz };
static unsigned compare(unsigned percent)
{
    return (period * percent + 50) / 100;
}

int main(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;
    (void)RCC->APB1ENR;
    for (unsigned pin = 12; pin <= 15; ++pin)
        alternate(GPIOD, pin, 2);

    TIM4->PSC = 0;
    TIM4->ARR = period - 1;
    TIM4->CCR1 = compare(38); /* green */
    TIM4->CCR2 = compare(29); /* orange */
    TIM4->CCR3 = compare(84); /* red */
    TIM4->CCR4 = compare(50); /* blue */
    TIM4->CCMR1 = (6u << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE |
                  (6u << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;
    TIM4->CCMR2 = (6u << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE |
                  (6u << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;
    TIM4->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E | TIM_CCER_CC4E;
    TIM4->EGR = TIM_EGR_UG;
    TIM4->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
    for (;;)
        __WFI();
}
