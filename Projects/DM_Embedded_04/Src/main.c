#include "serial.h"
#include "timebase.h"

enum { samples = 192, reference_mv = 3300 };

static uint32_t conversion(void)
{
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while (!(ADC1->SR & ADC_SR_EOC)) {}
    return ADC1->DR;
}

static void send_text(const char *p)
{
    while (*p)
        send_char(*p++);
}

static void decimal(unsigned value)
{
    if (value >= 10)
        decimal(value / 10);
    send_char('0' + value % 10);
}

static void report_channel(unsigned channel)
{
    ADC1->SQR3 = channel;
    (void)conversion(); /* allow the sampling capacitor to settle after switching */
    uint32_t sum = 0;
    for (unsigned i = 0; i < samples; ++i)
        sum += conversion();
    unsigned mean100 = (sum * 100 + samples / 2) / samples;
    unsigned mv = (sum * reference_mv + samples * 4095u / 2) / (samples * 4095u);

    send_text("PA"); decimal(channel);
    send_text(" n="); decimal(samples);
    send_text(" ADC="); decimal(mean100 / 100);
    send_char('.'); send_char('0' + mean100 / 10 % 10); send_char('0' + mean100 % 10);
    send_text(" mV="); decimal(mv); send_text("\r\n");
}

int main(void)
{
    start_tick();
    serial_start();
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR;
    pin_mode(GPIOA, 1, 3);
    pin_mode(GPIOA, 3, 3);
    ADC1->SMPR2 = ADC_SMPR2_SMP1 | ADC_SMPR2_SMP3; /* 480 sample cycles */
    ADC1->CR2 = ADC_CR2_ADON;
    delay_ms(1);
    for (;;) {
        report_channel(1);
        report_channel(3);
        delay_ms(500);
    }
}
