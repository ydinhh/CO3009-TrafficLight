#include "fsm_manual.h"
#include <stdio.h>

#define MANUAL_BLINK_PERIOD_MS  500   // Chu kỳ chớp đèn vàng cảnh báo

static uint8_t blink_state = 0;
static uint8_t manual_trans_sec = 0;

static void update_manual_lcd(const char *status_str) {
    LCD_SetCursor(0, 0);
    LCD_Print("MODE: MANUAL    ");
    LCD_SetCursor(1, 0);
    LCD_Print((char *)status_str);
}

static uint8_t get_safety_yellow_sec(void) {
    return (time_yellow > 0) ? time_yellow : 2;
}

static void update_manual_trans_lcd(void) {
    char line_buf[17];

    if (current_manual_state == MAN_YELLOW2_TO_GREEN1) {
        snprintf(line_buf, sizeof(line_buf), "L1:RED  L2:Y %02ds", manual_trans_sec);
    } else {
        snprintf(line_buf, sizeof(line_buf), "L1:Y %02ds  L2:RED", manual_trans_sec);
    }
    update_manual_lcd(line_buf);
}

static void enter_manual_red1_green2(void) {
    current_manual_state = MAN_RED1_GREEN2;
    traffic_set(TRAFFIC_LINE_1, RED);
    traffic_set(TRAFFIC_LINE_2, GREEN);
    update_manual_lcd("L1:RED   L2:GRN ");
}

static void enter_manual_green1_red2(void) {
    current_manual_state = MAN_GREEN1_RED2;
    traffic_set(TRAFFIC_LINE_1, GREEN);
    traffic_set(TRAFFIC_LINE_2, RED);
    update_manual_lcd("L1:GRN   L2:RED ");
}

static void enter_manual_yellow_trans(Manual_State trans_state, uint8_t sec) {
    current_manual_state = trans_state;
    manual_trans_sec = (sec > 0) ? sec : get_safety_yellow_sec();

    if (trans_state == MAN_YELLOW2_TO_GREEN1) {
        traffic_set(TRAFFIC_LINE_1, RED);
        traffic_set(TRAFFIC_LINE_2, YELLOW);
    } else {
        traffic_set(TRAFFIC_LINE_1, YELLOW);
        traffic_set(TRAFFIC_LINE_2, RED);
    }

    setTimer(TIMER_MANUAL_TRANS, 1000);
    update_manual_trans_lcd();
}

static void enter_manual_hazard(void) {
    current_manual_state = MAN_HAZARD;
    blink_state = 1;
    traffic_all_yellow();
    setTimer(TIMER_BLINK, MANUAL_BLINK_PERIOD_MS);
    update_manual_lcd("HAZARD BLINK    ");
}

static void enter_manual_all_red(void) {
    current_manual_state = MAN_ALL_RED;
    traffic_all_red();
    update_manual_lcd("ALL RED (STOP)  ");
}

void fsm_manual_init(void) {
    blink_state = 0;
    manual_trans_sec = 0;

    if (previous_mode == MODE_AUTO) {
        switch (current_auto_state) {
            case AUTO_GREEN1_RED2:
                enter_manual_green1_red2();
                break;

            case AUTO_YELLOW1_RED2:
                enter_manual_yellow_trans(MAN_YELLOW1_TO_GREEN2, countdown_line1);
                break;

            case AUTO_RED1_GREEN2:
                enter_manual_red1_green2();
                break;

            case AUTO_RED1_YELLOW2:
                enter_manual_yellow_trans(MAN_YELLOW2_TO_GREEN1, countdown_line2);
                break;

            case AUTO_INIT:
            default:
                enter_manual_all_red();
                break;
        }
    } else {
        enter_manual_all_red();
    }
}

void fsm_manual_run(void) {
    /* Nút 1: Chuyển sang chế độ chỉnh thời gian (TUNING) */
    if (button_pressed(0)) {
        mode_switch(MODE_TUNING);
        return;
    }

    switch (current_manual_state) {
        case MAN_RED1_GREEN2:
            if (button_pressed(1)) {
                enter_manual_yellow_trans(MAN_YELLOW2_TO_GREEN1, get_safety_yellow_sec());
            } else if (button_pressed(2)) {
                enter_manual_hazard();
            } else if (button_pressed(3)) {
                enter_manual_all_red();
            }
            break;

        case MAN_YELLOW2_TO_GREEN1:
            if (button_pressed(3)) {
                enter_manual_all_red();
            } else if (isTimerExpired(TIMER_MANUAL_TRANS)) {
                if (manual_trans_sec > 0) manual_trans_sec--;
                if (manual_trans_sec == 0) {
                    enter_manual_green1_red2();
                } else {
                    setTimer(TIMER_MANUAL_TRANS, 1000);
                    update_manual_trans_lcd();
                }
            }
            break;

        case MAN_GREEN1_RED2:
            if (button_pressed(1)) {
                enter_manual_yellow_trans(MAN_YELLOW1_TO_GREEN2, get_safety_yellow_sec());
            } else if (button_pressed(2)) {
                enter_manual_hazard();
            } else if (button_pressed(3)) {
                enter_manual_all_red();
            }
            break;

        case MAN_YELLOW1_TO_GREEN2:
            if (button_pressed(3)) {
                enter_manual_all_red();
            } else if (isTimerExpired(TIMER_MANUAL_TRANS)) {
                if (manual_trans_sec > 0) manual_trans_sec--;
                if (manual_trans_sec == 0) {
                    enter_manual_red1_green2();
                } else {
                    setTimer(TIMER_MANUAL_TRANS, 1000);
                    update_manual_trans_lcd();
                }
            }
            break;

        case MAN_HAZARD:
            if (isTimerExpired(TIMER_BLINK)) {
                setTimer(TIMER_BLINK, MANUAL_BLINK_PERIOD_MS);
                blink_state = !blink_state;
                if (blink_state) {
                    traffic_all_yellow();
                } else {
                    traffic_all_off();
                }
            }
            if (button_pressed(1)) {
                enter_manual_red1_green2();
            } else if (button_pressed(3)) {
                enter_manual_all_red();
            }
            break;

        case MAN_ALL_RED:
            if (button_pressed(1)) {
                enter_manual_red1_green2();
            } else if (button_pressed(2)) {
                enter_manual_hazard();
            }
            break;

        default:
            fsm_manual_init();
            break;
    }
}
