
#include "rc522.h"

#ifdef HAL_SPI_MODULE_ENABLED

#include <string.h>
#include "FreeRTOS.h"
#include "task.h"



static HAL_StatusTypeDef rc522_write(SPI_RC522 *rc522, uint8_t reg, uint8_t *data)
{
    HAL_StatusTypeDef st;
    uint8_t txData[2] = { (reg << 1) & 0x7E, *data };

    HAL_GPIO_WritePin(rc522->cs_port, rc522->cs_pin, GPIO_PIN_RESET);
    st = HAL_SPI_Transmit(rc522->hspi, txData, 2, 100);
    HAL_GPIO_WritePin(rc522->cs_port, rc522->cs_pin, GPIO_PIN_SET);

    return st;
}

static HAL_StatusTypeDef rc522_read(SPI_RC522 *rc522, uint8_t reg, uint8_t *data)
{
    HAL_StatusTypeDef st;
    uint8_t Data[2] = { ((reg << 1) & 0x7E) | 0x80, 0x00 };

    HAL_GPIO_WritePin(rc522->cs_port, rc522->cs_pin, GPIO_PIN_RESET);
    st = HAL_SPI_TransmitReceive(rc522->hspi, Data, Data, 2, 100);
    HAL_GPIO_WritePin(rc522->cs_port, rc522->cs_pin, GPIO_PIN_SET);

    *data = Data[1];

    return st;
}

static HAL_StatusTypeDef rc522_set_bits(SPI_RC522 *rc522, uint8_t reg, uint8_t mask)
{
    uint8_t value;
    HAL_StatusTypeDef st;

    st = rc522_read(rc522, reg, &value);
    if (st != HAL_OK) {
        return st;
    }

    value |= mask;

    return rc522_write(rc522, reg, &value);
}

static HAL_StatusTypeDef rc522_clear_bits(SPI_RC522 *rc522, uint8_t reg, uint8_t mask)
{
    uint8_t value;
    HAL_StatusTypeDef st;

    st = rc522_read(rc522, reg, &value);
    if (st != HAL_OK) {
        return st;
    }

    value &= ~mask;

    return rc522_write(rc522, reg, &value);
}


HAL_StatusTypeDef rc522_init(SPI_RC522 *rc522) {

    HAL_StatusTypeDef st;

    HAL_GPIO_WritePin(rc522->cs_port,  rc522->cs_pin,  GPIO_PIN_SET);

    HAL_GPIO_WritePin(rc522->rst_port, rc522->rst_pin, GPIO_PIN_RESET);  /* hard reset */
    vTaskDelay(pdMS_TO_TICKS(1));
    HAL_GPIO_WritePin(rc522->rst_port, rc522->rst_pin, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(50));

    st = rc522_write(rc522, 0x01, (uint8_t[]){0x0F});   /* CommandReg: SoftReset */
    vTaskDelay(pdMS_TO_TICKS(50));

    st = rc522_write(rc522, 0x2A, (uint8_t[]){0x8D});   /* TModeReg */
    if (st != HAL_OK) {
        return st;
    }
    st = rc522_write(rc522, 0x2B, (uint8_t[]){0x3E});   /* TPrescalerReg */
    if (st != HAL_OK) {
        return st;
    }
    st = rc522_write(rc522, 0x2D, (uint8_t[]){30});     /* TReloadRegL */
    if (st != HAL_OK) {
        return st;
    }
    st = rc522_write(rc522, 0x2C, (uint8_t[]){0});      /* TReloadRegH */
    if (st != HAL_OK) {
        return st;
    }
    st = rc522_write(rc522, 0x15, (uint8_t[]){0x40});   /* TxASKReg */
    if (st != HAL_OK) {
        return st;
    }
    st = rc522_write(rc522, 0x11, (uint8_t[]){0x3D});   /* ModeReg */
    if (st != HAL_OK) {
        return st;
    }

    rc522_set_bits(rc522, 0x14, 0x03);                  /* TxControlReg: antenna on */

    uint8_t version;
    rc522_read(rc522, 0x37, &version);                  /* VersionReg */
    if (version == 0x00 || version == 0xFF) {
        return HAL_ERROR;
    }
    return HAL_OK;
}

