#include "FLASH.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_flash.h"
#include <stdint.h>


uint32_t nextAddr;

HAL_StatusTypeDef flash_init(void) {

    for(uint32_t i = 0; i < LOG_SLOTS; i++) {

        FlashLog f;
        const volatile uint8_t *src = (const volatile uint8_t *)(LOG_BASE_ADDR + (i * sizeof(FlashLog)));


        uint8_t *dst = (uint8_t *)&f;

        for (size_t b = 0; b < sizeof(FlashLog); b++) {
            dst[b] = src[b];
        }
        if (f.Numbr == 0xFFFFU) {
            nextAddr = LOG_BASE_ADDR + i * sizeof(FlashLog);   
            break;
        }
    }
    return HAL_OK;
}

HAL_StatusTypeDef flash_log_add(FlashLog LoG) {

    uint8_t st;

    LoG.Numbr = (nextAddr - LOG_BASE_ADDR) / sizeof(FlashLog);

    const uint32_t *words = (const uint32_t *)&LoG;

    if (HAL_FLASH_Unlock()) {
        return HAL_ERROR;
    }

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                       FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);

    if (nextAddr >= LOG_BASE_ADDR + LOG_SLOTS * sizeof(FlashLog)) {
        return HAL_ERROR;
    }   

    for(uint8_t i = 0; i < (sizeof(FlashLog)/4); i++) {
        st = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
                                nextAddr + (i * 4),
                                words[i]);

        if (st != HAL_OK)
        {
            break;
        }

    }


    HAL_FLASH_Lock();

    nextAddr += sizeof(FlashLog);
    
    return HAL_OK;

}

uint32_t flash_log_count(void) {

    uint32_t count = 0;

    for(uint32_t i = 0; i < LOG_SLOTS; i++) {

        FlashLog f;
        const volatile uint8_t *src = (const volatile uint8_t *)(LOG_BASE_ADDR + (i * sizeof(FlashLog)));


        uint8_t *dst = (uint8_t *)&f;

        for (size_t b = 0; b < sizeof(FlashLog); b++) {
            dst[b] = src[b];
        }

        if (f.Numbr == 0xFFFF) {
            break;
        }
        
        count++;
    }

    return count;
}

HAL_StatusTypeDef flash_log_read(uint32_t index, FlashLog *out)
{
    if (out == NULL) {
        return HAL_ERROR;
    }

    uint32_t count = (nextAddr - LOG_BASE_ADDR) / sizeof(FlashLog);   
    if (index >= count) {
        return HAL_ERROR;                     
    }

    const volatile uint8_t *src = (const volatile uint8_t *)(LOG_BASE_ADDR + index * sizeof(FlashLog));
    uint8_t *dst = (uint8_t *)out;

    for (size_t b = 0; b < sizeof(FlashLog); b++) {
        dst[b] = src[b];
    }

    return HAL_OK;
}


HAL_StatusTypeDef flash_erase_all(void)
{
    FLASH_EraseInitTypeDef erase = {
        .TypeErase    = FLASH_TYPEERASE_SECTORS,
        .Sector       = FLASH_SECTOR_6,
        .NbSectors    = 2,                       
        .VoltageRange = FLASH_VOLTAGE_RANGE_3,   
    };
    uint32_t bad_sector;
    HAL_StatusTypeDef st;

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return HAL_ERROR;
    }
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);

    st = HAL_FLASHEx_Erase(&erase, &bad_sector);   

    HAL_FLASH_Lock();

    nextAddr = LOG_BASE_ADDR;                      
    return st;
}