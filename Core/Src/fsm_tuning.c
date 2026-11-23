#include "fsm_tuning.h"
#include <stdio.h>

#define TUNING_BLINK_PERIOD_MS    300   // Tần số chớp đèn báo hiệu màu đang chỉnh (~3.3Hz)
#define ERROR_DISPLAY_DURATION_MS 2000  // Thời gian hiển thị cảnh báo lỗi cấu hình

static uint8_t tune_blink = 0;

static void update_tuning_lcd(const char *color_name, uint8_t value) {
    char line_buf[17];

    LCD_SetCursor(0, 0);
    snprintf(line_buf, sizeof(line_buf), "TUNE: %-6s    ", color_name);
    LCD_Print(line_buf);

    LCD_SetCursor(1, 0);
    snprintf(line_buf, sizeof(line_buf), "VAL: %02ds [B4:SAVE]", value);
    LCD_Print(line_buf);
}

static void show_error_lcd(void) {
    char line_buf[17];

    LCD_SetCursor(0, 0);
    LCD_Print("ERR: R != G + Y!");

    LCD_SetCursor(1, 0);
    snprintf(line_buf, sizeof(line_buf), "R:%02d G:%02d Y:%02d",
             temp_red, temp_green, temp_yellow);
    LCD_Print(line_buf);
}

static void show_saved_lcd(void) {
    LCD_SetCursor(0, 0);
    LCD_Print("CONFIG SAVED OK!");
    LCD_SetCursor(1, 0);
    LCD_Print("RETURN AUTO...  ");
}

void fsm_tuning_init(void) {
    current_tuning_state = TUNE_RED;
    temp_red = time_red;
    temp_green = time_green;
    temp_yellow = time_yellow;

    tune_blink = 0;
    setTimer(TIMER_BLINK, TUNING_BLINK_PERIOD_MS);
    update_tuning_lcd("RED", temp_red);
}

void fsm_tuning_run(void) {
    /* Nhấp nháy màu đèn tương ứng đang chỉnh */
    if (isTimerExpired(TIMER_BLINK)) {
        setTimer(TIMER_BLINK, TUNING_BLINK_PERIOD_MS);
        tune_blink = !tune_blink;

        if (tune_blink) {
            switch (current_tuning_state) {
                case TUNE_RED:
                    traffic_all_red();
                    break;
                case TUNE_GREEN:
                    traffic_all_green();
                    break;
                case TUNE_YELLOW:
                    traffic_all_yellow();
                    break;
                default:
                    traffic_all_off();
                    break;
            }
        } else {
            traffic_all_off();
        }
    }

    switch (current_tuning_state) {
        case TUNE_RED:
            /* Nút 1: Chuyển sang chỉnh đèn Xanh */
            if (button_pressed(0)) {
                current_tuning_state = TUNE_GREEN;
                update_tuning_lcd("GREEN", temp_green);
            }
            /* Nút 2: Tăng thời gian (+1s, max 99) */
            else if (button_pressed(1)) {
                if (temp_red < 99) temp_red++;
                update_tuning_lcd("RED", temp_red);
            }
            /* Nút 3: Giảm thời gian (-1s, min 1) */
            else if (button_pressed(2)) {
                if (temp_red > 1) temp_red--;
                update_tuning_lcd("RED", temp_red);
            }
            /* Nút 4: Xác nhận và Lưu */
            else if (button_pressed(3)) {
                if (validate_tuning_times(temp_red, temp_green, temp_yellow)) {
                    time_red = temp_red;
                    time_green = temp_green;
                    time_yellow = temp_yellow;
                    show_saved_lcd();
                    mode_switch(MODE_AUTO);
                } else {
                    current_tuning_state = TUNE_ERROR;
                    show_error_lcd();
                    setTimer(TIMER_MANUAL_TRANS, ERROR_DISPLAY_DURATION_MS);
                }
            }
            break;

        case TUNE_GREEN:
            /* Nút 1: Chuyển sang chỉnh đèn Vàng */
            if (button_pressed(0)) {
                current_tuning_state = TUNE_YELLOW;
                update_tuning_lcd("YELLOW", temp_yellow);
            }
            /* Nút 2: Tăng thời gian (+1s, max 99) */
            else if (button_pressed(1)) {
                if (temp_green < 99) temp_green++;
                update_tuning_lcd("GREEN", temp_green);
            }
            /* Nút 3: Giảm thời gian (-1s, min 1) */
            else if (button_pressed(2)) {
                if (temp_green > 1) temp_green--;
                update_tuning_lcd("GREEN", temp_green);
            }
            /* Nút 4: Xác nhận và Lưu */
            else if (button_pressed(3)) {
                if (validate_tuning_times(temp_red, temp_green, temp_yellow)) {
                    time_red = temp_red;
                    time_green = temp_green;
                    time_yellow = temp_yellow;
                    show_saved_lcd();
                    mode_switch(MODE_AUTO);
                } else {
                    current_tuning_state = TUNE_ERROR;
                    show_error_lcd();
                    setTimer(TIMER_MANUAL_TRANS, ERROR_DISPLAY_DURATION_MS);
                }
            }
            break;

        case TUNE_YELLOW:
            /* Nút 1: Vòng lại chỉnh đèn Đỏ */
            if (button_pressed(0)) {
                current_tuning_state = TUNE_RED;
                update_tuning_lcd("RED", temp_red);
            }
            /* Nút 2: Tăng thời gian (+1s, max 99) */
            else if (button_pressed(1)) {
                if (temp_yellow < 99) temp_yellow++;
                update_tuning_lcd("YELLOW", temp_yellow);
            }
            /* Nút 3: Giảm thời gian (-1s, min 1) */
            else if (button_pressed(2)) {
                if (temp_yellow > 1) temp_yellow--;
                update_tuning_lcd("YELLOW", temp_yellow);
            }
            /* Nút 4: Xác nhận và Lưu */
            else if (button_pressed(3)) {
                if (validate_tuning_times(temp_red, temp_green, temp_yellow)) {
                    time_red = temp_red;
                    time_green = temp_green;
                    time_yellow = temp_yellow;
                    show_saved_lcd();
                    mode_switch(MODE_AUTO);
                } else {
                    current_tuning_state = TUNE_ERROR;
                    show_error_lcd();
                    setTimer(TIMER_MANUAL_TRANS, ERROR_DISPLAY_DURATION_MS);
                }
            }
            break;

        case TUNE_ERROR:
            /* Chờ hiển thị lỗi xong thì quay lại màn hình chỉnh */
            if (isTimerExpired(TIMER_MANUAL_TRANS)) {
                current_tuning_state = TUNE_RED;
                update_tuning_lcd("RED", temp_red);
            }
            break;

        default:
            fsm_tuning_init();
            break;
    }
}
