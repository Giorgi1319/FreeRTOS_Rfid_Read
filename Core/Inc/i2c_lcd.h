/**
 * HD44780 character LCD over a PCF8574 I2C backpack.
 *
 * Based on alixahedi/I2C-LCD-STM32 (MIT License)
 * https://github.com/alixahedi/I2C-LCD-STM32
 */
#ifndef I2C_LCD_H
#define I2C_LCD_H

#include "main.h"
#include <stdint.h>

#define LCD_ADDR_PCF8574    (0x27U << 1)   /* 0x4E */
#define LCD_ADDR_PCF8574A   (0x3FU << 1)   /* 0x7E */

typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t address;
    uint8_t backlight;
} I2C_LCD_HandleTypeDef;

HAL_StatusTypeDef lcd_init(I2C_LCD_HandleTypeDef *lcd);

void lcd_send_cmd(I2C_LCD_HandleTypeDef *lcd, uint8_t cmd);
void lcd_send_data(I2C_LCD_HandleTypeDef *lcd, uint8_t data);
void lcd_putchar(I2C_LCD_HandleTypeDef *lcd, char ch);
void lcd_puts(I2C_LCD_HandleTypeDef *lcd, const char *str);

void lcd_gotoxy(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row);

void lcd_clear(I2C_LCD_HandleTypeDef *lcd);
void lcd_backlight(I2C_LCD_HandleTypeDef *lcd, uint8_t on);

#endif /* I2C_LCD_H */
