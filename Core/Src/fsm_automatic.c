#include "fsm_automatic.h"
#include <stdio.h>

static void update_auto_lcd(char color1, char color2) {
    char line_buf[17];

    LCD_SetCursor(0, 0);
    snprintf(line_buf, sizeof(line_buf), "AUTO L1:%c%02d L2:%c%02d",
             color1, countdown_line1, color2, countdown_line2);
    LCD_Print(line_buf);

    LCD_SetCursor(1, 0);
    if (env_data_valid) {
        snprintf(line_buf, sizeof(line_buf), "T:%02.0fC H:%02.0f%% B1:M",
                 env_temperature, env_humidity);
    } else {
        snprintf(line_buf, sizeof(line_buf), "L1:%02ds L2:%02ds B1:M",
                 countdown_line1, countdown_line2);
    }
    LCD_Print(line_buf);
}

void fsm_automatic_init(void) {
    current_auto_state = AUTO_RED1_GREEN2;
    traffic_set(TRAFFIC_LINE_1, RED);
    traffic_set(TRAFFIC_LINE_2, GREEN);

    countdown_line1 = time_red;
    countdown_line2 = time_green;

    setTimer(TIMER_AUTO_FSM, (uint32_t)time_green * 1000);
    setTimer(TIMER_COUNTDOWN, 1000);
    setTimer(TIMER_LCD_REFRESH, 200);

    update_auto_lcd('R', 'G');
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

    /* Đếm ngược 1 giây cho đồng hồ */
    if (isTimerExpired(TIMER_COUNTDOWN)) {
        setTimer(TIMER_COUNTDOWN, 1000);
        if (countdown_line1 > 0) countdown_line1--;
        if (countdown_line2 > 0) countdown_line2--;
    }

    /* Xử lý chuyển trạng thái luân phiên 2 tuyến */
    switch (current_auto_state) {
        case AUTO_RED1_GREEN2:
            if (isTimerExpired(TIMER_AUTO_FSM)) {
                current_auto_state = AUTO_RED1_YELLOW2;
                traffic_set(TRAFFIC_LINE_1, RED);
                traffic_set(TRAFFIC_LINE_2, YELLOW);
                countdown_line2 = time_yellow;
                setTimer(TIMER_AUTO_FSM, (uint32_t)time_yellow * 1000);
            }
            if (isTimerExpired(TIMER_LCD_REFRESH)) {
                setTimer(TIMER_LCD_REFRESH, 200);
                update_auto_lcd('R', 'G');
            }
            break;

        case AUTO_RED1_YELLOW2:
            if (isTimerExpired(TIMER_AUTO_FSM)) {
                current_auto_state = AUTO_GREEN1_RED2;
                traffic_set(TRAFFIC_LINE_1, GREEN);
                traffic_set(TRAFFIC_LINE_2, RED);
                countdown_line1 = time_green;
                countdown_line2 = time_red;
                setTimer(TIMER_AUTO_FSM, (uint32_t)time_green * 1000);
            }
            if (isTimerExpired(TIMER_LCD_REFRESH)) {
                setTimer(TIMER_LCD_REFRESH, 200);
                update_auto_lcd('R', 'Y');
            }
            break;

        case AUTO_GREEN1_RED2:
            if (isTimerExpired(TIMER_AUTO_FSM)) {
                current_auto_state = AUTO_YELLOW1_RED2;
                traffic_set(TRAFFIC_LINE_1, YELLOW);
                traffic_set(TRAFFIC_LINE_2, RED);
                countdown_line1 = time_yellow;
                setTimer(TIMER_AUTO_FSM, (uint32_t)time_yellow * 1000);
            }
            if (isTimerExpired(TIMER_LCD_REFRESH)) {
                setTimer(TIMER_LCD_REFRESH, 200);
                update_auto_lcd('G', 'R');
            }
            break;

        case AUTO_YELLOW1_RED2:
            if (isTimerExpired(TIMER_AUTO_FSM)) {
                current_auto_state = AUTO_RED1_GREEN2;
                traffic_set(TRAFFIC_LINE_1, RED);
                traffic_set(TRAFFIC_LINE_2, GREEN);
                countdown_line1 = time_red;
                countdown_line2 = time_green;
                setTimer(TIMER_AUTO_FSM, (uint32_t)time_green * 1000);
            }
            if (isTimerExpired(TIMER_LCD_REFRESH)) {
                setTimer(TIMER_LCD_REFRESH, 200);
                update_auto_lcd('Y', 'R');
            }
            break;

        default:
            fsm_automatic_init();
            break;
    }
}
