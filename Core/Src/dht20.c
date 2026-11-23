#include "dht20.h"

#define DHT20_ADDRESS       (0x38 << 1) // Địa chỉ cảm biến

/* Cac lenh cua DHT20 */
#define DHT20_STATUS_CMD    0x71
#define DHT20_MEASURE_CMD   0xAC

static I2C_HandleTypeDef *dht20_i2c = NULL;

static DHT20_Status DHT20_ReadStatus(uint8_t *status){
    uint8_t command = DHT20_STATUS_CMD;

    if (dht20_i2c == NULL || status == NULL) return DHT20_ERROR;

    /* Gui lenh doc trang thai */
    if (HAL_I2C_Master_Transmit(dht20_i2c, DHT20_ADDRESS,
            					&command, 1, 100) != HAL_OK)
    	return DHT20_ERROR;

    /* Doc 1 byte trang thai */
    if (HAL_I2C_Master_Receive(dht20_i2c, DHT20_ADDRESS,
            				   status, 1, 100) != HAL_OK)
        return DHT20_ERROR;

    return DHT20_OK;
}


static DHT20_Status DHT20_ResetRegister(uint8_t reg)
{
    uint8_t tx[3] = {reg, 0x00, 0x00};
    uint8_t rx[3];

    /* Doc gia tri thanh ghi */
    if (HAL_I2C_Master_Transmit(dht20_i2c, DHT20_ADDRESS,
            					tx, 3, 100) != HAL_OK)
        return DHT20_ERROR;

    if (HAL_I2C_Master_Receive(dht20_i2c, DHT20_ADDRESS,
            				   rx, 3, 100) != HAL_OK)
        return DHT20_ERROR;

    /* Ghi lai gia tri voi lenh mask reset */
    tx[0] = 0xB0 | reg;
    tx[1] = rx[1];
    tx[2] = rx[2];

    if (HAL_I2C_Master_Transmit(dht20_i2c, DHT20_ADDRESS,
            					tx, 3, 100) != HAL_OK)
        return DHT20_ERROR;

    return DHT20_OK;
}


DHT20_Status DHT20_Init(I2C_HandleTypeDef *hi2c){
    uint8_t status;

    if (hi2c == NULL) return DHT20_ERROR;

    dht20_i2c = hi2c; // Luu handle I2C
    if (HAL_I2C_IsDeviceReady(dht20_i2c, DHT20_ADDRESS,
            				  3, 100) != HAL_OK){
        dht20_i2c = NULL;
        return DHT20_ERROR; // Kiem tra cam bien co phan hoi
    }

    HAL_Delay(100); // Cho cam bien on dinh sau khi cap nguon

    /* Doc trang thai */
    if (DHT20_ReadStatus(&status) != DHT20_OK) return DHT20_ERROR;

    /* Kiem tra trang thai hieu chuan */
    if ((status & 0x18) != 0x18){
    	if (DHT20_ResetRegister(0x1B) != DHT20_OK) return DHT20_ERROR;
        if (DHT20_ResetRegister(0x1C) != DHT20_OK) return DHT20_ERROR;
        if (DHT20_ResetRegister(0x1E) != DHT20_OK) return DHT20_ERROR;

        /* Cho 10ms sau khi reset cac thanh ghi */
        HAL_Delay(10);

        /* Kiem tra lai trang thai */
        if (DHT20_ReadStatus(&status) != DHT20_OK) return DHT20_ERROR;
        if ((status & 0x18) != 0x18) return DHT20_ERROR;
    }
    return DHT20_OK;
}


DHT20_Status DHT20_StartMeasurement(void)
{
    uint8_t command[3] = {0xAC, 0x33, 0x00};

    if (dht20_i2c == NULL) return DHT20_ERROR;
    if (HAL_I2C_Master_Transmit(dht20_i2c, DHT20_ADDRESS,
            					command, 3, 100) != HAL_OK)
        return DHT20_ERROR;

    return DHT20_OK;
}


static uint8_t DHT20_CalculateCRC(uint8_t *data, uint8_t length){
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < length; i++){
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++){
            if (crc & 0x80) crc = (crc << 1) ^ 0x31;
            else crc <<= 1;
        }
    }
    return crc;
}


DHT20_Status DHT20_ReadData(float *temperature, float *humidity){
    uint8_t data[7];

    uint32_t raw_humidity;
    uint32_t raw_temperature;

    if (dht20_i2c == NULL || temperature == NULL || humidity == NULL)
    	return DHT20_ERROR;

    /* Doc 7 byte tu DHT20 */
    if (HAL_I2C_Master_Receive(dht20_i2c, DHT20_ADDRESS,
            				   data, 7, 100) != HAL_OK)
        return DHT20_ERROR;

    /* Kiem tra cam bien co dang ban khong */
    if (data[0] & 0x80) return DHT20_BUSY;

    /* Kiem tra CRC */
    if (DHT20_CalculateCRC(data, 6) != data[6]) return DHT20_CRC_ERROR;

    /* Lay 20 bit du lieu do am */
    raw_humidity = ((uint32_t)data[1] << 12) |
    			   ((uint32_t)data[2] << 4) |
				   ((uint32_t)data[3] >> 4);

    /* Lay 20 bit du lieu nhiet do */
    raw_temperature = (((uint32_t)data[3] & 0x0F) << 16) |
    				  ((uint32_t)data[4] << 8) |
					  (uint32_t)data[5];

    /* Chuyen doi sang do am (%) */
    *humidity = ((float)raw_humidity / 1048576.0f) * 100.0f;

    /* Chuyen doi sang nhiet do (do C) */
    *temperature = ((float)raw_temperature / 1048576.0f) * 200.0f - 50.0f;

    return DHT20_OK;
}
