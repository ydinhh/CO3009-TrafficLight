#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

void LCD_Init(I2C_HandleTypeDef *hi2c);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(const char *str);
void LCD_SetLine(uint8_t row, const char *str);
void LCD_Service(void);
void LCD_PrintNumber(int number);

#endif
