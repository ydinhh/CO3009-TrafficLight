#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include "main.h"
#include <stdint.h>

// Bảng mã GPIO cần xác nhận lại sau khi test board
#define RED_A       0
#define RED_B       0

#define GREEN_A     0
#define GREEN_B     0

#define YELLOW_A    0
#define YELLOW_B    0

#define OFF_A       0
#define OFF_B       0

typedef enum
{
    RED,
    GREEN,
    YELLOW,
    OFF
} Traffic_State;

typedef enum
{
    TRAFFIC_LINE_1 = 1,
    TRAFFIC_LINE_2 = 2
} Traffic_Line;

void traffic_init(void);
void traffic_set(Traffic_Line line, Traffic_State state);
void traffic_all_red(void);
void traffic_all_yellow(void);
void traffic_all_green(void);
void traffic_all_off(void);

#endif /* INC_TRAFFIC_LIGHT_H_ */
