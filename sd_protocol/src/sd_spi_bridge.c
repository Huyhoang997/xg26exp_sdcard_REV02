#include "sd_spi_driver.h"
#include "sd_spi_bridge.h"
#include <stdint.h>
#include "debug.h"
#include "sl_sleeptimer.h"


static SD_Status_t SD_SendDummy(SD_Spi_Handler_t *instance)
{
    uint8_t dummy = 0xFF;
    SD_Spi_Status_t spi_status;

    CS_SetMode(instance , CS_HIGH);

    for(int i = 0; i < 10; i++)
    {
        spi_status = SD_Spi_Transmit(instance, &dummy, 1);
        if(spi_status != SD_SPI_OK)
        {
            APP_LOG("Cannot initalize SPI\n");
            return SD_ERR;
        }
    }

    return SD_OK;
}


static SD_Status_t SD_WaitRespone(SD_Spi_Handler_t *instance, uint8_t target_response)
{
    uint8_t dummy = 0xFF;
    uint8_t response = 0xFF;
    uint32_t start_time = 0;
    SD_Spi_Status_t spi_status;
    uint32_t timeout_ticks = sl_sleeptimer_ms_to_tick(TIMEOUT);

    start_time = sl_sleeptimer_get_tick_count();

    do
    {
        spi_status = SD_Spi_Transfer(instance, &dummy, &response, 1);

        if(spi_status != SD_SPI_OK)
        {
            APP_LOG("SPI Transfer failed\n");
            return SD_ERR;
        }

        if ((response & 0x80) == 0)
        {
            if (response == target_response)
            {
                return SD_OK;
            }
            else if (response == SD_IDLE_RESPONSE)
            {
                APP_LOG("SD Busy!\n");
            }
            else
            {
                APP_LOG("SD Error ID: %d\n", response);
                return SD_ERR;
            }
        }

        if ((sl_sleeptimer_get_tick_count() - start_time) > timeout_ticks)
        {
            return SD_NO_RESPONE;
        }

    } while(1);

    return SD_OK;
}


SD_Status_t SD_SendCmd(SD_Spi_Handler_t *instance, uint8_t cmd, uint32_t arg, uint8_t crc, uint8_t target_response)
{
    uint8_t cmd_packet[6];
    cmd_packet[0] = 0x40 | cmd;
    cmd_packet[1] = (arg >> 24) & 0xFF;
    cmd_packet[2] = (arg >> 16) & 0xFF;
    cmd_packet[3] = (arg >> 8) & 0xFF;
    cmd_packet[4] = (arg) & 0xFF;
    cmd_packet[5] = (crc << 1) | 0x01;

    SD_Spi_Status_t spi_status;

    CS_SetMode(instance , CS_LOW);

    spi_status = SD_Spi_Transmit(instance, cmd_packet, 6);
    if(spi_status != SD_SPI_OK)
    {
        APP_LOG("Cannot initalize SPI\n");
        return SD_ERR;
    }

    SD_Status_t sd_status;
    sd_status = SD_WaitRespone(instance, target_response);
    if(sd_status != SD_OK)
    {
        APP_LOG("SD card no response...\n");
        return sd_status;
    }
    else if (sd_status == SD_OK)
    {
        APP_LOG("SD card responsed...\n");
    }

    CS_SetMode(instance , CS_HIGH);

    return SD_OK;
}

SD_Status_t SD_ReadBlock(SD_Spi_Handler_t *instance, uint32_t sector, uint8_t *buffer)
{
    if (instance == NULL || buffer == NULL)
        return SD_ERR;

    uint32_t address;
    SD_Status_t sd_status;
    address = sector;


    uint8_t cmd_packet[6];
    cmd_packet[0] = 0x40 | SD_CMD_17;
    cmd_packet[1] = (address >> 24) & 0xFF;
    cmd_packet[2] = (address >> 16) & 0xFF;
    cmd_packet[3] = (address >> 8) & 0xFF;
    cmd_packet[4] = (address) & 0xFF;
    cmd_packet[5] = 0xFF;

    CS_SetMode(instance, CS_LOW);

    // 2. Gửi lệnh CMD17
    SD_Spi_Transmit(instance, cmd_packet, 6);

    sd_status = SD_WaitRespone(instance, SD_ACTIVE_RESPONSE);
    if (sd_status != SD_OK)
    {
        APP_LOG("CMD17 R1 Error!\n");
        CS_SetMode(instance, CS_HIGH);
        return SD_ERR;
    }

    // 4. Chờ Data Token (0xFE) báo hiệu thẻ chuẩn bị nhả dữ liệu
    uint8_t token = 0xFF;
    uint32_t start_time = sl_sleeptimer_get_tick_count();
    uint32_t timeout_ticks = sl_sleeptimer_ms_to_tick(200); // Đọc thường rất nhanh, timeout 200ms là dư dả

    do
    {
        uint8_t dummy = 0xFF;
        SD_Spi_Transfer(instance, &dummy, &token, 1);
        if (token == SD_DATA_TOKEN_START)
        {
            break; // Thẻ đã gửi mã 0xFE, dữ liệu 512 bytes nằm ngay phía sau
        }
    } while ((sl_sleeptimer_get_tick_count() - start_time) < timeout_ticks);

    if (token != SD_DATA_TOKEN_START)
    {
        APP_LOG("Read Timeout. Expected 0xFE, got 0x%02X\n", token);
        CS_SetMode(instance, CS_HIGH);
        return SD_ERR;
    }

    // 5. Read 512 Byte data into buffer
    SD_Spi_Receive(instance, buffer, 512);

    // 6. Ignore 2 byte CRC
    uint8_t crc_dummy[2];
    SD_Spi_Receive(instance, crc_dummy, 2);

    // 7. Pull CS to high, end transaction
    CS_SetMode(instance, CS_HIGH);

    // 8. Send 1 byte dummy to release MISO
    uint8_t dummy = 0xFF;
    SD_Spi_Transmit(instance, &dummy, 1);

    return SD_OK;
}



