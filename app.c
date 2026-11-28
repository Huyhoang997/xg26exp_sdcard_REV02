#include "audio_task.h"
#include "debug.h"
#include "sd_task.h"

void app_init(void)
{
  APP_LOG("hello\n");
  sd_init();
}

void app_process_action(void)
{
  // Code xử lý lặp lại
}
