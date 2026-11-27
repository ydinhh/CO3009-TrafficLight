#include "software_timer.h"

static uint64_t deadline[TIMER_NUM];
static bool active[TIMER_NUM];
static bool expired[TIMER_NUM];

void software_timer_init(void)
{
    for (uint8_t i = 0; i < TIMER_NUM; ++i) {
        active[i] = false;
        expired[i] = false;
    }
}

void setTimer(uint8_t index, uint32_t duration_ms)
{
    if (index >= TIMER_NUM) {
        return;
    }

    /* The FSM uses zero to cancel the timer and clear a pending timeout. */
    expired[index] = false;
    active[index] = duration_ms != 0U;
    if (active[index]) {
        uint64_t ticks = ((uint64_t)duration_ms + TIMER_TICK_MS - 1U) / TIMER_TICK_MS;
        deadline[index] = SCH_Now() + ticks;
    }
}

bool isTimerExpired(uint8_t index)
{
    if (index >= TIMER_NUM) {
        return false;
    }

    bool was_expired = expired[index];
    expired[index] = false;
    return was_expired;
}

void timerRun(void)
{
    uint64_t now = SCH_Now();
    for (uint8_t i = 0; i < TIMER_NUM; ++i) {
        if (active[i] && now >= deadline[i]) {
            active[i] = false;
            expired[i] = true;
        }
    }
}
