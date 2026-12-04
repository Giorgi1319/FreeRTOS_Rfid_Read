/**
 * HD44780 character LCD over a PCF8574 I2C backpack.
 *
 * Based on alixahedi/I2C-LCD-STM32 (MIT License)
 * https://github.com/alixahedi/I2C-LCD-STM32
 */
#include "i2c_lcd.h"
#include "i2c_bus.h"
#include "FreeRTOS.h"
#include "task.h"

/* PCF8574: P0=RS P1=RW P2=EN P3=BL P4..P7=D4..D7 */
#define LCD_RS          0x01U
#define LCD_EN          0x04U
#define LCD_BL          0x08U

#define LCD_I2C_TIMEOUT 100U

static void lcd_delay_ms(uint32_t ms)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        vTaskDelay(pdMS_TO_TICKS(ms) + 1U);
    }
    else
    {
        HAL_Delay(ms);
    }
}

static uint8_t lcd_bl_bit(const I2C_LCD_HandleTypeDef *lcd)
{
    return lcd->backlight ? LCD_BL : 0U;
}

static void lcd_send(I2C_LCD_HandleTypeDef *lcd, uint8_t value, uint8_t rs)
{
    uint8_t ctrl = lcd_bl_bit(lcd) | rs;
    uint8_t hi = (value & 0xF0U) | ctrl;
    uint8_t lo = (uint8_t)((value << 4) & 0xF0U) | ctrl;
    uint8_t buf[4] = { hi | LCD_EN, hi, lo | LCD_EN, lo };

    i2c_bus_lock();
    HAL_I2C_Master_Transmit(lcd->hi2c, lcd->address, buf, sizeof buf, LCD_I2C_TIMEOUT);
    i2c_bus_unlock();
}

static void lcd_send_nibble(I2C_LCD_HandleTypeDef *lcd, uint8_t nibble)
{
    uint8_t v = (nibble & 0xF0U) | lcd_bl_bit(lcd);
    uint8_t buf[2] = { v | LCD_EN, v };

    i2c_bus_lock();
    HAL_I2C_Master_Transmit(lcd->hi2c, lcd->address, buf, sizeof buf, LCD_I2C_TIMEOUT);
    i2c_bus_unlock();
}

void lcd_send_cmd(I2C_LCD_HandleTypeDef *lcd, uint8_t cmd)
{
    lcd_send(lcd, cmd, 0U);
}

void lcd_send_data(I2C_LCD_HandleTypeDef *lcd, uint8_t data)
{
    lcd_send(lcd, data, LCD_RS);
}

HAL_StatusTypeDef lcd_init(I2C_LCD_HandleTypeDef *lcd)
{
    HAL_StatusTypeDef found;

    lcd->backlight = 1U;

    lcd_delay_ms(50);

    i2c_bus_lock();
    found = HAL_I2C_IsDeviceReady(lcd->hi2c, lcd->address, 3, LCD_I2C_TIMEOUT);
    i2c_bus_unlock();
    if (found != HAL_OK)
    {
        return HAL_ERROR;
    }

    lcd_send_nibble(lcd, 0x30);   /* init into 4-bit mode */
    lcd_delay_ms(5);
    lcd_send_nibble(lcd, 0x30);
    lcd_delay_ms(1);
    lcd_send_nibble(lcd, 0x30);
    lcd_delay_ms(1);
    lcd_send_nibble(lcd, 0x20);
    lcd_delay_ms(1);

    lcd_send_cmd(lcd, 0x28);      /* 4-bit, 2 lines */
    lcd_send_cmd(lcd, 0x08);      /* display off */
    lcd_clear(lcd);
    lcd_send_cmd(lcd, 0x06);      /* entry mode */
    lcd_send_cmd(lcd, 0x0C);      /* display on */

    return HAL_OK;
}

void lcd_clear(I2C_LCD_HandleTypeDef *lcd)
{
    lcd_send_cmd(lcd, 0x01);
    lcd_delay_ms(2);
}

void lcd_gotoxy(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row)
{
    static const uint8_t row_offset[4] = { 0x00, 0x40, 0x14, 0x54 };

    if (row > 3U)
    {
        return;
    }
    lcd_send_cmd(lcd, 0x80U | (uint8_t)(row_offset[row] + col));
}

void lcd_putchar(I2C_LCD_HandleTypeDef *lcd, char ch)
{
    lcd_send_data(lcd, (uint8_t)ch);
}

void lcd_puts(I2C_LCD_HandleTypeDef *lcd, const char *str)
{
    while (*str)
    {
        lcd_send_data(lcd, (uint8_t)*str++);
    }
}

void lcd_backlight(I2C_LCD_HandleTypeDef *lcd, uint8_t on)
{
    uint8_t v;

    lcd->backlight = on ? 1U : 0U;
    v = lcd_bl_bit(lcd);
    i2c_bus_lock();
    HAL_I2C_Master_Transmit(lcd->hi2c, lcd->address, &v, 1, LCD_I2C_TIMEOUT);
    i2c_bus_unlock();
}
