#ifndef _SD_SPI_BRIDGE_H_
#define _SD_SPI_BRIDGE_H_

#include "sd_spi_driver.h"

typedef enum
{
    SD_OK,
    SD_ERR,
    SD_NO_RESPONE,
    SD_TIMEOUT
} SD_Status_t;

#define SD_READ_SINGLE_BLOCK        0U
#define SD_READ_MULTIPLE_BLOCK      1U

#define SD_READ_BLOCK       SD_READ_MULTIPLE_BLOCK


#define SD_DATA_TOKEN_START 0xFE

#define TIMEOUT             3000U

#define SD_CMD_0            0U
#define SD_CMD_1            1U
#define SD_CMD_ACMD41       41U
#define SD_CMD_8            8U
#define SD_CMD_9            9U
#define SD_CMD_10           10U
#define SD_CMD_12           12U
#define SD_CMD_16           16U
#define SD_CMD_17           17U
#define SD_CMD_18           18U
#define SD_CMD_23           23U
#define SD_CMD_ACMD23       23U
#define SD_CMD_24           24U
#define SD_CMD_25           25U
#define SD_CMD_55           55U
#define SD_CMD_58           58U


#define SD_NONE_CRC         0x00
#define SD_CMD_0_CRC        0x4A
#define SD_CMD_8_CRC        0x43

#define SD_NONE_ARG         0x00
#define SD_CMD_8_ARG        0x1AA
#define SD_CMD_ACMD41_ARG   0x40000000
#define SD_CMD_16_ARG       0x200

#define SD_IDLE_RESPONSE    0x01
#define SD_ACTIVE_RESPONSE  0x00


SD_Status_t SD_Init(SD_Spi_Handler_t *instance);
SD_Status_t SD_ReadBlock(SD_Spi_Handler_t *instance, uint32_t sector, uint8_t *buffer);
SD_Status_t SD_ReadMultiBlock(SD_Spi_Handler_t *instance, uint32_t sector, uint8_t *buffer, int num_blocks);
#endif
