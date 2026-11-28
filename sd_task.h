#ifndef _AUDIO_TASK_H_
#define _AUDIO_TASK_H_


typedef struct {
    char riff_id[4];        // "RIFF"
    uint32_t file_size;
    char wave_id[4];        // "WAVE"
    char fmt_id[4];         // "fmt "
    uint32_t fmt_size;
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    char data_id[4];        // "data"
    uint32_t data_size;
} WavHeader_t;

#define SD_TASK_STACK_SIZE       4096
#define SD_TASK_PRIORITY          5


void sd_init(void);

#endif
