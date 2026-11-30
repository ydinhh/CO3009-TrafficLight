
#include "traffic_light.h"

/* Both signals of each module are on GPIOB. Change them in one write
 * to avoid showing a third color while moving between two encodings. */
static void traffic_write(Traffic_Line line, uint8_t signal_a, uint8_t signal_b)
{
    uint32_t pin_a = line == TRAFFIC_LINE_1 ? TL1_A_Pin : TL2_A_Pin;
    uint32_t pin_b = line == TRAFFIC_LINE_1 ? TL1_B_Pin : TL2_B_Pin;
    uint32_t set = (signal_a ? pin_a : 0U) | (signal_b ? pin_b : 0U);
    uint32_t reset = (pin_a | pin_b) & ~set;
    GPIOB->BSRR = set | (reset << 16U);
}

// Đặt trạng thái đèn
void traffic_set(Traffic_Line line, Traffic_State state){
    if (line != TRAFFIC_LINE_1 && line != TRAFFIC_LINE_2) {
        return;
    }

    uint8_t signal_a;
    uint8_t signal_b;

    switch (state){
        case RED:
            signal_a = RED_A;
            signal_b = RED_B;
            break;

        case GREEN:
            signal_a = GREEN_A;
            signal_b = GREEN_B;
            break;

        case YELLOW:
            signal_a = YELLOW_A;
            signal_b = YELLOW_B;
            break;

        case OFF:
            signal_a = OFF_A;
            signal_b = OFF_B;
            break;

        default: return;
    }
    traffic_write(line, signal_a, signal_b);
}

// Khởi tạo
void traffic_init(void){
    traffic_all_red();
}

// 2 tuyến đều đỏ
void traffic_all_red(void){
    traffic_set(TRAFFIC_LINE_1, RED);
    traffic_set(TRAFFIC_LINE_2, RED);
}

// 2 tuyến đều vàng
void traffic_all_yellow(void){
    traffic_set(TRAFFIC_LINE_1, YELLOW);
    traffic_set(TRAFFIC_LINE_2, YELLOW);
}

// 2 tuyến đều xanh
void traffic_all_green(void){
    traffic_set(TRAFFIC_LINE_1, GREEN);
    traffic_set(TRAFFIC_LINE_2, GREEN);
}

// tắt 2 tuyến đèn
void traffic_all_off(void){
    traffic_set(TRAFFIC_LINE_1, OFF);
    traffic_set(TRAFFIC_LINE_2, OFF);
}


