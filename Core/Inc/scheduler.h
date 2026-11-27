#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#define SCH_TICK_MS 10U
#define SCH_MAX_TASKS 16U
#define SCH_INVALID_TASK_ID 0U

/* Except SCH_Update, call the API from main context only.
 * DELAY and PERIOD are in ticks. PERIOD = 0 means one-shot.
 * A delete returns 1 on success and 0 if the ID is absent.
 */
void SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
uint8_t SCH_Delete_Task(uint32_t taskID);
void SCH_Update(void);
void SCH_Dispatch_Tasks(void);
uint64_t SCH_Now(void);

#endif
