#include "fsm_tuning.h"
#include <stdio.h>

#define TUNING_BLINK_MS 250U
#define ERROR_DISPLAY_MS 2000U
#define SAVED_DISPLAY_MS 1500U
#define MIN_TIME_SECONDS 1U
#define MAX_TIME_SECONDS 99U

static bool preview_on;

static void show_times(uint8_t red, uint8_t green, uint8_t yellow)
{
    char line[17];
    snprintf(line, sizeof line, "R:%02u G:%02u Y:%02u",
             (unsigned)red, (unsigned)green, (unsigned)yellow);
    LCD_SetLine(1, line);
}

static void show_selection(const char *color, uint8_t seconds)
{
    char line[17];
    snprintf(line, sizeof line, "TUNE %-6s %02us", color, (unsigned)seconds);
    LCD_SetLine(0, line);
    show_times(temp_red, temp_green, temp_yellow);
}

static void update_preview(void)
{
    if (current_tuning_state == TUNE_GREEN) {
        traffic_set(TRAFFIC_LINE_2, RED);
        traffic_set(TRAFFIC_LINE_1, preview_on ? GREEN : OFF);
    } else if (!preview_on) {
        traffic_all_off();
    } else if (current_tuning_state == TUNE_RED) {
        traffic_all_red();
    } else {
        traffic_all_yellow();
    }
}

static void select_color(Tuning_State state)
{
    current_tuning_state = state;
    preview_on = true;
    update_preview();
    setTimer(TIMER_BLINK, TUNING_BLINK_MS);
}

static void save_times(void)
{
    traffic_all_red();
    setTimer(TIMER_BLINK, 0);
    if (!validate_tuning_times(temp_red, temp_green, temp_yellow)) {
        current_tuning_state = TUNE_ERROR;
        LCD_SetLine(0, "ERR: R != G + Y!");
        show_times(temp_red, temp_green, temp_yellow);
        setTimer(TIMER_TUNING_MSG, ERROR_DISPLAY_MS);
        return;
    }

    time_red = temp_red;
    time_green = temp_green;
    time_yellow = temp_yellow;
    current_tuning_state = TUNE_SAVED;
    LCD_SetLine(0, "CONFIG SAVED OK!");
    show_times(time_red, time_green, time_yellow);
    setTimer(TIMER_TUNING_MSG, SAVED_DISPLAY_MS);
}

void fsm_tuning_init(void)
{
    temp_red = time_red;
    temp_green = time_green;
    temp_yellow = time_yellow;
    select_color(TUNE_RED);
    show_selection("RED", temp_red);
}

void fsm_tuning_run(void)
{
    if (current_tuning_state == TUNE_ERROR) {
        if (isTimerExpired(TIMER_TUNING_MSG)) {
            select_color(TUNE_RED);
            show_selection("RED", temp_red);
        }
        return;
    }

    if (current_tuning_state == TUNE_SAVED) {
        if (isTimerExpired(TIMER_TUNING_MSG)) {
            mode_switch(MODE_AUTO);
        }
        return;
    }

    if (button_pressed(0)) {
        save_times();
        return;
    }

    bool selection_changed = button_pressed(1);
    if (selection_changed) {
        switch (current_tuning_state) {
            case TUNE_RED: select_color(TUNE_YELLOW); break;
            case TUNE_YELLOW: select_color(TUNE_GREEN); break;
            default: select_color(TUNE_RED); break;
        }
    }

    if (isTimerExpired(TIMER_BLINK)) {
        preview_on = !preview_on;
        update_preview();
        setTimer(TIMER_BLINK, TUNING_BLINK_MS);
    }

    uint8_t *seconds;
    const char *color;
    switch (current_tuning_state) {
        case TUNE_RED: seconds = &temp_red; color = "RED"; break;
        case TUNE_YELLOW: seconds = &temp_yellow; color = "YELLOW"; break;
        case TUNE_GREEN: seconds = &temp_green; color = "GREEN"; break;
        default: fsm_tuning_init(); return;
    }

    uint8_t previous_seconds = *seconds;
    if (button_pressed(2) && *seconds < MAX_TIME_SECONDS) {
        ++*seconds;
    } else if (button_pressed(3) && *seconds > MIN_TIME_SECONDS) {
        --*seconds;
    }
    if (selection_changed || *seconds != previous_seconds) {
        show_selection(color, *seconds);
    }
}
