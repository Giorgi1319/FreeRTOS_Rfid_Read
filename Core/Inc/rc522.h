
#ifndef RC522_H
#define RC522_H

#include "main.h"   

#ifdef HAL_SPI_MODULE_ENABLED

#include <stdint.h>


typedef struct {
    SPI_HandleTypeDef *hspi;      
    GPIO_TypeDef      *cs_port;   
    uint16_t           cs_pin;    
    GPIO_TypeDef      *rst_port;  
    uint16_t           rst_pin;  
} SPI_RC522;

HAL_StatusTypeDef rc522_init(SPI_RC522 *rc522);
HAL_StatusTypeDef rc522_read_uid(SPI_RC522 *rc522, uint8_t uid[4]);

#endif /* HAL_SPI_MODULE_ENABLED */
#endif /* RC522_H */
