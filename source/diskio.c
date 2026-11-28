/*-----------------------------------------------------------------------*/
/* Low level disk I/O module SKELETON for FatFs     (C)ChaN, 2025        */
/*-----------------------------------------------------------------------*/

#include "ff.h"     /* Basic definitions of FatFs */
#include "diskio.h"   /* Declarations FatFs API */

/* Include file header chứa các hàm SD Card Driver mà bạn vừa viết */
#include "sd_spi_bridge.h"
#include "sd_spi_driver.h"
#include "debug.h"

/* Định nghĩa số Drive cho thẻ SD (thường dùng ổ số 0) */
#define DEV_MMC   0

/*
 * QUAN TRỌNG: Bạn cần có một con trỏ hoặc biến toàn cục chứa thông số
 * cấu hình SPI của thẻ SD. (Bạn cần thay đổi chỗ này cho phù hợp với code Main của bạn)
 */
extern SD_Spi_Handler_t my_sd_spi_instance;

/* Cờ lưu trạng thái của ổ đĩa */
static volatile DSTATUS Stat = STA_NOINIT;


/*-----------------------------------------------------------------------*/
/* Get Drive Status                                                      */
/*-----------------------------------------------------------------------*/
DSTATUS disk_status (
  BYTE pdrv   /* Physical drive nmuber to identify the drive */
)
{
    // FatFs gọi hàm này để xem thẻ có bị rút ra không, hay chưa khởi tạo.
  if (pdrv == DEV_MMC)
    {
    return Stat; // Trả về trạng thái hiện tại (Đã init hay chưa)
  }
  return STA_NOINIT;
}


/*-----------------------------------------------------------------------*/
/* Initialize a Drive                                                    */
/*-----------------------------------------------------------------------*/
DSTATUS disk_initialize (
  BYTE pdrv       /* Physical drive nmuber to identify the drive */
)
{
  SD_Status_t result;

  if (pdrv == DEV_MMC)
    {
        // GỌI HÀM KHỞI TẠO BẠN VỪA VIẾT
    result = SD_Init(&my_sd_spi_instance);

        if (result == SD_OK)
        {
            Stat &= ~STA_NOINIT; // Clear cờ NOINIT -> Báo hiệu thẻ đã sẵn sàng
            return Stat;
        }
        else
        {
            Stat |= STA_NOINIT; // Khởi tạo thất bại
            return Stat;
        }
  }
  return STA_NOINIT;
}


/*-----------------------------------------------------------------------*/
/* Read Sector(s)                                                        */
/*-----------------------------------------------------------------------*/
DRESULT disk_read (
  BYTE pdrv,    /* Physical drive nmuber to identify the drive */
  BYTE *buff,   /* Data buffer to store read data */
  LBA_t sector, /* Start sector in LBA */
  UINT count    /* Number of sectors to read */
)
{
  SD_Status_t result;

  if (pdrv != DEV_MMC || (Stat & STA_NOINIT))
    {
        return RES_NOTRDY; // Ổ đĩa chưa sẵn sàng
    }

#if (SD_READ_BLOCK ==  SD_READ_SINGLE_BLOCK)
    for (UINT i = 0; i < count; i++)
    {
        // GỌI HÀM ĐỌC BẠN VỪA VIẾT
        result = SD_ReadBlock(&my_sd_spi_instance, sector + i, buff + (i * 512));

        if (result != SD_OK)
        {
            return RES_ERROR; // Lỗi phần cứng
        }
    }
#elif (SD_READ_BLOCK == SD_READ_MULTIPLE_BLOCK)

   result = SD_ReadMultiBlock(&my_sd_spi_instance, sector, buff, count); 
    if (result != SD_OK)
    {
        return RES_ERROR;
    }  
#else
    #error "Please select one SD card read mode"
#endif

/*
APP_LOG("disk_read: sector=%lu, count=%u\n",
        (unsigned long)sector,
        (unsigned int)count);
        */
        
    return RES_OK;
}



/*-----------------------------------------------------------------------*/
/* Write Sector(s)                                                       */
/*-----------------------------------------------------------------------*/
#if FF_FS_READONLY == 0

DRESULT disk_write (
  BYTE pdrv,      /* Physical drive nmuber to identify the drive */
  const BYTE *buff, /* Data to be written */
  LBA_t sector,   /* Start sector in LBA */
  UINT count      /* Number of sectors to write */
)
{
  SD_Status_t result;

  if (pdrv != DEV_MMC || (Stat & STA_NOINIT))
    {
        return RES_NOTRDY; // Ổ đĩa chưa sẵn sàng
    }

    // FatFs yêu cầu ghi nhiều sector. Tương tự như hàm read, dùng vòng lặp.
    for (UINT i = 0; i < count; i++)
    {
        // BẠN SẼ CẦN VIẾT HÀM SD_WriteBlock(...) VÀ GỌI Ở ĐÂY
        // result = SD_WriteBlock(&my_sd_spi_instance, sector + i, (uint8_t*)buff + (i * 512));

        if (result != SD_OK)
        {
            return RES_ERROR;
        }
    }

    return RES_OK;
}

#endif


/*-----------------------------------------------------------------------*/
/* Miscellaneous Functions                                               */
/*-----------------------------------------------------------------------*/
DRESULT disk_ioctl (
  BYTE pdrv,    /* Physical drive nmuber (0..) */
  BYTE cmd,   /* Control code */
  void *buff    /* Buffer to send/receive control data */
)
{
    // Hàm này FatFs dùng để đồng bộ bộ nhớ đệm hoặc lấy dung lượng thẻ.
    // Tạm thời nếu bạn chỉ muốn đọc/ghi file cơ bản, có thể trả về RES_OK cho mọi cmd.

    if (pdrv != DEV_MMC || (Stat & STA_NOINIT))
    {
        return RES_NOTRDY;
    }

    switch(cmd)
    {
        case CTRL_SYNC:
            // Hàm này yêu cầu thẻ kết thúc các tác vụ ghi đang dở dang (đợi thẻ nhả trạng thái bận)
            // Hiện tại dùng SPI cơ bản, ta có thể mặc định là OK.
            return RES_OK;

        case GET_SECTOR_COUNT:
            // Báo cho FatFs biết thẻ có bao nhiêu Sector (Tính dung lượng)
            // Lệnh này phức tạp, đòi hỏi phải dùng lệnh CMD9 đọc thanh ghi CSD của thẻ.
            // Nếu bạn không format thẻ, FatFs có thể bỏ qua lệnh này.
            // *(DWORD*)buff = 7744512; // Ví dụ cắm thẻ 4GB
            return RES_OK;

        case GET_SECTOR_SIZE:
            *(WORD*)buff = 512; // Kích thước Sector luôn là 512 bytes
            return RES_OK;

        case GET_BLOCK_SIZE:
            *(DWORD*)buff = 1; // Kích thước Erase Block (mặc định 1)
            return RES_OK;
    }

  return RES_PARERR;
}


uint32_t get_fattime(void)
{
    /*
     * Định dạng thời gian của FatFs (32-bit):
     * bit31:25  Year tính từ 1980 (0..127)
     * bit24:21  Month (1..12)
     * bit20:16  Day of the month (1..31)
     * bit15:11  Hour (0..23)
     * bit10:5   Minute (0..59)
     * bit4:0    Second / 2 (0..29)
     */

    // Ví dụ: Trả về thời gian mặc định là ngày 1 tháng 1 năm 2024, 00:00:00
    // Năm 2024 - 1980 = 44
    return ((uint32_t)(44) << 25) | ((uint32_t)1 << 21) | ((uint32_t)1 << 16);
}
