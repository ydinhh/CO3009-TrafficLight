#include "fsm_automatic.h"
#include <stdio.h>

#define AUTO_STARTUP_RED_SEC  2
#define AUTO_LCD_REFRESH_MS   500

static int clamp_tenths(float val) {
    int scaled = (int)(val * 10.0f + (val >= 0.0f ? 0.5f : -0.5f));
    if (scaled < 0) return 0;
    if (scaled > 999) return 999;
    return scaled;
}

static void update_auto_lcd(char color1, char color2) {
    char line_buf[17];

    LCD_SetCursor(0, 0);
    snprintf(line_buf, sizeof(line_buf), "AUTO 1:%c%02d 2:%c%02d",
             color1, countdown_line1, color2, countdown_line2);
    LCD_Print(line_buf);

    LCD_SetCursor(1, 0);
    if (env_data_valid) {
        int t10 = clamp_tenths(env_temperature);
        int h10 = clamp_tenths(env_humidity);
        snprintf(line_buf, sizeof(line_buf), "T:%2d.%1dC  H:%2d.%1d%%",
                 t10 / 10, t10 % 10, h10 / 10, h10 % 10);
        LCD_Print(line_buf);
    } else {
        LCD_Print("T:--.-C  H:--.-%");
    }
}

static void refresh_current_auto_lcd(void) {
    switch (current_auto_state) {
        case AUTO_INIT:
            update_auto_lcd('R', 'R');
            break;
        case AUTO_RED1_GREEN2:
            update_auto_lcd('R', 'G');
            break;
        case AUTO_RED1_YELLOW2:
            update_auto_lcd('R', 'Y');
            break;
        case AUTO_GREEN1_RED2:
            update_auto_lcd('G', 'R');
            break;
        case AUTO_YELLOW1_RED2:
            update_auto_lcd('Y', 'R');
            break;
        default:
            update_auto_lcd('R', 'R');
            break;
    }
}

static void enter_auto_red1_green2(void) {
    current_auto_state = AUTO_RED1_GREEN2;
    traffic_set(TRAFFIC_LINE_1, RED);
    traffic_set(TRAFFIC_LINE_2, GREEN);
    countdown_line1 = time_red;
    countdown_line2 = time_green;
}

void fsm_automatic_init(void) {
    current_auto_state = AUTO_INIT;
    traffic_all_red();

    countdown_line1 = AUTO_STARTUP_RED_SEC;
    countdown_line2 = AUTO_STARTUP_RED_SEC;

    setTimer(TIMER_AUTO_FSM, 1000);
    setTimer(TIMER_LCD_REFRESH, AUTO_LCD_REFRESH_MS);

    refresh_current_auto_lcd();
}

void fsm_automatic_run(void) {
    /* Nút 1: Chuyển sang chế độ bằng tay (MANUAL) */
    if (button_pressed(0)) {
        mode_switch(MODE_MANUAL);
        return;
    }

    /* Nút 2: Chuyển nhanh sang chế độ chỉnh thời gian (TUNING) */
    if (button_pressed(1)) {
        mode_switch(MODE_TUNING);
        return;
    }

    /* Một timer 1s duy nhất đồng bộ cả đếm ngược lẫn chuyển pha */
    if (isTimerExpired(TIMER_AUTO_FSM)) {
        setTimer(TIMER_AUTO_FSM, 1000);
        if (countdown_line1 > 0) countdown_line1--;
        if (countdown_line2 > 0) countdown_line2--;

        switch (current_auto_state) {
            case AUTO_INIT:
                if (countdown_line1 == 0) {
                    enter_auto_red1_green2();
                }
                break;

            case AUTO_RED1_GREEN2:
                if (countdown_line2 == 0) {
                    current_auto_state = AUTO_RED1_YELLOW2;
                    traffic_set(TRAFFIC_LINE_1, RED);
                    traffic_set(TRAFFIC_LINE_2, YELLOW);
                    countdown_line1 = time_yellow;
                    countdown_line2 = time_yellow;
                }
                break;

            case AUTO_RED1_YELLOW2:
                if (countdown_line2 == 0) {
                    current_auto_state = AUTO_GREEN1_RED2;
                    traffic_set(TRAFFIC_LINE_1, GREEN);
                    traffic_set(TRAFFIC_LINE_2, RED);
                    countdown_line1 = time_green;
                    countdown_line2 = time_red;
                }
                break;

            case AUTO_GREEN1_RED2:
                if (countdown_line1 == 0) {
                    current_auto_state = AUTO_YELLOW1_RED2;
                    traffic_set(TRAFFIC_LINE_1, YELLOW);
                    traffic_set(TRAFFIC_LINE_2, RED);
                    countdown_line1 = time_yellow;
                    countdown_line2 = time_yellow;
                }
                break;

            case AUTO_YELLOW1_RED2:
                if (countdown_line1 == 0) {
                    enter_auto_red1_green2();
                }
                break;

            default:
                fsm_automatic_init();
                return;
        }

        refresh_current_auto_lcd();
    }

    /* Làm tươi định kỳ thông số nhiệt độ/độ ẩm từ DHT20 */
    if (isTimerExpired(TIMER_LCD_REFRESH)) {
        setTimer(TIMER_LCD_REFRESH, AUTO_LCD_REFRESH_MS);
        refresh_current_auto_lcd();
    }
}
