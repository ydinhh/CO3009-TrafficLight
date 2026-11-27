#include "fsm_tuning.h"
#include <stdio.h>

#define TUNING_BLINK_PERIOD_MS    250   // Tần số chớp đèn báo hiệu màu đang chỉnh
#define ERROR_DISPLAY_DURATION_MS 2000  // Thời gian hiển thị cảnh báo lỗi cấu hình
#define SAVED_DISPLAY_DURATION_MS 1500  // Thời gian hiển thị thông báo đã lưu

static uint8_t tune_blink = 0;

static void update_tuning_lcd(const char *color_name, uint8_t value) {
    char line_buf[17];

    LCD_SetCursor(0, 0);
    snprintf(line_buf, sizeof(line_buf), "TUNE %-6s %02ds ", color_name, value);
    LCD_Print(line_buf);

    LCD_SetCursor(1, 0);
    snprintf(line_buf, sizeof(line_buf), "R:%02d G:%02d Y:%02d  ",
             temp_red, temp_green, temp_yellow);
    LCD_Print(line_buf);
}

static void show_error_lcd(void) {
    char line_buf[17];

    LCD_SetCursor(0, 0);
    LCD_Print("ERR: R != G + Y!");

    LCD_SetCursor(1, 0);
    snprintf(line_buf, sizeof(line_buf), "R:%02d G:%02d Y:%02d  ",
             temp_red, temp_green, temp_yellow);
    LCD_Print(line_buf);
}

static void show_saved_lcd(void) {
    char line_buf[17];

    LCD_SetCursor(0, 0);
    LCD_Print("CONFIG SAVED OK!");

    LCD_SetCursor(1, 0);
    snprintf(line_buf, sizeof(line_buf), "R:%02d G:%02d Y:%02d  ",
             time_red, time_green, time_yellow);
    LCD_Print(line_buf);
}

static void attempt_save_tuning(void) {
    if (validate_tuning_times(temp_red, temp_green, temp_yellow)) {
        time_red = temp_red;
        time_green = temp_green;
        time_yellow = temp_yellow;
        current_tuning_state = TUNE_SAVED;
        traffic_all_red();
        show_saved_lcd();
        setTimer(TIMER_TUNING_MSG, SAVED_DISPLAY_DURATION_MS);
    } else {
        current_tuning_state = TUNE_ERROR;
        traffic_all_red();
        show_error_lcd();
        setTimer(TIMER_TUNING_MSG, ERROR_DISPLAY_DURATION_MS);
    }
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
    if ((current_tuning_state == TUNE_RED ||
         current_tuning_state == TUNE_GREEN ||
         current_tuning_state == TUNE_YELLOW) &&
        isTimerExpired(TIMER_BLINK)) {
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
            if (button_pressed(0)) {
                current_tuning_state = TUNE_GREEN;
                update_tuning_lcd("GREEN", temp_green);
            } else if (button_pressed(1)) {
                if (temp_red < 99) temp_red++;
                update_tuning_lcd("RED", temp_red);
            } else if (button_pressed(2)) {
                if (temp_red > 1) temp_red--;
                update_tuning_lcd("RED", temp_red);
            } else if (button_pressed(3)) {
                attempt_save_tuning();
            }
            break;

        case TUNE_GREEN:
            if (button_pressed(0)) {
                current_tuning_state = TUNE_YELLOW;
                update_tuning_lcd("YELLOW", temp_yellow);
            } else if (button_pressed(1)) {
                if (temp_green < 99) temp_green++;
                update_tuning_lcd("GREEN", temp_green);
            } else if (button_pressed(2)) {
                if (temp_green > 1) temp_green--;
                update_tuning_lcd("GREEN", temp_green);
            } else if (button_pressed(3)) {
                attempt_save_tuning();
            }
            break;

        case TUNE_YELLOW:
            if (button_pressed(0)) {
                mode_switch(MODE_AUTO);
                return;
            } else if (button_pressed(1)) {
                if (temp_yellow < 99) temp_yellow++;
                update_tuning_lcd("YELLOW", temp_yellow);
            } else if (button_pressed(2)) {
                if (temp_yellow > 1) temp_yellow--;
                update_tuning_lcd("YELLOW", temp_yellow);
            } else if (button_pressed(3)) {
                attempt_save_tuning();
            }
            break;

        case TUNE_ERROR:
            if (isTimerExpired(TIMER_TUNING_MSG)) {
                current_tuning_state = TUNE_RED;
                tune_blink = 0;
                setTimer(TIMER_BLINK, TUNING_BLINK_PERIOD_MS);
                update_tuning_lcd("RED", temp_red);
            }
            break;

        case TUNE_SAVED:
            if (isTimerExpired(TIMER_TUNING_MSG)) {
                mode_switch(MODE_AUTO);
                return;
            }
            break;

        default:
            fsm_tuning_init();
            break;
    }
}
