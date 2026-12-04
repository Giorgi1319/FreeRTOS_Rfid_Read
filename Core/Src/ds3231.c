#include "ds3231.h"
#include "i2c_bus.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_i2c.h"
#include <stdint.h>

#ifdef HAL_I2C_MODULE_ENABLED


#define DS3231_ADDR     (0x68 << 1)   
#define DS3231_TIMEOUT  50           
#define REG_CONTROL     0x0E
#define CONTROL_EOSC    0x80          

static I2C_HandleTypeDef *ds_i2c;     
static HAL_StatusTypeDef ds3231_read(uint8_t reg, uint8_t *buf, uint16_t len)
{
    HAL_StatusTypeDef st;

    i2c_bus_lock();                              
    st = HAL_I2C_Mem_Read(ds_i2c, DS3231_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                          buf, len, DS3231_TIMEOUT);
    i2c_bus_unlock();

    return st;
}

static HAL_StatusTypeDef ds3231_write(uint8_t reg, uint8_t *buf, uint16_t len)
{
    HAL_StatusTypeDef st;

    i2c_bus_lock();                              
    st = HAL_I2C_Mem_Write(ds_i2c, DS3231_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                           buf, len, DS3231_TIMEOUT);
    i2c_bus_unlock();

    return st;
}


static uint8_t bcd_to_bin(uint8_t bcd)
{
    uint8_t tens = bcd >> 4;      
    uint8_t ones = bcd & 0x0F;    

    return tens * 10 + ones;
}

HAL_StatusTypeDef ds3231_init(I2C_HandleTypeDef *hi2c)
{
    HAL_StatusTypeDef st;
    uint8_t control;

    ds_i2c = hi2c;

    i2c_bus_lock();
    st = HAL_I2C_IsDeviceReady(hi2c, DS3231_ADDR, 3, DS3231_TIMEOUT);
    i2c_bus_unlock();

    if (st == HAL_OK) {

        control &= ~CONTROL_EOSC;

        st = ds3231_write(REG_CONTROL, &control, 1);

    }
    return st;
}

HAL_StatusTypeDef ds3231_get_time(DS3231_Time *time)
{
    HAL_StatusTypeDef tm;
    uint8_t t[3];

    tm = ds3231_read(0x00, t, 3);

    if (tm != HAL_OK) {
        return tm;
    }

    time->second  = bcd_to_bin(t[0] & 0x7F);
    time->minute  = bcd_to_bin(t[1] & 0x7F);
    time->hour    = bcd_to_bin(t[2] & 0x3F);
    time->weekday = t[3] & 0x07;               
    time->day     = bcd_to_bin(t[4] & 0x3F);
    time->month   = bcd_to_bin(t[5] & 0x1F);
    time->year    = 2000 + bcd_to_bin(t[6]);

    return HAL_OK;
}

#endif