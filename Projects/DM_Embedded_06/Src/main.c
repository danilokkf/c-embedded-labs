#include "pins.h"
#include "timebase.h"
#include "stm32f4xx_hal.h"

static I2C_HandleTypeDef bus;
static uint16_t silence;
enum { codec_address = 0x4a << 1 };
volatile unsigned audio_fault;

uint32_t HAL_GetTick(void)
{
    return now_ms();
}

static void fault(unsigned stage)
{
    audio_fault = stage;
    GPIOD->BSRR = 1u << (4 + 16); /* reset and silence the codec */
    leds(4);
    for (;;) __WFI();
}

static void reg_write(uint8_t reg, uint8_t value)
{
    if (HAL_I2C_Mem_Write(&bus, codec_address, reg, I2C_MEMADD_SIZE_8BIT,
                          &value, 1, 25) != HAL_OK)
        fault(0x100 + reg);
}

static uint8_t reg_read(uint8_t reg)
{
    uint8_t value;
    if (HAL_I2C_Mem_Read(&bus, codec_address, reg, I2C_MEMADD_SIZE_8BIT,
                         &value, 1, 25) != HAL_OK)
        fault(0x200 + reg);
    return value;
}

static void audio_clocks(void)
{
    /* HSI / PLLM16, N258, R3: I2S kernel 86 MHz. MCLK = 256 * Fs. */
    RCC->PLLCFGR = (RCC->PLLCFGR & ~(RCC_PLLCFGR_PLLM | RCC_PLLCFGR_PLLSRC)) | 16;
    RCC->PLLI2SCFGR = (258u << RCC_PLLI2SCFGR_PLLI2SN_Pos) |
                      (3u << RCC_PLLI2SCFGR_PLLI2SR_Pos);
    RCC->CR |= RCC_CR_PLLI2SON;
    uint32_t start = now_ms();
    while (!(RCC->CR & RCC_CR_PLLI2SRDY)) {
        if (now_ms() - start > 20) fault(1);
    }
    GPIOA->OSPEEDR |= 3u << 8;
    GPIOC->OSPEEDR |= (3u << 14) | (3u << 20) | (3u << 24);
    alternate(GPIOA, 4, 6);  /* WS */
    alternate(GPIOC, 7, 6);  /* MCLK */
    alternate(GPIOC, 10, 6); /* SCK */
    alternate(GPIOC, 12, 6); /* SD */

    /* Stream 5, channel 0: repeat a zero halfword for both stereo channels. */
    DMA1_Stream5->PAR = (uint32_t)&SPI3->DR;
    DMA1_Stream5->M0AR = (uint32_t)&silence;
    DMA1_Stream5->NDTR = 2;
    DMA1_Stream5->CR = DMA_SxCR_DIR_0 | DMA_SxCR_CIRC |
                       DMA_SxCR_PSIZE_0 | DMA_SxCR_MSIZE_0;
    DMA1_Stream5->CR |= DMA_SxCR_EN;
    SPI3->I2SPR = SPI_I2SPR_MCKOE | SPI_I2SPR_ODD | 3;
    SPI3->CR2 = SPI_CR2_TXDMAEN;
    SPI3->I2SCFGR = SPI_I2SCFGR_I2SMOD | SPI_I2SCFGR_I2SCFG_1 | SPI_I2SCFGR_I2SE;
}

static void codec_start(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN |
                    RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_DMA1EN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN | RCC_APB1ENR_SPI3EN;
    (void)RCC->APB1ENR;
    pin_mode(GPIOD, 4, 1);
    GPIOD->BSRR = 1u << 20;
    alternate(GPIOB, 6, 4);
    alternate(GPIOB, 9, 4);
    GPIOB->OTYPER |= (1u << 6) | (1u << 9);
    GPIOB->PUPDR |= (1u << 12) | (1u << 18);

    bus.Instance = I2C1;
    bus.Init.ClockSpeed = 100000;
    bus.Init.DutyCycle = I2C_DUTYCYCLE_2;
    bus.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    if (HAL_I2C_Init(&bus) != HAL_OK) fault(2);
    audio_clocks();
    delay_ms(5);
    GPIOD->BSRR = 1u << 4;
    delay_ms(5);
    if ((reg_read(1) & 0xf8) != 0xe0) fault(3);

    reg_write(0x02, 0x01); /* power down during setup */
    reg_write(0x00, 0x99); /* Cirrus required initialization sequence */
    reg_write(0x47, 0x80);
    uint8_t original = reg_read(0x32);
    reg_write(0x32, original | 0x80);
    reg_write(0x32, original & 0x7f);
    reg_write(0x00, 0x00);
    reg_write(0x04, 0xaf); /* headphones on, speakers off */
    reg_write(0x05, 0x81); /* auto clock detection */
    reg_write(0x06, 0x07); /* I2S, 16 bit, slave */
    reg_write(0x20, 0xe8); /* master gain -12 dB */
    reg_write(0x21, 0xe8);
    reg_write(0x1d, 0x00);
    reg_write(0x02, 0x9e);
    delay_ms(40);
}

static void play(unsigned pitch, unsigned ms)
{
    reg_write(0x1c, pitch << 4);
    reg_write(0x1e, 0xc0);
    delay_ms(ms);
    reg_write(0x1e, 0);
    delay_ms(55);
}

int main(void)
{
    static const struct { uint8_t pitch; uint8_t beats; } phrase[] = {
        {3, 1}, {5, 1}, {7, 2}, {6, 1}, {4, 1}, {2, 2}, {3, 3}
    };
    start_tick();
    leds_init();
    codec_start();
    leds(8);
    for (unsigned pitch = 0; pitch < 16; ++pitch) play(pitch, 125);
    delay_ms(500);
    for (unsigned pass = 0; pass < 3; ++pass) {
        leds(1u << pass);
        for (unsigned i = 0; i < sizeof phrase / sizeof phrase[0]; ++i)
            play(phrase[i].pitch, 140u * phrase[i].beats);
        delay_ms(400);
    }
    leds(0);
    reg_write(0x02, 0x9f);
    for (;;) __WFI();
}
