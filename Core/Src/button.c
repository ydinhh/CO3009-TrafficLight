#include "button.h"

static GPIO_PinState debounce1[BUTTONS_NUM];
static GPIO_PinState debounce2[BUTTONS_NUM];
static GPIO_PinState Buffer[BUTTONS_NUM];
static GPIO_PinState preBuffer[BUTTONS_NUM];

static uint8_t pressed = UINT8_MAX;

// Đọc trạng thái thực tế của từng nút
static GPIO_PinState read_raw_button(uint8_t index){
    switch(index){
        case 0: return HAL_GPIO_ReadPin(BTN_1_GPIO_Port, BTN_1_Pin);
        case 1: return HAL_GPIO_ReadPin(BTN_2_GPIO_Port, BTN_2_Pin);
        case 2: return HAL_GPIO_ReadPin(BTN_3_GPIO_Port, BTN_3_Pin);
        case 3: return HAL_GPIO_ReadPin(BTN_4_GPIO_Port, BTN_4_Pin);
        default: return GPIO_PIN_SET;
    }
}

// Cập nhật trạng thái nút và chống dội phím
void button_reading(void){
	pressed = UINT8_MAX;
	for(uint8_t i = 0; i < BUTTONS_NUM; i ++){
		debounce2[i] = debounce1[i];
		debounce1[i] = read_raw_button(i);
		if(debounce1[i] == debounce2[i]) Buffer[i] = debounce1[i];

		// Cập nhật pressed nút vừa được nhấn
		if (pressed == UINT8_MAX && preBuffer[i] == GPIO_PIN_SET &&
				Buffer[i] == GPIO_PIN_RESET) pressed = i;
		preBuffer[i] = Buffer[i];
	}
}

// Khởi tạo trạng thái ban đầu
void button_init(void){
	pressed = UINT8_MAX;
    for (uint8_t i = 0; i < BUTTONS_NUM; i++) {
        Buffer[i] = GPIO_PIN_SET;
        preBuffer[i] = GPIO_PIN_SET;
        debounce1[i] = GPIO_PIN_SET;
        debounce2[i] = GPIO_PIN_SET;
    }
}

// Trả về true nếu nút vừa được nhấn
bool button_pressed(uint8_t index){
	if(index >= BUTTONS_NUM) return false;
	return pressed == index;
}

// Trả về true nếu nút đang được nhấn
bool button_pressing(uint8_t index){
	if(index >= BUTTONS_NUM) return false;
	return Buffer[index] == GPIO_PIN_RESET;
}
