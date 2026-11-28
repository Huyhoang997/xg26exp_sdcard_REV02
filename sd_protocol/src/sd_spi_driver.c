#include "sd_spi_driver.h"
#include "spidrv.h"
#include "stdint.h"
#include "em_gpio.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

void CS_SetMode(SD_Spi_Handler_t *instance, uint8_t mode)
{
  GPIO_PinModeSet(instance->cs_config.cs_port, instance->cs_config.cs_pin, gpioModePushPull, mode);
}


SD_Spi_Status_t SD_Spi_SetClock(SD_Spi_Handler_t *instance, uint32_t clockSpeed)
{
    Ecode_t sd_stautus;
    sd_stautus = SPIDRV_SetBitrate(instance->spi_handler, clockSpeed);
    if(sd_stautus != ECODE_OK)
    return  SPI_SET_CLOCK_ERR;

    return SD_SPI_OK;
}


SD_Spi_Status_t SD_Spi_GetClock(SD_Spi_Handler_t *instance, uint32_t *clockSpeed)
{
    Ecode_t sd_stautus;
    sd_stautus = SPIDRV_GetBitrate(instance->spi_handler, clockSpeed);
    if(sd_stautus != ECODE_OK)
    return  SPI_SET_CLOCK_ERR;

    return SD_SPI_OK;
}

#ifndef CURRENT_SPI_MODE
  #define CURRENT_SPI_MODE  SPI_BLOCKING_MODE
#endif

#if (CURRENT_SPI_MODE == SPI_BLOCKING_MODE)


