#include "scheduler.h"
#include "main.h"

#include <stddef.h>
#include <string.h>

typedef struct Task {
    void (*run)(void);
    uint64_t delay;
    uint32_t period;
    uint32_t id;
    struct Task *next;
} Task;

static Task tasks[SCH_MAX_TASKS];
static Task *head;
static uint32_t last_id;
static uint64_t base_tick;
static volatile uint64_t ticks;

uint64_t SCH_Now(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    uint64_t now = ticks;
    __set_PRIMASK(primask);
    return now;
}

void SCH_Init(void)
{
    /* Call before starting TIM2. */
    memset(tasks, 0, sizeof tasks);
    head = NULL;
    last_id = 0U;
    base_tick = 0U;
    ticks = 0U;
}

void SCH_Update(void)
{
    ++ticks;
}

/* Head delay is measured from base_tick. Other delays are measured
 * from the previous task's deadline. Equal deadlines retain FIFO order.
 */
static void insert_task(Task *task, uint64_t deadline)
{
    uint64_t delay = deadline - base_tick;
    Task **link = &head;
    while (*link != NULL && delay >= (*link)->delay) {
        delay -= (*link)->delay;
        link = &(*link)->next;
    }

    task->delay = delay;
    task->next = *link;
    if (*link != NULL) {
        (*link)->delay -= delay;
    }
    *link = task;
}

static Task **find_task(uint32_t id)
{
    Task **link = &head;
    while (*link != NULL && (*link)->id != id) {
        link = &(*link)->next;
    }
    return link;
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD)
{
    if (pFunc == NULL) {
        return SCH_INVALID_TASK_ID;
    }

    for (size_t i = 0; i < SCH_MAX_TASKS; ++i) {
        Task *task = &tasks[i];
        if (task->id == SCH_INVALID_TASK_ID) {
            do {
                ++last_id;
            } while (last_id == SCH_INVALID_TASK_ID || *find_task(last_id) != NULL);

            task->id = last_id;
            task->run = pFunc;
            task->period = PERIOD;
            insert_task(task, SCH_Now() + DELAY);
            return task->id;
        }
    }
    return SCH_INVALID_TASK_ID;
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
    Task **link = find_task(taskID);
    Task *task = *link;
    if (task == NULL) {
        return 0U;
    }

    *link = task->next;
    if (*link != NULL) {
        (*link)->delay += task->delay;
    }
    task->id = SCH_INVALID_TASK_ID;
    return 1U;
}

void SCH_Dispatch_Tasks(void)
{
    /* One snapshot bounds a dispatch pass even if a callback is slow.
     * A callback that enqueues immediate tasks runs under the same budget.
     */
    uint64_t now = SCH_Now();
    for (size_t i = 0; i < SCH_MAX_TASKS && head != NULL; ++i) {
        Task *task = head;
        uint64_t due = base_tick + task->delay;
        if (due > now) {
            break;
        }

        void (*run)(void) = task->run;
        head = task->next;
        base_tick = due;
        if (task->period == 0U) {
            task->id = SCH_INVALID_TASK_ID;
        } else {
            uint64_t remaining = task->period - (now - due) % task->period;
            insert_task(task, now + remaining);
        }
        run();
    }
}