SD_Status_t SD_ReadMultiBlock(SD_Spi_Handler_t *instance, uint32_t sector, uint8_t *buffer, int num_blocks)
{
    if (instance == NULL || buffer == NULL || num_blocks <= 0)
    {
        return SD_ERR;
    }

    //APP_LOG("CMD18: sector=%lu, num_blocks=%d\n",
    //    (unsigned long)sector,
    //    num_blocks);

    uint8_t cmd_packet[6];
    cmd_packet[0] = 0x40 | SD_CMD_18;
    cmd_packet[1] = (sector >> 24) & 0xFF;
    cmd_packet[2] = (sector >> 16) & 0xFF;
    cmd_packet[3] = (sector >> 8) & 0xFF;
    cmd_packet[4] = (sector) & 0xFF;
    cmd_packet[5] = 0x01;

    CS_SetMode(instance, CS_LOW);

    /* Send command 18 (Receive multiple packet) */
    SD_Spi_Transmit(instance, cmd_packet, 6);

    SD_Status_t sd_status;
    SD_Spi_Status_t spi_status;
    sd_status = SD_WaitRespone(instance, SD_ACTIVE_RESPONSE);
    if (sd_status != SD_OK)
    {
        APP_LOG("CMD18 R1 Error!\n");
        CS_SetMode(instance, CS_HIGH);
        return SD_ERR;
    }
    /* Receive data packet */
    /* 1. Receive data token */
    for (int i = 0; i < num_blocks; i++)
    {
        uint8_t data_token = 0;
        uint32_t time_start = sl_sleeptimer_get_tick_count();
        uint32_t timeout_ticks = sl_sleeptimer_ms_to_tick(200);

        /* Extract token byte */
        do {
            spi_status = SD_Spi_Receive(instance, &data_token, 1);
            if (spi_status != SD_SPI_OK) return SD_ERR;

            if (data_token == SD_DATA_TOKEN_START)
            {
                break;
            }
        }while ((sl_sleeptimer_get_tick_count() - time_start) < timeout_ticks);

        if (data_token != SD_DATA_TOKEN_START)
        {
            APP_LOG("Read Timeout. Expected 0xFE, got 0x%02X\n", data_token);
            CS_SetMode(instance, CS_HIGH);
            return SD_ERR;
        }

        /* Receive multiple blocks */
        spi_status = SD_Spi_Receive(instance, &buffer[i * 512], 512);
        if (spi_status != SD_SPI_OK) return SD_ERR;
        /* Ignore crc bytes */
        uint8_t dummy_crc[2];
        SD_Spi_Receive(instance, dummy_crc, 2);    
    }

    /* 2. Stop transaction */
    cmd_packet[0] = 0x40 | SD_CMD_12;
    cmd_packet[1] = (0x00 >> 24) & 0xFF;
    cmd_packet[2] = (0x00 >> 16) & 0xFF;
    cmd_packet[3] = (0x00 >> 8) & 0xFF;
    cmd_packet[4] = (0x00) & 0xFF;
    cmd_packet[5] = 0x01;

    spi_status = SD_Spi_Transmit(instance, cmd_packet, 6);
    if (spi_status != SD_SPI_OK)
    {
        CS_SetMode(instance, CS_HIGH);
        return sd_status;
    }  

    uint8_t stuff_byte = 0;
    uint8_t respone_byte = 0;

    spi_status = SD_Spi_Receive(instance, &stuff_byte, 1);
    if (spi_status != SD_SPI_OK) return SD_ERR;

    spi_status = SD_Spi_Receive(instance, &respone_byte, 1);
    if (spi_status != SD_SPI_OK) return SD_ERR;

    if (respone_byte != SD_ACTIVE_RESPONSE)
    {
        return SD_ERR;
    }
    
    uint8_t dummy = 0xFF;
    SD_Spi_Transmit(instance, &dummy, 1);

    CS_SetMode(instance, CS_HIGH);
    //APP_LOG("Read_successed!\n");
    
    return SD_OK;
}


