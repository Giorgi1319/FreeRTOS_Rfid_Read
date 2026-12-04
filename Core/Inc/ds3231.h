/* DS3231 real-time clock on I2C. */
#ifndef DS3231_H
#define DS3231_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t year;      /* 2000..2099 */
    uint8_t  month;     /* 1..12 */
    uint8_t  day;       /* 1..31 */
    uint8_t  hour;      /* 0..23 */
    uint8_t  minute;    /* 0..59 */
    uint8_t  second;    /* 0..59 */
    uint8_t  weekday;   /* 1..7 */
} DS3231_Time;

HAL_StatusTypeDef ds3231_init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef ds3231_get_time(DS3231_Time *time);

#endif /* DS3231_H */
