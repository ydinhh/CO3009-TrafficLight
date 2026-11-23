#include "lcd.h"

#define LCD_I2C_ADDR       (0x27 << 1)  // Đổi thành 0x3F nếu module dùng địa chỉ đó
#define LCD_BACKLIGHT      0x08			// bit bật đèn nền
#define LCD_ENABLE         0x04			// bit E — tạo xung

static I2C_HandleTypeDef *lcd_i2c = NULL;

// Gửi một nhóm 4 bit đến LCD
static void LCD_Write4Bits(uint8_t data){
    uint8_t value = data | LCD_BACKLIGHT; // Gắn bit điều khiển đèn nền vào dữ liệu bằng phép OR

    HAL_I2C_Master_Transmit(lcd_i2c, LCD_I2C_ADDR, &value, 1, 100);

    // bật rồi tắt LCD_ENABLE
    value |= LCD_ENABLE;
    HAL_I2C_Master_Transmit(lcd_i2c, LCD_I2C_ADDR, &value, 1, 100);

    HAL_Delay(1);

    value &= (uint8_t)~LCD_ENABLE;
    HAL_I2C_Master_Transmit(lcd_i2c, LCD_I2C_ADDR, &value, 1, 100);
}

// Gửi một byte hoàn chỉnh bằng cách chia thành hai nửa 4-bit
static void LCD_Send(uint8_t data, uint8_t mode){
    LCD_Write4Bits((data & 0xF0) | mode);
    LCD_Write4Bits(((data << 4) & 0xF0) | mode);
}

// Gửi một lệnh điều khiển LCD, RS=0 cho biết byte là lệnh điều khiển
static void LCD_Command(uint8_t command){
    LCD_Send(command, 0);
    HAL_Delay(2);
}

// Gửi một byte dữ liệu để LCD hiển thị, RS=1 cho biết byte là kí tự
static void LCD_Data(uint8_t data){
    LCD_Send(data, 1);
}

void LCD_Init(I2C_HandleTypeDef *hi2c){
    lcd_i2c = hi2c;

    HAL_Delay(50);

    // Đưa LCD về chế độ 4-bit
    LCD_Write4Bits(0x30);
    HAL_Delay(5);
    LCD_Write4Bits(0x30);
    HAL_Delay(1);
    LCD_Write4Bits(0x30);
    HAL_Delay(1);
    LCD_Write4Bits(0x20);
    HAL_Delay(1);

    LCD_Command(0x28); // 4-bit, 2 dòng, font 5x8
    LCD_Command(0x0C); // Bật hiển thị, tắt con trỏ
    LCD_Command(0x06); // Tự tăng vị trí sau mỗi ký tự
    LCD_Clear();
}

void LCD_Clear(void){
    LCD_Command(0x01);
    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col){
    uint8_t address;

    if (row == 0) address = 0x00 + col;
    else address = 0x40 + col;

    LCD_Command(0x80 | address);
}

void LCD_Print(char *str){
    while (*str){
        LCD_Data((uint8_t)*str);
        str++;
    }
}

void LCD_PrintNumber(int number){
    char buffer[12];

    snprintf(buffer, sizeof(buffer), "%d", number);
    LCD_Print(buffer);
}