static HAL_StatusTypeDef rc522_transceive(SPI_RC522 *rc522,
                                          const uint8_t *send, uint8_t send_len,
                                          uint8_t *back, uint8_t *back_len,
                                          uint8_t last_bits)
{
    uint8_t irq, err, level, b;

    rc522_write(rc522, 0x01, (uint8_t[]){0x00});     /* CommandReg: Idle */
    rc522_write(rc522, 0x04, (uint8_t[]){0x7F});     /* ComIrqReg: clear */
    rc522_write(rc522, 0x0A, (uint8_t[]){0x80});     /* FIFOLevelReg: flush */

    for (uint8_t i = 0; i < send_len; i++) {
        b = send[i];
        rc522_write(rc522, 0x09, &b);                /* FIFODataReg */
    }

    rc522_write(rc522, 0x0D, &last_bits);            /* BitFramingReg */
    rc522_write(rc522, 0x01, (uint8_t[]){0x0C});     /* CommandReg: Transceive */
    rc522_set_bits(rc522, 0x0D, 0x80);               /* StartSend */

    uint32_t start = HAL_GetTick();
    do {
        rc522_read(rc522, 0x04, &irq);               /* ComIrqReg */
        if (HAL_GetTick() - start > 50) {
            irq = 0x01;
            break;
        }
    } while ((irq & 0x31) == 0);                     /* RxIRq | IdleIRq | TimerIRq */

    rc522_clear_bits(rc522, 0x0D, 0x80);

    if (irq & 0x01) {
        return HAL_TIMEOUT;                          /* no card */
    }

    rc522_read(rc522, 0x06, &err);                   /* ErrorReg */
    if (err & 0x1B) {
        return HAL_ERROR;
    }

    rc522_read(rc522, 0x0A, &level);                 /* FIFOLevelReg */
    level &= 0x7F;
    if (level > *back_len) {
        return HAL_ERROR;
    }

    for (uint8_t i = 0; i < level; i++) {
        rc522_read(rc522, 0x09, &back[i]);           /* FIFODataReg */
    }
    *back_len = level;

    return HAL_OK;
}

static HAL_StatusTypeDef rc522_request(SPI_RC522 *rc522)
{
    uint8_t cmd = 0x26;                              /* REQA */
    uint8_t atqa[2];
    uint8_t len = sizeof atqa;

    HAL_StatusTypeDef st = rc522_transceive(rc522, &cmd, 1, atqa, &len, 7);
    if (st != HAL_OK) {
        return st;
    }
    return (len == 2) ? HAL_OK : HAL_ERROR;
}

static HAL_StatusTypeDef rc522_anticoll(SPI_RC522 *rc522, uint8_t uid[4])
{
    uint8_t cmd[2] = { 0x93, 0x20 };                 /* ANTICOLL, cascade level 1 */
    uint8_t back[5];
    uint8_t len = sizeof back;

    rc522_clear_bits(rc522, 0x0E, 0x80);             /* CollReg */

    HAL_StatusTypeDef st = rc522_transceive(rc522, cmd, 2, back, &len, 0);
    if (st != HAL_OK) {
        return st;
    }
    if (len != 5) {
        return HAL_ERROR;
    }
    if ((back[0] ^ back[1] ^ back[2] ^ back[3]) != back[4]) {
        return HAL_ERROR;
    }

    memcpy(uid, back, 4);
    return HAL_OK;
}

HAL_StatusTypeDef rc522_read_uid(SPI_RC522 *rc522, uint8_t uid[4])
{
    HAL_StatusTypeDef st;

    rc522_clear_bits(rc522, 0x08, 0x08);             /* Status2Reg: crypto off */

    st = rc522_request(rc522);
    if (st != HAL_OK) {
        return st;
    }
    return rc522_anticoll(rc522, uid);
}




#endif /* HAL_SPI_MODULE_ENABLED */
