#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

#define BUTTONS_NUM 4

void button_reading(void);
void button_init(void);
bool button_pressed(uint8_t index);
bool button_pressing(uint8_t index);

#endif /* INC_BUTTON_H_ */
