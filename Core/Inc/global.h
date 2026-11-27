#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>
#include <stdbool.h>
#include "traffic_light.h"
#include "button.h"
#include "lcd.h"
#include "dht20.h"
#include "software_timer.h"

/* Các chế độ hoạt động chính của hệ thống */
typedef enum {
    MODE_AUTO = 0,
    MODE_MANUAL,
    MODE_TUNING
} System_Mode;

/* Trạng thái FSM Tự động */
typedef enum {
    AUTO_INIT = 0,
    AUTO_RED1_GREEN2,
    AUTO_RED1_YELLOW2,
    AUTO_GREEN1_RED2,
    AUTO_YELLOW1_RED2
} Auto_State;

/* Trạng thái FSM Bằng tay */
typedef enum {
    MAN_INIT = 0,
    MAN_RED1_GREEN2,
    MAN_YELLOW2_TO_GREEN1,  // Chuyển tiếp an toàn: Tuyến 2 Vàng trước khi Tuyến 1 Xanh
    MAN_GREEN1_RED2,
    MAN_YELLOW1_TO_GREEN2,  // Chuyển tiếp an toàn: Tuyến 1 Vàng trước khi Tuyến 2 Xanh
    MAN_HAZARD,            // Cảnh báo: Cả 2 tuyến chớp Vàng
    MAN_ALL_RED            // Dừng khẩn cấp: Cả 2 tuyến Đỏ
} Manual_State;

/* Trạng thái FSM Chỉnh thời gian */
typedef enum {
    TUNE_INIT = 0,
    TUNE_RED,
    TUNE_GREEN,
    TUNE_YELLOW,
    TUNE_ERROR,
    TUNE_SAVED
} Tuning_State;

/* Khai báo biến toàn cục */
extern System_Mode current_mode;
extern System_Mode previous_mode;
extern Auto_State current_auto_state;
extern Manual_State current_manual_state;
extern Tuning_State current_tuning_state;

/* Thời gian đèn (đơn vị: giây) */
extern uint8_t time_red;
extern uint8_t time_green;
extern uint8_t time_yellow;

/* Giá trị tạm thời khi điều chỉnh */
extern uint8_t temp_red;
extern uint8_t temp_green;
extern uint8_t temp_yellow;

/* Đếm ngược hiển thị thời gian còn lại (giây) */
extern uint8_t countdown_line1;
extern uint8_t countdown_line2;

/* Thông số môi trường từ DHT20 */
extern float env_temperature;
extern float env_humidity;
extern bool env_data_valid;

/* Prototype các hàm quản lý chế độ và an toàn */
void global_init(void);
void mode_switch(System_Mode new_mode);
bool validate_tuning_times(uint8_t r, uint8_t g, uint8_t y);
void fsm_traffic_run(void);

#endif /* INC_GLOBAL_H_ */
