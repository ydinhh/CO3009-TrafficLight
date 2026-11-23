#include "software_timer.h"

static uint32_t timer_counter[TIMER_NUM] = {0};
static uint8_t  timer_flag[TIMER_NUM] = {0};

void software_timer_init(void) {
    for (uint8_t i = 0; i < TIMER_NUM; i++) {
        timer_counter[i] = 0;
        timer_flag[i] = 0;
    }
}

void setTimer(uint8_t index, uint32_t duration_ms) {
    if (index >= TIMER_NUM) return;
    timer_counter[index] = duration_ms / TIMER_TICK_MS;
    timer_flag[index] = 0;
}

bool isTimerExpired(uint8_t index) {
    if (index >= TIMER_NUM) return false;
    if (timer_flag[index] == 1) {
        timer_flag[index] = 0; // Tự động xóa cờ sau khi đọc
        return true;
    }
    return false;
}

// Hàm này được gọi định kỳ mỗi 10ms (từ ngắt TIM2 hoặc từ Scheduler)
void timerRun(void) {
    for (uint8_t i = 0; i < TIMER_NUM; i++) {
        if (timer_counter[i] > 0) {
            timer_counter[i]--;
            if (timer_counter[i] == 0) {
                timer_flag[i] = 1;
            }
        }
    }
}
