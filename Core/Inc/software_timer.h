#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>
#include <stdbool.h>
#include "scheduler.h"

#define TIMER_TICK_MS       SCH_TICK_MS   // Tick timer chu kỳ 10ms
#define TIMER_NUM           8    // Số lượng software timer hỗ trợ

// Định danh các timer dùng trong hệ thống
#define TIMER_AUTO_FSM      0    // Timer chuyển trạng thái FSM tự động
#define TIMER_COUNTDOWN     1    // Timer 1s đếm ngược hiển thị thời gian
#define TIMER_BLINK         2    // Timer nhấp nháy đèn (tuning mode / hazard)
#define TIMER_LCD_REFRESH   3    // Timer làm tươi màn hình LCD
#define TIMER_MANUAL_TRANS  4    // Timer chuyển tiếp an toàn chế độ bằng tay
#define TIMER_DHT20_READ    5    // Timer định kỳ đọc cảm biến DHT20 (2s)
#define TIMER_TUNING_MSG    6    // Timer giữ thông báo lỗi/lưu ở chế độ tuning

void software_timer_init(void);
void setTimer(uint8_t index, uint32_t duration_ms);
bool isTimerExpired(uint8_t index);
void timerRun(void);

#endif /* INC_SOFTWARE_TIMER_H_ */
