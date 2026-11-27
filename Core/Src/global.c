#include "global.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"

/* Khởi tạo giá trị mặc định cho biến toàn cục */
System_Mode current_mode = MODE_AUTO;
System_Mode previous_mode = MODE_AUTO;
Auto_State current_auto_state = AUTO_INIT;
Manual_State current_manual_state = MAN_INIT;
Tuning_State current_tuning_state = TUNE_INIT;

/* Mặc định: Đỏ = 5s, Xanh = 3s, Vàng = 2s (Thỏa mãn 5 = 3 + 2) */
uint8_t time_red = 5;
uint8_t time_green = 3;
uint8_t time_yellow = 2;

uint8_t temp_red = 5;
uint8_t temp_green = 3;
uint8_t temp_yellow = 2;

uint8_t countdown_line1 = 5;
uint8_t countdown_line2 = 3;

float env_temperature = 0.0f;
float env_humidity = 0.0f;
bool env_data_valid = false;

void global_init(void) {
    current_mode = MODE_AUTO;
    previous_mode = MODE_AUTO;
    current_auto_state = AUTO_INIT;
    current_manual_state = MAN_INIT;
    current_tuning_state = TUNE_INIT;

    time_red = 5;
    time_green = 3;
    time_yellow = 2;

    temp_red = time_red;
    temp_green = time_green;
    temp_yellow = time_yellow;

    countdown_line1 = time_red;
    countdown_line2 = time_green;

    fsm_automatic_init();
}

/**
 * @brief Kiểm tra ràng buộc hợp lệ: T_Đỏ = T_Xanh + T_Vàng và các giá trị > 0
 */
bool validate_tuning_times(uint8_t r, uint8_t g, uint8_t y) {
    if (r == 0 || g == 0 || y == 0) return false;
    if (r != (g + y)) return false;
    return true;
}

/**
 * @brief Chuyển đổi an toàn giữa các chế độ lớn (Safety Mode Switch)
 * Đảm bảo ngắt các timer cũ, làm sạch LCD và đưa hệ thống vào trạng thái an toàn
 */
void mode_switch(System_Mode new_mode) {
    if (current_mode == new_mode) return;

    setTimer(TIMER_AUTO_FSM, 0);
    setTimer(TIMER_COUNTDOWN, 0);
    setTimer(TIMER_BLINK, 0);
    setTimer(TIMER_LCD_REFRESH, 0);
    setTimer(TIMER_MANUAL_TRANS, 0);
    setTimer(TIMER_TUNING_MSG, 0);

    previous_mode = current_mode;
    current_mode = new_mode;
    LCD_Clear();

    switch (new_mode) {
        case MODE_AUTO:
            fsm_automatic_init();
            break;

        case MODE_MANUAL:
            fsm_manual_init();
            break;

        case MODE_TUNING:
            fsm_tuning_init();
            break;

        default:
            break;
    }
}

/**
 * @brief Điều phối máy trạng thái chính theo chu kỳ Task
 */
void fsm_traffic_run(void) {
    switch (current_mode) {
        case MODE_AUTO:
            fsm_automatic_run();
            break;

        case MODE_MANUAL:
            fsm_manual_run();
            break;

        case MODE_TUNING:
            fsm_tuning_run();
            break;

        default:
            mode_switch(MODE_AUTO);
            break;
    }
}
