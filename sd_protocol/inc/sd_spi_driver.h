#ifndef _SD_SPI_DRIVER_H_
#define _SD_SPI_DRIVER_H_

#include "spidrv.h"
#include <stdint.h>


#define SPI_BLOCKING_MODE     (0U)
#define SPI_DMA_MODE          (1U)
#define SPI_DMA_RTOS_MODE     (2U)

#define CURRENT_SPI_MODE      SPI_DMA_RTOS_MODE

typedef enum
{
    SD_SPI_OK,
    SD_SPI_ERR,
    SPI_SET_CLOCK_ERR,

} SD_Spi_Status_t;


typedef struct
{
    uint8_t cs_port;
    uint8_t cs_pin;
} CS_Config_t;


typedef struct 
{
    SPIDRV_Handle_t spi_handler;
    CS_Config_t cs_config;
} SD_Spi_Handler_t;


#define CS_HIGH             1U
#define CS_LOW              0U

#define SPI_HIGH_SPEED      8000000U
#define SPI_NOR_SPEED       4000000U



SD_Spi_Status_t SD_Spi_Transfer(SD_Spi_Handler_t *instance, const uint8_t *tx_buff, uint8_t *rx_buff, int len);
SD_Spi_Status_t SD_Spi_Transmit(SD_Spi_Handler_t *instance, const uint8_t *tx_buff, int len);
SD_Spi_Status_t SD_Spi_Receive(SD_Spi_Handler_t *instance, uint8_t *rx_buff, int len);
void CS_SetMode(SD_Spi_Handler_t *instance, uint8_t mode);
SD_Spi_Status_t SD_Spi_SetClock(SD_Spi_Handler_t *instance, uint32_t clockSpeed);
SD_Spi_Status_t SD_Spi_GetClock(SD_Spi_Handler_t *instance, uint32_t *clockSpeed);
void SD_Spi_RtosInit(void);

#endif
