#pragma once
#include "main.h"

#define  LOG_SLOTS          10922
#define  LOG_BASE_ADDR      0x08040000

typedef struct {
    uint16_t Numbr;
    uint8_t  uid[10];
    uint8_t  uid_len;
    uint32_t time;
} FlashLog;                     /* 20 bytes */

HAL_StatusTypeDef flash_init(void);
HAL_StatusTypeDef flash_log_add(FlashLog LoG);
uint32_t          flash_log_count(void);
HAL_StatusTypeDef flash_log_read(uint32_t index, FlashLog *out);
HAL_StatusTypeDef flash_erase_all(void);