SD_Status_t SD_Init(SD_Spi_Handler_t *instance)
{
    if (instance == NULL)
    return SD_ERR;

#if (CURRENT_SPI_MODE == SPI_DMA_RTOS_MODE)
    SD_Spi_RtosInit();
#endif

    SD_Status_t sd_status;
    /* SD card init flow */
    SPIDRV_SetBitrate(instance->spi_handler, SPI_NOR_SPEED);
    /* 1.Send dummy for 1ms */
    sd_status = SD_SendDummy(instance);
    if(sd_status != SD_OK)
    {
        APP_LOG("Cannot send dummy!\n");
        return sd_status;
    }
    /* 2.Send command 0 (GO_IDLE_STATE) */
    sd_status = SD_SendCmd(instance, SD_CMD_0, SD_NONE_ARG, SD_CMD_0_CRC, SD_IDLE_RESPONSE);
    if(sd_status != SD_OK)
    {
        APP_LOG("CMD0 Failed, Error: %d\n", sd_status);
        return sd_status;
    }
    else
    {
        APP_LOG("Send command 0...\n");
    }
    /* 3.Send command 8 */
    sd_status = SD_SendCmd(instance, SD_CMD_8, SD_CMD_8_ARG, SD_CMD_8_CRC, SD_IDLE_RESPONSE);
    if(sd_status != SD_OK)
    {
        APP_LOG("CMD8 Failed, Error: %d\n", sd_status);
        return sd_status;
    }
    else
    {
        APP_LOG("Send command 8...\n");
    }

    /* 4.Send command ACMD41 */
    for(int i = 0; i < 10; i++)
    {
      sd_status = SD_SendCmd(instance, SD_CMD_55, SD_NONE_ARG, SD_NONE_CRC, SD_IDLE_RESPONSE);
             if(sd_status != SD_OK)
             {
                 APP_LOG("CMD55 Failed, Error: %d\n", sd_status);
                 return sd_status;
             }
             else
             {
                 APP_LOG("Send command 55...\n");
             }

        sd_status = SD_SendCmd(instance, SD_CMD_ACMD41, SD_CMD_ACMD41_ARG, SD_NONE_CRC, SD_ACTIVE_RESPONSE);
        if(sd_status != SD_OK)
        {
            APP_LOG("CMD_ACMD41 Failed, Error: %d\n", sd_status);
        }
        else
        {
            APP_LOG("Send command ACMD41...\n");
            break;
        }
    }

    /* 5.Send command 58 */
    SD_Spi_Status_t spi_status;
    uint8_t ocr[4];
    sd_status = SD_SendCmd(instance, SD_CMD_58, SD_NONE_ARG, SD_NONE_CRC, SD_ACTIVE_RESPONSE);
    if(sd_status != SD_OK)
    {
        APP_LOG("CMD_ACMD41 Failed, Error: %d\n", sd_status);
    }
    else
    {
        APP_LOG("Send command 58...\n");
    }

    spi_status = SD_Spi_Receive(instance, ocr, 4);
    if(spi_status != SD_SPI_OK)
    {
        return SD_ERR;
    }


    uint8_t check_ocr = (ocr[0] >> 6) & 0x01;
    const char *sd_type[2] = {"SDSC", "SDHC"};
    APP_LOG("SD card format: %s\n", sd_type[check_ocr]);
    APP_LOG("SD card init successful\n");

    /* Set higher spi clock */
    spi_status = SD_Spi_SetClock(instance, SPI_HIGH_SPEED);
    if(spi_status != SD_SPI_OK)
    {
        APP_LOG("\nChanging SPI speed fail...\n");
        return SD_ERR;
    }

    APP_LOG("\nChanging SPI speed...\n");

    uint32_t spi_current_speed = 0;
    spi_status =  SD_Spi_GetClock(instance, &spi_current_speed);
    if(spi_status != SD_SPI_OK)
    {
        APP_LOG("\nRead SPI speed fail...\n");
        return SD_ERR;
    }
    APP_LOG("SPI current speed: %lu\n", spi_current_speed);
    return SD_OK;
}
