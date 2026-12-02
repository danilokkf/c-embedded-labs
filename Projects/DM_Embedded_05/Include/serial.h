#pragma once
#include "pins.h"

static inline void serial_start(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;
    (void)RCC->APB1ENR;
    alternate(GPIOD, 8, 7);
    alternate(GPIOD, 9, 7);
    USART3->BRR = (16000000u + 9600u) / 19200u;
    USART3->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

static inline void send_char(char c)
{
    while (!(USART3->SR & USART_SR_TXE)) {}
    USART3->DR = (uint8_t)c;
}
