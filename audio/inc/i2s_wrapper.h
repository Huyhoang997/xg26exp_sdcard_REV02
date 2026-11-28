/*
 * i2s_wrapper.h
 *
 *  Created on: Nov 17, 2026
 *      Author: ACER
 */

#ifndef AUDIO_INC_I2S_WRAPPER_H_
#define AUDIO_INC_I2S_WRAPPER_H_


typedef enum
{
    AUDIO_OK,
    AUDIO_ERR,
    AUDIO_I2S_INIT_FAIL,
    AUDIO_TIMEOUT

} AUDIO_Status_t;

typedef struct
{

} I2S_Handler_t;

#define I2S_USART_WRAPPER           USART0

#define I2S_TX_PORT                 SL_GPIO_PORT_A
#define I2S_TX_PIN                  7

#define I2S_BCLK_PORT               SL_GPIO_PORT_C
#define I2S_BCLK_PIN                4

#define I2S_LCR_PORT                SL_GPIO_PORT_C
#define I2S_LCR_PIN                 5


void I2S_Init(void);
void I2S_WriteSample16(int16_t sample);


#endif /* AUDIO_INC_I2S_WRAPPER_H_ */
