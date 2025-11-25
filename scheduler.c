#include "scheduler.h"
#include <stddef.h>

/* Static data structures for scheduler state */
static Task_t task_list[MAX_TASKS];
static uint8_t task_count = 0;
static TickFunction_t get_current_tick = NULL;

/**
 * @brief Initialize the scheduler with a time source function
 * @param get_tick_ms Function pointer returning current time in milliseconds
 */
void Scheduler_Init(TickFunction_t get_tick_ms) {
    get_current_tick = get_tick_ms;
    task_count = 0;
}

/**
 * @brief Add a new task to the scheduler
 * @param task_function Pointer to the function to execute
 * @param interval_ms Execution interval in milliseconds
 * @return Task index on success, -1 if task list is full or function pointer is NULL
 */
int8_t Scheduler_AddTask(void (*task_function)(void), uint32_t interval_ms) {
    /* Validate function pointer is not NULL */
    if (task_function == NULL) {
        return -1;
    }
    
    /* Check if task list is full */
    if (task_count >= MAX_TASKS) {
        return -1;
    }
    
    /* Add task to task_list array */
    task_list[task_count].task_function = task_function;
    task_list[task_count].interval_ms = interval_ms;
    task_list[task_count].last_run_ms = 0;
    task_list[task_count].state = TASK_STATE_READY;
    
    /* Return task index and increment task_count */
    int8_t task_id = task_count;
    task_count++;
    
    return task_id;
}

/**
 * @brief Pause a task (prevent execution)
 * @param task_id Index of the task to pause
 * @return 0 on success, -1 if task_id is invalid
 */
int8_t Scheduler_PauseTask(int8_t task_id) {
    /* Validate task_id is within valid range */
    if (task_id < 0 || task_id >= task_count) {
        return -1;
    }
    
    /* Set task state to PAUSED */
    task_list[task_id].state = TASK_STATE_PAUSED;
    
    return 0;
}

/**
 * @brief Resume a paused task
 * @param task_id Index of the task to resume
 * @return 0 on success, -1 if task_id is invalid
 */
int8_t Scheduler_ResumeTask(int8_t task_id) {
    /* Validate task_id is within valid range */
    if (task_id < 0 || task_id >= task_count) {
        return -1;
    }
    
    /* Set task state to READY */
    task_list[task_id].state = TASK_STATE_READY;
    
    return 0;
}

/**
 * @brief Update scheduler and execute ready tasks
 * Must be called repeatedly in the main loop
 */
void Scheduler_Update(void) {
    /* Call get_current_tick function pointer to obtain current time */
    if (get_current_tick == NULL) {
        return;  /* Scheduler not initialized */
    }
    
    uint32_t current_time = get_current_tick();
    
    /* Iterate through all tasks in task_list (0 to task_count-1) */
    for (uint8_t i = 0; i < task_count; i++) {
        /* For each task, check if state is TASK_STATE_READY */
        if (task_list[i].state != TASK_STATE_READY) {
            continue;  /* Skip paused tasks */
        }
        
        /* Calculate elapsed time: current_time - task.last_run
         * This subtraction is overflow-safe due to unsigned arithmetic properties.
         * When the tick counter wraps from 0xFFFFFFFF to 0x00000000, the subtraction
         * still produces the correct elapsed time due to modular arithmetic in two's
         * complement representation.
         * 
         * Example: If last_run = 0xFFFFFFF0 (4294967280) and current = 0x00000010 (16),
         * then elapsed = 0x00000010 - 0xFFFFFFF0 = 0x00000020 (32 milliseconds).
         * This correctly represents that 32ms have elapsed across the overflow boundary.
         */
        uint32_t elapsed = current_time - task_list[i].last_run_ms;
        
        /* If elapsed >= task.interval, execute task function and update last_run */
        if (elapsed >= task_list[i].interval_ms) {
            /* Execute the task function */
            task_list[i].task_function();
            
            /* Update last_run to current_time */
            task_list[i].last_run_ms = current_time;
        }
    }
}