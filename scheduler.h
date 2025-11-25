#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

/**
 * @brief Maximum number of tasks that can be registered with the scheduler
 * Can be overridden at compile time by defining before including this header
 */
#ifndef MAX_TASKS
#define MAX_TASKS 10
#endif

/**
 * @brief Task state enumeration
 */
typedef enum {
    TASK_STATE_READY,   /**< Task is ready to execute when interval expires */
    TASK_STATE_PAUSED   /**< Task is paused and will not execute */
} TaskState_t;

/**
 * @brief Function pointer type for time source functions
 * @return Current time in milliseconds
 */
typedef uint32_t (*TickFunction_t)(void);

/**
 * @brief Task structure containing all task metadata
 */
typedef struct {
    void (*task_function)(void);  /**< Function pointer to task code */
    uint32_t interval_ms;          /**< Execution interval in milliseconds */
    uint32_t last_run_ms;          /**< Timestamp of last execution */
    TaskState_t state;             /**< Current task state */
} Task_t;

/**
 * @brief Initialize the scheduler with a time source function
 * @param get_tick_ms Function pointer returning current time in milliseconds
 */
void Scheduler_Init(TickFunction_t get_tick_ms);

/**
 * @brief Add a new task to the scheduler
 * @param task_function Pointer to the function to execute
 * @param interval_ms Execution interval in milliseconds
 * @return Task index on success, -1 if task list is full or function pointer is NULL
 */
int8_t Scheduler_AddTask(void (*task_function)(void), uint32_t interval_ms);

/**
 * @brief Pause a task (prevent execution)
 * @param task_id Index of the task to pause
 * @return 0 on success, -1 if task_id is invalid
 */
int8_t Scheduler_PauseTask(int8_t task_id);

/**
 * @brief Resume a paused task
 * @param task_id Index of the task to resume
 * @return 0 on success, -1 if task_id is invalid
 */
int8_t Scheduler_ResumeTask(int8_t task_id);

/**
 * @brief Update scheduler and execute ready tasks
 * Must be called repeatedly in the main loop
 */
void Scheduler_Update(void);

#endif /* SCHEDULER_H */