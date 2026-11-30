#include "lcd.h"

#define LCD_ROWS 2U
#define LCD_COLS 16U
#define LCD_BACKLIGHT 0x08U
#define LCD_ENABLE 0x04U
#define LCD_RS 0x01U
#define LCD_I2C_TIMEOUT_MS 5U

static I2C_HandleTypeDef *lcd_i2c;
static uint16_t lcd_address;
static char desired[LCD_ROWS][LCD_COLS];
static char displayed[LCD_ROWS][LCD_COLS];
static uint8_t cursor_row;
static uint8_t cursor_col;
static uint8_t scan_position;
static bool lcd_ready;

static bool LCD_Write4Bits(uint8_t data)
{
    uint8_t value = data | LCD_BACKLIGHT;
    uint8_t pulse[] = {value, value | LCD_ENABLE, value};

    return HAL_I2C_Master_Transmit(lcd_i2c, lcd_address, pulse, sizeof pulse,
                                   LCD_I2C_TIMEOUT_MS) == HAL_OK;
}

static bool LCD_Send(uint8_t data, uint8_t mode)
{
    return LCD_Write4Bits((data & 0xF0U) | mode)
        && LCD_Write4Bits(((data << 4U) & 0xF0U) | mode);
}

void LCD_Init(I2C_HandleTypeDef *hi2c)
{
    static const uint16_t addresses[] = {0x21U << 1U, 0x27U << 1U, 0x3FU << 1U};
    lcd_i2c = hi2c;
    lcd_address = 0;
    lcd_ready = false;
    scan_position = 0;
    LCD_Clear();
    memset(displayed, 0, sizeof displayed);

    HAL_Delay(50);
    for (size_t i = 0; i < sizeof addresses / sizeof addresses[0]; ++i) {
        if (HAL_I2C_IsDeviceReady(lcd_i2c, addresses[i], 2, LCD_I2C_TIMEOUT_MS) == HAL_OK) {
            lcd_address = addresses[i];
            break;
        }
    }
    if (lcd_address == 0U || !LCD_Write4Bits(0x30U)) {
        return;
    }

    HAL_Delay(5);
    if (!LCD_Write4Bits(0x30U)) {
        return;
    }
    HAL_Delay(1);
    if (!LCD_Write4Bits(0x30U)) {
        return;
    }
    HAL_Delay(1);
    if (!LCD_Write4Bits(0x20U)) {
        return;
    }
    HAL_Delay(1);
    lcd_ready = LCD_Send(0x28U, 0) && LCD_Send(0x0CU, 0) &&
                LCD_Send(0x06U, 0) && LCD_Send(0x01U, 0);
    HAL_Delay(2);
}

void LCD_Clear(void)
{
    memset(desired, ' ', sizeof desired);
    cursor_row = 0;
    cursor_col = 0;
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    cursor_row = row;
    cursor_col = col;
}

void LCD_Print(const char *str)
{
    while (cursor_row < LCD_ROWS && cursor_col < LCD_COLS && *str != '\0') {
        desired[cursor_row][cursor_col++] = *str++;
    }
}

void LCD_PrintNumber(int number)
{
    char buffer[12];
    snprintf(buffer, sizeof buffer, "%d", number);
    LCD_Print(buffer);
}

void LCD_SetLine(uint8_t row, const char *str)
{
    if (row >= LCD_ROWS) {
        return;
    }

    memset(desired[row], ' ', LCD_COLS);
    LCD_SetCursor(row, 0);
    LCD_Print(str);
}

void LCD_Service(void)
{
    if (!lcd_ready) {
        return;
    }

    /* Bound I2C work per scheduler dispatch and skip unchanged characters. */
    for (uint8_t checked = 0; checked < LCD_ROWS * LCD_COLS; ++checked) {
        uint8_t row = scan_position / LCD_COLS;
        uint8_t col = scan_position % LCD_COLS;
        scan_position = (scan_position + 1U) % (LCD_ROWS * LCD_COLS);
        if (desired[row][col] == displayed[row][col]) {
            continue;
        }

        uint8_t address = (row == 0U ? 0x00U : 0x40U) + col;
        if (!LCD_Send(0x80U | address, 0) ||
            !LCD_Send((uint8_t)desired[row][col], LCD_RS)) {
            lcd_ready = false;
            return;
        }
        displayed[row][col] = desired[row][col];
        return;
    }
}
