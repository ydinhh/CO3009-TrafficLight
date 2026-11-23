#ifndef DHT20_H
#define DHT20_H

#include "main.h"
#include <stdint.h>

typedef enum {
    DHT20_OK = 0,
    DHT20_BUSY,
    DHT20_ERROR,
    DHT20_CRC_ERROR
} DHT20_Status;

DHT20_Status DHT20_Init(I2C_HandleTypeDef *hi2c);
DHT20_Status DHT20_StartMeasurement(void);
DHT20_Status DHT20_ReadData(float *temperature, float *humidity);

#endif
