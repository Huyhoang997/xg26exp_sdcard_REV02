#include "i2s_wrapper.h"
#include "sl_hal_usart.h"
#include "sl_hal_gpio.h"
#include "sl_clock_manager.h"

AUDIO_Status_t I2S_Init(uint16_t sample_rate_hz)
{
    if(sample_freq <= 0)
    {
        return AUDIO_ERR;
    }
    sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_USART0);
    sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);

    sl_gpio_t tx_pin   = { .port = I2S_TX_PORT,   .pin = I2S_TX_PIN };
    sl_gpio_t bclk_pin = { .port = I2S_BCLK_PORT, .pin = I2S_BCLK_PIN };
    sl_gpio_t lrc_pin  = { .port = I2S_LRC_PORT,  .pin = I2S_LRC_PIN };

    sl_hal_gpio_set_pin_mode(&tx_pin,   SL_GPIO_MODE_PUSH_PULL, 0);
    sl_hal_gpio_set_pin_mode(&bclk_pin, SL_GPIO_MODE_PUSH_PULL, 0);
    sl_hal_gpio_set_pin_mode(&lrc_pin,  SL_GPIO_MODE_PUSH_PULL, 0);

    GPIO->USARTROUTE[I2S_USART_INDEX].TXROUTE =
    (I2S_TX_PORT << _GPIO_USART_TXROUTE_PORT_SHIFT) | (I2S_TX_PIN << _GPIO_USART_TXROUTE_PIN_SHIFT);

    GPIO->USARTROUTE[I2S_USART_INDEX].CLKROUTE =
        (I2S_BCLK_PORT << _GPIO_USART_CLKROUTE_PORT_SHIFT) | (I2S_BCLK_PIN << _GPIO_USART_CLKROUTE_PIN_SHIFT);

    GPIO->USARTROUTE[I2S_USART_INDEX].CSROUTE  =
        (I2S_LRC_PORT << _GPIO_USART_CSROUTE_PORT_SHIFT) | (I2S_LRC_PIN << _GPIO_USART_CSROUTE_PIN_SHIFT);

    GPIO->USARTROUTE[I2S_USART_INDEX].ROUTEEN =
        GPIO_USART_ROUTEEN_TXPEN | GPIO_USART_ROUTEEN_CLKPEN | GPIO_USART_ROUTEEN_CSPEN;

    sl_hal_usart_i2s_init_t init = SL_HAL_USART_INIT_I2S_DEFAULT;
    init.sync.master    = true;
    init.sync.msb_first = true;
    init.sync.data_bits = SL_HAL_USART_DATA_BITS_16;
    init.format         = SL_HAL_USART_I2S_FORMAT_W32D16;
    init.justify        = SL_HAL_USART_JUSTIFY_LEFT;
    init.mono           = false;
    init.dma_split      = false;
    sl_hal_usart_init_i2s(I2S_USART_WRAPPER, &init);

    uint32_t ref_freq = 0;
    sl_status_t status = sl_clock_manager_get_clock_branch_frequency(SL_CLOCK_BRANCH_PCLK, &ref_freq);

    // If sl_clock_manager_get_clock_branch_frequency() cannot get clock source, use HFXO as default clock source
    if (status != SL_STATUS_OK || ref_freq == 0) {
        ref_freq = 38400000UL;
    }
    // Calculate BCLK clock (512kHz as 16000kHz)
    uint32_t bit_rate = sample_rate_hz * 2 * 32;
    // Calculate clock divide 
    uint32_t clkdiv = (uint32_t)(((uint64_t)ref_freq * 256ULL) / (2ULL * bit_rate)) - 256U;
    I2S_USART_WRAPPER->CLKDIV = (clkdiv & _USART_CLKDIV_DIV_MASK);
    
    sl_hal_usart_enable(I2S_USART_WRAPPER);
    sl_hal_usart_enable_tx(I2S_USART_WRAPPER);
}
