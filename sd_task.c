#include "FreeRTOS.h"
#include "sd_task.h"
#include "debug.h"
#include "sl_spidrv_instances.h"
#include "diskio.h"
#include "ff.h"
#include <string.h>
#include "i2s_wrapper.h"
#include "task.h"


#define SD_CHUNK_SIZE 4096
uint8_t SD_buffer[SD_CHUNK_SIZE];

SD_Status_t status;
SD_Spi_Handler_t my_sd_spi_instance;
FATFS fs;
FIL file;
UINT bytes_read;

static void sd_task(void *pvParameters);

void sd_init(void)
{

  my_sd_spi_instance.spi_handler = sl_spidrv_eusart_spi_sdcard_handle;
  my_sd_spi_instance.cs_config.cs_port = gpioPortC;
  my_sd_spi_instance.cs_config.cs_pin = 4;

  TaskHandle_t xHandle = NULL;
  static StaticTask_t xTaskBuffer;
  static StackType_t  xStack[SD_TASK_STACK_SIZE];



  // 1. Mount sd card
  FRESULT res = f_mount(&fs, "", 1);
  if (res != FR_OK) {
      printf("Loi: Khong the mount the nho. Ma loi FRESULT: %d\n", res);
      vTaskDelete(NULL);
  }
  else
  {
      printf("SD card init ok!\n");
  }

  xHandle = xTaskCreateStatic(sd_task, "sd_task", SD_TASK_STACK_SIZE, ( void * ) NULL, SD_TASK_PRIORITY , xStack, &xTaskBuffer);

  configASSERT(xHandle != pdPASS);

}


static void sd_task(void *pvParameters)
{
    (void) pvParameters;




    // 2. Mở file WAV
    if (f_open(&file, "bao.wav", FA_READ) == FR_OK)
    {
        WavHeader_t wav_header;

        // 3. Đọc WAV Header trước (44 bytes)
        f_read(&file, &wav_header, sizeof(WavHeader_t), &bytes_read);


        if (strncmp(wav_header.riff_id, "RIFF", 4) == 0 && strncmp(wav_header.wave_id, "WAVE", 4) == 0) {
            APP_LOG("Doc file WAV thanh cong!\n");
            APP_LOG("Sample Rate: %lu Hz\n", wav_header.sample_rate);
            APP_LOG("Channels: %u\n", wav_header.num_channels);
            APP_LOG("Bits per sample: %u\n", wav_header.bits_per_sample);
            APP_LOG("Data size: %lu bytes\n", wav_header.data_size);

            while (1) {
                    FRESULT r = f_read(&file, SD_buffer, SD_CHUNK_SIZE, &bytes_read);
                    if (r != FR_OK || bytes_read == 0U) {
                        break;
                    }

                }
        } else {
            APP_LOG("File khong dung dinh dang WAV.\n");
        }


        f_close(&file);
    } else {
        APP_LOG("Loi: Khong the mo file bao_dong_0134.wav\n");
    }


    while(1)
    {

        vTaskDelay(1);
    }



}
