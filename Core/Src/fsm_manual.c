#include "fsm_manual.h"
#include <stdio.h>

#define MANUAL_SAFETY_YELLOW_MS   2000  // Thời gian vàng an toàn trước khi đổi luồng
#define MANUAL_BLINK_PERIOD_MS    500   // Chu kỳ chớp đèn vàng cảnh báo

static uint8_t blink_state = 0;

static void update_manual_lcd(const char *status_str) {
    LCD_SetCursor(0, 0);
    LCD_Print("MODE: MANUAL    ");
    LCD_SetCursor(1, 0);
    LCD_Print((char *)status_str);
}

void fsm_manual_init(void) {
    /* Mặc định khi vào chế độ bằng tay: Tuyến 1 Đỏ, Tuyến 2 Xanh (hoặc trạng thái an toàn) */
    current_manual_state = MAN_RED1_GREEN2;
    traffic_set(TRAFFIC_LINE_1, RED);
    traffic_set(TRAFFIC_LINE_2, GREEN);

    blink_state = 0;
    setTimer(TIMER_BLINK, MANUAL_BLINK_PERIOD_MS);
    update_manual_lcd("L1:RED   L2:GRN ");
}

void fsm_manual_run(void) {
    /* Nút 1: Chuyển sang chế độ chỉnh thời gian (TUNING) */
    if (button_pressed(0)) {
        mode_switch(MODE_TUNING);
        return;
    }

    switch (current_manual_state) {
        case MAN_RED1_GREEN2:
            /* Nút 2: Yêu cầu chuyển quyền ưu tiên sang Tuyến 1 */
            if (button_pressed(1)) {
                /* KÍCH HOẠT PHA CHUYỂN TIẾP AN TOÀN: Tuyến 2 phải chuyển VÀNG trước */
                current_manual_state = MAN_YELLOW2_TO_GREEN1;
                traffic_set(TRAFFIC_LINE_1, RED);
                traffic_set(TRAFFIC_LINE_2, YELLOW);
                setTimer(TIMER_MANUAL_TRANS, MANUAL_SAFETY_YELLOW_MS);
                update_manual_lcd("TRANSITION: L2->Y");
            }
            /* Nút 3: Bật chớp vàng cảnh báo */
            else if (button_pressed(2)) {
                current_manual_state = MAN_HAZARD;
                blink_state = 1;
                traffic_all_yellow();
                setTimer(TIMER_BLINK, MANUAL_BLINK_PERIOD_MS);
                update_manual_lcd("HAZARD BLINK    ");
            }
            /* Nút 4: Dừng khẩn cấp (Toàn bộ Đỏ) */
            else if (button_pressed(3)) {
                current_manual_state = MAN_ALL_RED;
                traffic_all_red();
                update_manual_lcd("ALL RED (STOP)  ");
            }
            break;

        case MAN_YELLOW2_TO_GREEN1:
            /* Đợi hết thời gian Vàng an toàn của Tuyến 2 rồi mới cho Tuyến 1 Xanh */
            if (isTimerExpired(TIMER_MANUAL_TRANS)) {
                current_manual_state = MAN_GREEN1_RED2;
                traffic_set(TRAFFIC_LINE_1, GREEN);
                traffic_set(TRAFFIC_LINE_2, RED);
                update_manual_lcd("L1:GRN   L2:RED ");
            }
            break;

        case MAN_GREEN1_RED2:
            /* Nút 2: Yêu cầu chuyển quyền ưu tiên sang Tuyến 2 */
            if (button_pressed(1)) {
                /* KÍCH HOẠT PHA CHUYỂN TIẾP AN TOÀN: Tuyến 1 phải chuyển VÀNG trước */
                current_manual_state = MAN_YELLOW1_TO_GREEN2;
                traffic_set(TRAFFIC_LINE_1, YELLOW);
                traffic_set(TRAFFIC_LINE_2, RED);
                setTimer(TIMER_MANUAL_TRANS, MANUAL_SAFETY_YELLOW_MS);
                update_manual_lcd("TRANSITION: L1->Y");
            }
            else if (button_pressed(2)) {
                current_manual_state = MAN_HAZARD;
                blink_state = 1;
                traffic_all_yellow();
                setTimer(TIMER_BLINK, MANUAL_BLINK_PERIOD_MS);
                update_manual_lcd("HAZARD BLINK    ");
            }
            else if (button_pressed(3)) {
                current_manual_state = MAN_ALL_RED;
                traffic_all_red();
                update_manual_lcd("ALL RED (STOP)  ");
            }
            break;

        case MAN_YELLOW1_TO_GREEN2:
            /* Đợi hết thời gian Vàng an toàn của Tuyến 1 rồi mới cho Tuyến 2 Xanh */
            if (isTimerExpired(TIMER_MANUAL_TRANS)) {
                current_manual_state = MAN_RED1_GREEN2;
                traffic_set(TRAFFIC_LINE_1, RED);
                traffic_set(TRAFFIC_LINE_2, GREEN);
                update_manual_lcd("L1:RED   L2:GRN ");
            }
            break;

        case MAN_HAZARD:
            /* Nhấp nháy đèn Vàng ở cả 2 tuyến */
            if (isTimerExpired(TIMER_BLINK)) {
                setTimer(TIMER_BLINK, MANUAL_BLINK_PERIOD_MS);
                blink_state = !blink_state;
                if (blink_state) {
                    traffic_all_yellow();
                } else {
                    traffic_all_off();
                }
            }
            /* Nút 2: Thoát khỏi chế độ cảnh báo, về luồng bình thường */
            if (button_pressed(1)) {
                current_manual_state = MAN_RED1_GREEN2;
                traffic_set(TRAFFIC_LINE_1, RED);
                traffic_set(TRAFFIC_LINE_2, GREEN);
                update_manual_lcd("L1:RED   L2:GRN ");
            } else if (button_pressed(3)) {
                current_manual_state = MAN_ALL_RED;
                traffic_all_red();
                update_manual_lcd("ALL RED (STOP)  ");
            }
            break;

        case MAN_ALL_RED:
            /* Giữ cả 2 tuyến cùng Đỏ */
            traffic_all_red();
            /* Nút 2: Thoát dừng khẩn cấp */
            if (button_pressed(1)) {
                current_manual_state = MAN_RED1_GREEN2;
                traffic_set(TRAFFIC_LINE_1, RED);
                traffic_set(TRAFFIC_LINE_2, GREEN);
                update_manual_lcd("L1:RED   L2:GRN ");
            } else if (button_pressed(2)) {
                current_manual_state = MAN_HAZARD;
                blink_state = 1;
                traffic_all_yellow();
                setTimer(TIMER_BLINK, MANUAL_BLINK_PERIOD_MS);
                update_manual_lcd("HAZARD BLINK    ");
            }
            break;

        default:
            fsm_manual_init();
            break;
    }
}