SD_Spi_Status_t SD_Spi_Transfer(SD_Spi_Handler_t *instance, const uint8_t *tx_buff, uint8_t *rx_buff, int len)
{
    if (instance == NULL || tx_buff == NULL || rx_buff == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    spi_status = SPIDRV_MTransferB(instance->spi_handler, tx_buff, rx_buff,len);
    if (spi_status != ECODE_OK)
    return SD_SPI_ERR;

    return SD_SPI_OK;
}


SD_Spi_Status_t SD_Spi_Transmit(SD_Spi_Handler_t *instance, const uint8_t *tx_buff, int len)
{
    if (instance == NULL || tx_buff == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    spi_status = SPIDRV_MTransmitB(instance->spi_handler,tx_buff,len);
    if (spi_status != ECODE_OK)
    return SD_SPI_ERR;

    return SD_SPI_OK;
}



SD_Spi_Status_t SD_Spi_Receive(SD_Spi_Handler_t *instance, uint8_t *rx_buff, int len)
{
    if (instance == NULL || rx_buff == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    spi_status = SPIDRV_MReceiveB(instance->spi_handler,rx_buff,len);
    if (spi_status != ECODE_OK)
    return SD_SPI_ERR;

    return SD_SPI_OK;
}


SD_Spi_Status_t SD_Spi_ReceiveMulti(SD_Spi_Handler_t *instance, uint8_t *rx_buff, int len)
{
    if (instance == NULL || rx_buff == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    spi_status = SPIDRV_MReceiveB(instance->spi_handler,rx_buff,len);
    if (spi_status != ECODE_OK)
    return SD_SPI_ERR;

    return SD_SPI_OK;
}

#elif (CURRENT_SPI_MODE == SPI_DMA_MODE)

static volatile uint8_t dma_busy = 0;

// Implement user's dma callback here
void spi_callback(struct SPIDRV_HandleData *handle, Ecode_t transferStatus, int itemsTransferred)
{
  (void)handle;
  (void)transferStatus;
  (void)itemsTransferred;
  dma_busy = 0;
}

SD_Spi_Status_t SD_Spi_Transfer(SD_Spi_Handler_t *instance, const uint8_t *tx_buff, uint8_t *rx_buff, int len)
{
    if (instance == NULL || tx_buff == NULL || rx_buff == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    dma_busy = 1;
    spi_status = SPIDRV_MTransfer(instance->spi_handler, tx_buff, rx_buff,len, spi_callback);
    if (spi_status != ECODE_OK)
    return SD_SPI_ERR;

    while (dma_busy != 0) { }

    return SD_SPI_OK;
}


SD_Spi_Status_t SD_Spi_Transmit(SD_Spi_Handler_t *instance, const uint8_t *tx_buff, int len)
{
    if (instance == NULL || tx_buff == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    dma_busy = 1;
    spi_status = SPIDRV_MTransmit(instance->spi_handler,tx_buff,len, spi_callback);
    if (spi_status != ECODE_OK)
    return SD_SPI_ERR;

    while (dma_busy != 0) { }

    return SD_SPI_OK;
}



SD_Spi_Status_t SD_Spi_Receive(SD_Spi_Handler_t *instance, uint8_t *rx_buff, int len)
{
    if (instance == NULL || rx_buff == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    dma_busy = 1;
    spi_status = SPIDRV_MReceive(instance->spi_handler,rx_buff,len, spi_callback);
    if (spi_status != ECODE_OK)
    return SD_SPI_ERR;

    while (dma_busy != 0) { }

    return SD_SPI_OK;
}


SD_Spi_Status_t SD_Spi_ReceiveMulti(SD_Spi_Handler_t *instance, uint8_t *rx_buff, int len)
{
    if (instance == NULL || rx_buff == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    dma_busy = 1;
    spi_status = SPIDRV_MReceive(instance->spi_handler,rx_buff,len, spi_callback);
    if (spi_status != ECODE_OK)
    return SD_SPI_ERR;
    while (dma_busy != 0) { }

    return SD_SPI_OK;
}


#elif (CURRENT_SPI_MODE == SPI_DMA_RTOS_MODE)

static SemaphoreHandle_t xEvtSem = NULL;
static volatile Ecode_t last_dma_status = ECODE_OK;

void SD_Spi_RtosInit(void)
{
    if (xEvtSem == NULL)
    {
        xEvtSem = xSemaphoreCreateBinary();
        configASSERT(xEvtSem != NULL);
    }
}

void spi_callback(struct SPIDRV_HandleData *handle, Ecode_t transferStatus, int itemsTransferred)
{
    (void)handle;
    (void)itemsTransferred;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    last_dma_status = transferStatus;

    if (xEvtSem != NULL)
    {
        xSemaphoreGiveFromISR(xEvtSem, &xHigherPriorityTaskWoken);
    }

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

SD_Spi_Status_t SD_Spi_Transfer(SD_Spi_Handler_t *instance, const uint8_t *tx_buff, uint8_t *rx_buff, int len)
{
    if (instance == NULL || tx_buff == NULL || rx_buff == NULL || len <= 0 || xEvtSem == NULL)
        return SD_SPI_ERR;

    Ecode_t spi_status = SPIDRV_MTransfer(instance->spi_handler, tx_buff, rx_buff, len, spi_callback);
    if (spi_status != ECODE_OK)
        return SD_SPI_ERR;

    if (xSemaphoreTake(xEvtSem, portMAX_DELAY) != pdTRUE)
        return SD_SPI_ERR;

    return (last_dma_status == ECODE_OK) ? SD_SPI_OK : SD_SPI_ERR;
}

SD_Spi_Status_t SD_Spi_Transmit(SD_Spi_Handler_t *instance, const uint8_t *tx_buff, int len)
{
    if (instance == NULL || tx_buff == NULL || len <= 0 || xEvtSem == NULL)
        return SD_SPI_ERR;

    Ecode_t spi_status = SPIDRV_MTransmit(instance->spi_handler, tx_buff, len, spi_callback);
    if (spi_status != ECODE_OK)
        return SD_SPI_ERR;

    if (xSemaphoreTake(xEvtSem, portMAX_DELAY) != pdTRUE)
        return SD_SPI_ERR;

    return (last_dma_status == ECODE_OK) ? SD_SPI_OK : SD_SPI_ERR;
}

SD_Spi_Status_t SD_Spi_Receive(SD_Spi_Handler_t *instance, uint8_t *rx_buff, int len)
{
    if (instance == NULL || rx_buff == NULL || len <= 0 || xEvtSem == NULL)
        return SD_SPI_ERR;

    Ecode_t spi_status = SPIDRV_MReceive(instance->spi_handler, rx_buff, len, spi_callback);
    if (spi_status != ECODE_OK)
        return SD_SPI_ERR;

    if (xSemaphoreTake(xEvtSem, portMAX_DELAY) != pdTRUE)
        return SD_SPI_ERR;

    return (last_dma_status == ECODE_OK) ? SD_SPI_OK : SD_SPI_ERR;
}


SD_Spi_Status_t SD_Spi_ReceiveMulti(SD_Spi_Handler_t *instance, uint8_t *rx_buff, int len)
{
    if (instance == NULL || rx_buff == NULL || len <= 0 || xEvtSem == NULL)
    return SD_SPI_ERR;

    Ecode_t spi_status;
    spi_status = SPIDRV_MReceive(instance->spi_handler,rx_buff,len, spi_callback);
    if (spi_status != ECODE_OK)
      return SD_SPI_ERR;

    if (xSemaphoreTake(xEvtSem, portMAX_DELAY) != pdTRUE)
        return SD_SPI_ERR;

    return (last_dma_status == ECODE_OK) ? SD_SPI_OK : SD_SPI_ERR;
}

#else
  #error "Please select spi transfer mode in CURRENT_SPI_MODE"

#endif
