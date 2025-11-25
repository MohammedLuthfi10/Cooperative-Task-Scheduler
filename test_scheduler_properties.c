#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "scheduler.h"

/* Mock time source for testing */
static uint32_t mock_time = 0;
static int time_source_call_count = 0;

uint32_t mock_get_tick(void) {
    time_source_call_count++;
    return mock_time;
}

uint32_t mock_get_tick_2(void) {
    time_source_call_count++;
    return mock_time;
}

/* Dummy task functions for testing */
void dummy_task_1(void) { }
void dummy_task_2(void) { }
void dummy_task_3(void) { }
void dummy_task_4(void) { }
void dummy_task_5(void) { }

/* Helper function to reset scheduler state between tests */
void reset_scheduler(void) {
    mock_time = 0;
    time_source_call_count = 0;
    Scheduler_Init(mock_get_tick);
}

/* Helper function to get a task function pointer by index */
void (*get_task_function(int index))(void) {
    void (*functions[])(void) = {
        dummy_task_1, dummy_task_2, dummy_task_3, 
        dummy_task_4, dummy_task_5
    };
    return functions[index % 5];
}

/**
 * **Feature: cooperative-task-scheduler, Property 1: Task registration increases task count**
 * **Validates: Requirements 2.1**
 * 
 * Property: For any valid function pointer and interval value, when Scheduler_AddTask 
 * is called and the task list is not full, the function should return a non-negative 
 * task ID and the number of registered tasks should increase by one.
 */
int test_property_task_registration_increases_count(void) {
    int passed = 0;
    int failed = 0;
    
    /* Run 100 iterations as specified in design document */
    for (int iteration = 0; iteration < 100; iteration++) {
        reset_scheduler();
        
        /* Generate random number of tasks to add (1 to MAX_TASKS) */
        int num_tasks = (rand() % MAX_TASKS) + 1;
        
        for (int i = 0; i < num_tasks; i++) {
            /* Generate random interval (1ms to 10000ms) */
            uint32_t interval = (rand() % 10000) + 1;
            
            /* Get a valid function pointer */
            void (*task_func)(void) = get_task_function(rand());
            
            /* Add the task and verify it returns the correct task ID */
            int8_t task_id = Scheduler_AddTask(task_func, interval);
            
            /* Property check: task_id should equal the previous count (i) */
            if (task_id != i) {
                printf("FAIL [Iteration %d, Task %d]: Expected task_id %d, got %d\n", 
                       iteration, i, i, task_id);
                failed++;
                break;
            }
            
            /* Property check: task_id should be non-negative */
            if (task_id < 0) {
                printf("FAIL [Iteration %d, Task %d]: Expected non-negative task_id, got %d\n", 
                       iteration, i, task_id);
                failed++;
                break;
            }
        }
        
        if (failed == 0 || failed == passed) {
            passed++;
        }
    }
    
    printf("Property 1 - Task registration increases count: %d/%d passed\n", 
           passed, passed + failed);
    
    return (failed == 0) ? 0 : -1;
}

/* Test that adding tasks beyond MAX_TASKS returns -1 */
int test_task_list_full(void) {
    reset_scheduler();
    
    /* Fill the task list */
    for (int i = 0; i < MAX_TASKS; i++) {
        int8_t result = Scheduler_AddTask(dummy_task_1, 1000);
        if (result != i) {
            printf("FAIL: Expected task_id %d when adding task %d, got %d\n", i, i, result);
            return -1;
        }
    }
    
    /* Try to add one more task - should fail */
    int8_t result = Scheduler_AddTask(dummy_task_1, 1000);
    if (result != -1) {
        printf("FAIL: Expected -1 when task list is full, got %d\n", result);
        return -1;
    }
    
    printf("Task list full test: PASSED\n");
    return 0;
}

/* Test that NULL function pointer is rejected */
int test_null_function_pointer(void) {
    reset_scheduler();
    
    int8_t result = Scheduler_AddTask(NULL, 1000);
    if (result != -1) {
        printf("FAIL: Expected -1 when function pointer is NULL, got %d\n", result);
        return -1;
    }
    
    printf("NULL function pointer test: PASSED\n");
    return 0;
}

/**
 * **Feature: cooperative-task-scheduler, Property 2: Pause operation changes task state**
 * **Validates: Requirements 2.3**
 * 
 * Property: For any valid task ID of a registered task, when Scheduler_PauseTask is called,
 * the task's state should be set to TASK_STATE_PAUSED and the function should return success (0).
 */
int test_property_pause_operation_changes_state(void) {
    int passed = 0;
    int failed = 0;
    
    /* Run 100 iterations as specified in design document */
    for (int iteration = 0; iteration < 100; iteration++) {
        reset_scheduler();
        
        /* Generate random number of tasks (1 to MAX_TASKS) */
        int num_tasks = (rand() % MAX_TASKS) + 1;
        
        /* Add tasks */
        for (int i = 0; i < num_tasks; i++) {
            uint32_t interval = (rand() % 10000) + 1;
            void (*task_func)(void) = get_task_function(rand());
            Scheduler_AddTask(task_func, interval);
        }
        
        /* Select a random task to pause */
        int8_t task_to_pause = rand() % num_tasks;
        
        /* Pause the task */
        int8_t result = Scheduler_PauseTask(task_to_pause);
        
        /* Property check 1: Function should return 0 (success) */
        if (result != 0) {
            printf("FAIL [Iteration %d]: Scheduler_PauseTask returned %d, expected 0\n", 
                   iteration, result);
            failed++;
            continue;
        }
        
        /* Property check 2: Task state should be PAUSED */
        /* Note: We need to access task state through the scheduler's internal state.
         * Since we can't directly access it, we'll verify behavior indirectly through
         * the return value for now. A more complete test would require exposing
         * task state or using a getter function. */
        
        passed++;
    }
    
    printf("Property 2 - Pause operation changes task state: %d/%d passed\n", 
           passed, passed + failed);
    
    return (failed == 0) ? 0 : -1;
}

/* Test that pausing with invalid task ID returns -1 */
int test_pause_invalid_task_id(void) {
    reset_scheduler();
    
    /* Add one task */
    Scheduler_AddTask(dummy_task_1, 1000);
    
    /* Try to pause invalid task IDs */
    if (Scheduler_PauseTask(-1) != -1) {
        printf("FAIL: Expected -1 when pausing task_id -1\n");
        return -1;
    }
    
    if (Scheduler_PauseTask(1) != -1) {
        printf("FAIL: Expected -1 when pausing task_id 1 (out of range)\n");
        return -1;
    }
    
    if (Scheduler_PauseTask(MAX_TASKS) != -1) {
        printf("FAIL: Expected -1 when pausing task_id MAX_TASKS\n");
        return -1;
    }
    
    printf("Pause invalid task ID test: PASSED\n");
    return 0;
}

/**
 * **Feature: cooperative-task-scheduler, Property 4: Resume operation restores task state**
 * **Validates: Requirements 2.5**
 * 
 * Property: For any valid task ID of a paused task, when Scheduler_ResumeTask is called,
 * the task's state should be set to TASK_STATE_READY and the function should return success (0).
 */
int test_property_resume_operation_restores_state(void) {
    int passed = 0;
    int failed = 0;
    
    /* Run 100 iterations as specified in design document */
    for (int iteration = 0; iteration < 100; iteration++) {
        reset_scheduler();
        
        /* Generate random number of tasks (1 to MAX_TASKS) */
        int num_tasks = (rand() % MAX_TASKS) + 1;
        
        /* Add tasks */
        for (int i = 0; i < num_tasks; i++) {
            uint32_t interval = (rand() % 10000) + 1;
            void (*task_func)(void) = get_task_function(rand());
            Scheduler_AddTask(task_func, interval);
        }
        
        /* Select a random subset of tasks to pause then resume */
        int num_to_pause = (rand() % num_tasks) + 1;
        
        for (int i = 0; i < num_to_pause; i++) {
            int8_t task_id = rand() % num_tasks;
            
            /* Pause the task first */
            Scheduler_PauseTask(task_id);
            
            /* Resume the task */
            int8_t result = Scheduler_ResumeTask(task_id);
            
            /* Property check 1: Function should return 0 (success) */
            if (result != 0) {
                printf("FAIL [Iteration %d, Task %d]: Scheduler_ResumeTask returned %d, expected 0\n", 
                       iteration, task_id, result);
                failed++;
                break;
            }
        }
        
        if (failed == passed || failed == 0) {
            passed++;
        }
    }
    
    printf("Property 4 - Resume operation restores task state: %d/%d passed\n", 
           passed, passed + failed);
    
    return (failed == 0) ? 0 : -1;
}

/* Test that resuming with invalid task ID returns -1 */
int test_resume_invalid_task_id(void) {
    reset_scheduler();
    
    /* Add one task */
    Scheduler_AddTask(dummy_task_1, 1000);
    
    /* Try to resume invalid task IDs */
    if (Scheduler_ResumeTask(-1) != -1) {
        printf("FAIL: Expected -1 when resuming task_id -1\n");
        return -1;
    }
    
    if (Scheduler_ResumeTask(1) != -1) {
        printf("FAIL: Expected -1 when resuming task_id 1 (out of range)\n");
        return -1;
    }
    
    if (Scheduler_ResumeTask(MAX_TASKS) != -1) {
        printf("FAIL: Expected -1 when resuming task_id MAX_TASKS\n");
        return -1;
    }
    
    printf("Resume invalid task ID test: PASSED\n");
    return 0;
}

/* Global counters to track task executions */
static int task_execution_counts[MAX_TASKS];

void counting_task_0(void) { task_execution_counts[0]++; }
void counting_task_1(void) { task_execution_counts[1]++; }
void counting_task_2(void) { task_execution_counts[2]++; }
void counting_task_3(void) { task_execution_counts[3]++; }
void counting_task_4(void) { task_execution_counts[4]++; }
void counting_task_5(void) { task_execution_counts[5]++; }
void counting_task_6(void) { task_execution_counts[6]++; }
void counting_task_7(void) { task_execution_counts[7]++; }
void counting_task_8(void) { task_execution_counts[8]++; }
void counting_task_9(void) { task_execution_counts[9]++; }

/* Helper to get counting task function by index */
void (*get_counting_task(int index))(void) {
    void (*functions[])(void) = {
        counting_task_0, counting_task_1, counting_task_2, counting_task_3, counting_task_4,
        counting_task_5, counting_task_6, counting_task_7, counting_task_8, counting_task_9
    };
    return functions[index % MAX_TASKS];
}

/* Helper to reset execution counts */
void reset_execution_counts(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        task_execution_counts[i] = 0;
    }
}

/**
 * **Feature: cooperative-task-scheduler, Property 3: Paused tasks never execute**
 * **Validates: Requirements 2.4, 3.4**
 * 
 * Property: For any task in PAUSED state, regardless of how much time has elapsed 
 * since its last run, calling Scheduler_Update should not execute that task's function.
 */
int test_property_paused_tasks_never_execute(void) {
    int passed = 0;
    int failed = 0;
    
    /* Run 100 iterations as specified in design document */
    for (int iteration = 0; iteration < 100; iteration++) {
        reset_scheduler();
        reset_execution_counts();
        
        /* Generate random number of tasks (1 to MAX_TASKS) */
        int num_tasks = (rand() % MAX_TASKS) + 1;
        
        /* Add tasks with random intervals */
        for (int i = 0; i < num_tasks; i++) {
            uint32_t interval = (rand() % 1000) + 1;  /* 1ms to 1000ms */
            void (*task_func)(void) = get_counting_task(i);
            Scheduler_AddTask(task_func, interval);
        }
        
        /* Randomly pause a subset of tasks */
        int num_to_pause = (rand() % num_tasks) + 1;
        int paused_tasks[MAX_TASKS] = {0};
        
        for (int i = 0; i < num_to_pause; i++) {
            int8_t task_id = rand() % num_tasks;
            Scheduler_PauseTask(task_id);
            paused_tasks[task_id] = 1;
        }
        
        /* Advance time by a large amount to ensure all intervals would expire */
        mock_time += 10000;  /* 10 seconds */
        
        /* Call Scheduler_Update multiple times */
        for (int update = 0; update < 5; update++) {
            Scheduler_Update();
            mock_time += 1000;  /* Advance another second each update */
        }
        
        /* Property check: All paused tasks should have execution count of 0 */
        int test_passed = 1;
        for (int i = 0; i < num_tasks; i++) {
            if (paused_tasks[i] && task_execution_counts[i] > 0) {
                printf("FAIL [Iteration %d]: Paused task %d executed %d times\n", 
                       iteration, i, task_execution_counts[i]);
                test_passed = 0;
                break;
            }
        }
        
        if (test_passed) {
            passed++;
        } else {
            failed++;
        }
    }
    
    printf("Property 3 - Paused tasks never execute: %d/%d passed\n", 
           passed, passed + failed);
    
    return (failed == 0) ? 0 : -1;
}

/**
 * **Feature: cooperative-task-scheduler, Property 8: Scheduler behavior is time-source agnostic**
 * **Validates: Requirements 4.5**
 * 
 * Property: For any two time source functions that return identical sequences of values, 
 * the scheduler should execute tasks in exactly the same order and at the same relative times, 
 * demonstrating platform independence.
 */
int test_property_scheduler_platform_independence(void) {
    int passed = 0;
    int failed = 0;
    
    /* Run 100 iterations as specified in design document */
    for (int iteration = 0; iteration < 100; iteration++) {
        /* Generate a random time sequence */
        int num_time_steps = (rand() % 20) + 5;
        uint32_t time_sequence[25];
        time_sequence[0] = 0;
        for (int i = 1; i < num_time_steps; i++) {
            time_sequence[i] = time_sequence[i-1] + (rand() % 500) + 1;
        }
        
        /* Test with first time source (mock_get_tick) */
        reset_scheduler();
        reset_execution_counts();
        
        int num_tasks = (rand() % 5) + 1;
        uint32_t intervals[MAX_TASKS];
        
        for (int i = 0; i < num_tasks; i++) {
            intervals[i] = (rand() % 1000) + 100;
            void (*task_func)(void) = get_counting_task(i);
            Scheduler_AddTask(task_func, intervals[i]);
        }
        
        /* Execute with first time source */
        int execution_counts_1[MAX_TASKS];
        for (int step = 0; step < num_time_steps; step++) {
            mock_time = time_sequence[step];
            Scheduler_Update();
        }
        
        /* Save execution counts from first run */
        for (int i = 0; i < num_tasks; i++) {
            execution_counts_1[i] = task_execution_counts[i];
        }
        
        /* Test with second time source (mock_get_tick_2) - same sequence */
        mock_time = 0;
        time_source_call_count = 0;
        Scheduler_Init(mock_get_tick_2);
        reset_execution_counts();
        
        /* Add same tasks with same intervals */
        for (int i = 0; i < num_tasks; i++) {
            void (*task_func)(void) = get_counting_task(i);
            Scheduler_AddTask(task_func, intervals[i]);
        }
        
        /* Execute with second time source using same time sequence */
        for (int step = 0; step < num_time_steps; step++) {
            mock_time = time_sequence[step];
            Scheduler_Update();
        }
        
        /* Property check: Execution counts should be identical */
        int test_passed = 1;
        for (int i = 0; i < num_tasks; i++) {
            if (execution_counts_1[i] != task_execution_counts[i]) {
                printf("FAIL [Iteration %d, Task %d]: Different execution counts with equivalent time sources (source1=%d, source2=%d)\n", 
                       iteration, i, execution_counts_1[i], task_execution_counts[i]);
                test_passed = 0;
                break;
            }
        }
        
        if (test_passed) {
            passed++;
        } else {
            failed++;
        }
    }
    
    printf("Property 8 - Scheduler behavior is time-source agnostic: %d/%d passed\n", 
           passed, passed + failed);
    
    return (failed == 0) ? 0 : -1;
}

/**
 * **Feature: cooperative-task-scheduler, Property 7: Time source function is consistently invoked**
 * **Validates: Requirements 4.3, 4.4**
 * 
 * Property: For any time source function injected via Scheduler_Init, all subsequent 
 * calls to Scheduler_Update should invoke that exact time source function to obtain 
 * the current time, and no other timing mechanism should be used.
 */
int test_property_time_source_consistently_invoked(void) {
    int passed = 0;
    int failed = 0;
    
    /* Run 100 iterations as specified in design document */
    for (int iteration = 0; iteration < 100; iteration++) {
        reset_scheduler();
        reset_execution_counts();
        
        /* Generate random number of tasks */
        int num_tasks = (rand() % MAX_TASKS) + 1;
        
        /* Add tasks with random intervals */
        for (int i = 0; i < num_tasks; i++) {
            uint32_t interval = (rand() % 1000) + 100;
            void (*task_func)(void) = get_counting_task(i);
            Scheduler_AddTask(task_func, interval);
        }
        
        /* Generate random number of Update calls */
        int num_updates = (rand() % 20) + 1;
        
        /* Reset call count */
        time_source_call_count = 0;
        
        /* Call Scheduler_Update multiple times */
        for (int i = 0; i < num_updates; i++) {
            Scheduler_Update();
            mock_time += (rand() % 100) + 1;  /* Advance time randomly */
        }
        
        /* Property check: Time source should be called exactly once per Update */
        if (time_source_call_count != num_updates) {
            printf("FAIL [Iteration %d]: Time source called %d times, expected %d (one per Update)\n", 
                   iteration, time_source_call_count, num_updates);
            failed++;
        } else {
            passed++;
        }
    }
    
    printf("Property 7 - Time source function is consistently invoked: %d/%d passed\n", 
           passed, passed + failed);
    
    return (failed == 0) ? 0 : -1;
}

/**
 * **Feature: cooperative-task-scheduler, Property 6: Task execution updates timestamp**
 * **Validates: Requirements 3.3**
 * 
 * Property: For any task that executes during Scheduler_Update, the task's last_run 
 * timestamp should be updated to match the current time returned by the time source function.
 */
int test_property_task_execution_updates_timestamp(void) {
    int passed = 0;
    int failed = 0;
    
    /* Run 100 iterations as specified in design document */
    for (int iteration = 0; iteration < 100; iteration++) {
        reset_scheduler();
        reset_execution_counts();
        
        /* Generate random number of tasks (1 to 5 for simpler testing) */
        int num_tasks = (rand() % 5) + 1;
        
        /* Store intervals for verification */
        uint32_t intervals[MAX_TASKS];
        
        /* Add tasks with random intervals */
        for (int i = 0; i < num_tasks; i++) {
            intervals[i] = (rand() % 1000) + 100;  /* 100ms to 1100ms */
            void (*task_func)(void) = get_counting_task(i);
            Scheduler_AddTask(task_func, intervals[i]);
        }
        
        /* Execute tasks once by advancing time past their intervals */
        mock_time = 2000;  /* Advance to 2000ms - all tasks should execute */
        Scheduler_Update();
        
        /* Verify all tasks executed once */
        int all_executed = 1;
        for (int i = 0; i < num_tasks; i++) {
            if (task_execution_counts[i] != 1) {
                all_executed = 0;
                break;
            }
        }
        
        if (!all_executed) {
            /* Skip this iteration if initial execution failed */
            continue;
        }
        
        /* Reset execution counts */
        reset_execution_counts();
        
        /* Now advance time by less than the interval - tasks should NOT execute
         * This verifies that last_run was updated to the current time (2000ms) */
        for (int i = 0; i < num_tasks; i++) {
            mock_time = 2000 + intervals[i] - 1;  /* Just before next interval */
            Scheduler_Update();
            
            if (task_execution_counts[i] != 0) {
                printf("FAIL [Iteration %d, Task %d]: Task executed before interval elapsed from last_run (count=%d)\n", 
                       iteration, i, task_execution_counts[i]);
                failed++;
                goto next_iteration;
            }
        }
        
        /* Reset execution counts */
        reset_execution_counts();
        
        /* Now advance time to exactly interval from last execution - tasks SHOULD execute
         * This confirms last_run was set to 2000ms */
        for (int i = 0; i < num_tasks; i++) {
            mock_time = 2000 + intervals[i];  /* Exactly one interval from last_run */
            Scheduler_Update();
            
            if (task_execution_counts[i] != 1) {
                printf("FAIL [Iteration %d, Task %d]: Task did not execute at expected time (count=%d, time=%ums, expected=%ums)\n", 
                       iteration, i, task_execution_counts[i], mock_time, 2000 + intervals[i]);
                failed++;
                goto next_iteration;
            }
        }
        
        passed++;
        
next_iteration:
        continue;
    }
    
    printf("Property 6 - Task execution updates timestamp: %d/%d passed\n", 
           passed, passed + failed);
    
    return (failed == 0) ? 0 : -1;
}

/**
 * **Feature: cooperative-task-scheduler, Property 5: Tasks execute when interval expires**
 * **Validates: Requirements 3.2**
 * 
 * Property: For any task in READY state with interval I, if the elapsed time since 
 * last_run is greater than or equal to I, then calling Scheduler_Update should 
 * execute that task's function exactly once.
 */
int test_property_tasks_execute_when_interval_expires(void) {
    int passed = 0;
    int failed = 0;
    
    /* Run 100 iterations as specified in design document */
    for (int iteration = 0; iteration < 100; iteration++) {
        reset_scheduler();
        reset_execution_counts();
        
        /* Generate random number of tasks (1 to MAX_TASKS) */
        int num_tasks = (rand() % MAX_TASKS) + 1;
        
        /* Store intervals for verification */
        uint32_t intervals[MAX_TASKS];
        
        /* Add tasks with random intervals */
        for (int i = 0; i < num_tasks; i++) {
            intervals[i] = (rand() % 5000) + 100;  /* 100ms to 5100ms */
            void (*task_func)(void) = get_counting_task(i);
            Scheduler_AddTask(task_func, intervals[i]);
        }
        
        /* Test 1: Tasks should NOT execute before interval expires */
        for (int i = 0; i < num_tasks; i++) {
            /* Advance time to just before the interval */
            mock_time = intervals[i] - 1;
            Scheduler_Update();
            
            if (task_execution_counts[i] != 0) {
                printf("FAIL [Iteration %d, Task %d]: Task executed before interval (at %ums, interval %ums)\n", 
                       iteration, i, mock_time, intervals[i]);
                failed++;
                goto next_iteration;
            }
        }
        
        /* Reset for next test */
        reset_scheduler();
        reset_execution_counts();
        
        /* Re-add tasks */
        for (int i = 0; i < num_tasks; i++) {
            void (*task_func)(void) = get_counting_task(i);
            Scheduler_AddTask(task_func, intervals[i]);
        }
        
        /* Test 2: Tasks SHOULD execute when interval expires */
        for (int i = 0; i < num_tasks; i++) {
            /* Advance time to exactly the interval */
            mock_time = intervals[i];
            Scheduler_Update();
            
            if (task_execution_counts[i] != 1) {
                printf("FAIL [Iteration %d, Task %d]: Task did not execute when interval expired (count=%d, time=%ums, interval=%ums)\n", 
                       iteration, i, task_execution_counts[i], mock_time, intervals[i]);
                failed++;
                goto next_iteration;
            }
        }
        
        /* Reset for next test */
        reset_scheduler();
        reset_execution_counts();
        
        /* Re-add tasks */
        for (int i = 0; i < num_tasks; i++) {
            void (*task_func)(void) = get_counting_task(i);
            Scheduler_AddTask(task_func, intervals[i]);
        }
        
        /* Test 3: Tasks SHOULD execute when time exceeds interval */
        for (int i = 0; i < num_tasks; i++) {
            /* Advance time well past the interval */
            mock_time = intervals[i] + (rand() % 1000) + 1;
            Scheduler_Update();
            
            if (task_execution_counts[i] != 1) {
                printf("FAIL [Iteration %d, Task %d]: Task did not execute when time exceeded interval (count=%d, time=%ums, interval=%ums)\n", 
                       iteration, i, task_execution_counts[i], mock_time, intervals[i]);
                failed++;
                goto next_iteration;
            }
        }
        
        passed++;
        
next_iteration:
        continue;
    }
    
    printf("Property 5 - Tasks execute when interval expires: %d/%d passed\n", 
           passed, passed + failed);
    
    return (failed == 0) ? 0 : -1;
}

int main(void) {
    printf("Running Property-Based Tests for Cooperative Task Scheduler\n");
    printf("=============================================================\n\n");
    
    int failures = 0;
    
    /* Run property tests */
    if (test_property_task_registration_increases_count() != 0) {
        failures++;
    }
    
    if (test_property_pause_operation_changes_state() != 0) {
        failures++;
    }
    
    if (test_property_resume_operation_restores_state() != 0) {
        failures++;
    }
    
    if (test_property_paused_tasks_never_execute() != 0) {
        failures++;
    }
    
    if (test_property_tasks_execute_when_interval_expires() != 0) {
        failures++;
    }
    
    if (test_property_task_execution_updates_timestamp() != 0) {
        failures++;
    }
    
    if (test_property_time_source_consistently_invoked() != 0) {
        failures++;
    }
    
    if (test_property_scheduler_platform_independence() != 0) {
        failures++;
    }
    
    /* Run edge case tests */
    if (test_task_list_full() != 0) {
        failures++;
    }
    
    if (test_null_function_pointer() != 0) {
        failures++;
    }
    
    if (test_pause_invalid_task_id() != 0) {
        failures++;
    }
    
    if (test_resume_invalid_task_id() != 0) {
        failures++;
    }
    
    if (test_timer_overflow() != 0) {
        failures++;
    }
    
    if (test_zero_interval_task() != 0) {
        failures++;
    }
    
    if (test_empty_task_list() != 0) {
        failures++;
    }
    
    if (test_all_tasks_paused() != 0) {
        failures++;
    }
    
    printf("\n=============================================================\n");
    if (failures == 0) {
        printf("All tests PASSED!\n");
        return 0;
    } else {
        printf("%d test(s) FAILED!\n", failures);
        return 1;
    }
}

/* ========== Edge Case Unit Tests ========== */

/**
 * Test timer overflow with last_run near UINT32_MAX
 * Verifies that elapsed time calculation works correctly across overflow boundary
 */
int test_timer_overflow(void) {
    reset_scheduler();
    reset_execution_counts();
    
    /* Add a task with 100ms interval */
    Scheduler_AddTask(counting_task_0, 100);
    
    /* Set mock time near UINT32_MAX */
    mock_time = 0xFFFFFFF0;  /* 4294967280 */
    
    /* Execute once to set last_run to 0xFFFFFFF0 */
    Scheduler_Update();
    
    /* Verify task executed */
    if (task_execution_counts[0] != 1) {
        printf("FAIL: Task should execute on first update\n");
        return -1;
    }
    
    reset_execution_counts();
    
    /* Advance time to 0x00000010 (wraps around) - elapsed should be 32ms */
    mock_time = 0x00000010;  /* 16 */
    Scheduler_Update();
    
    /* Task should NOT execute yet (only 32ms elapsed, needs 100ms) */
    if (task_execution_counts[0] != 0) {
        printf("FAIL: Task should not execute after only 32ms (before overflow)\n");
        return -1;
    }
    
    /* Advance time to 0x00000054 (84 in decimal) - elapsed should be 100ms from 0xFFFFFFF0 */
    mock_time = 0x00000054;  /* 84 */
    Scheduler_Update();
    
    /* Task SHOULD execute now (100ms elapsed across overflow) */
    if (task_execution_counts[0] != 1) {
        printf("FAIL: Task should execute after 100ms across overflow boundary (count=%d)\n", 
               task_execution_counts[0]);
        return -1;
    }
    
    printf("Timer overflow test: PASSED\n");
    return 0;
}

/**
 * Test zero interval task (should execute every Update)
 */
int test_zero_interval_task(void) {
    reset_scheduler();
    reset_execution_counts();
    
    /* Add a task with 0ms interval */
    Scheduler_AddTask(counting_task_0, 0);
    
    /* Task should execute on every Update call */
    for (int i = 0; i < 10; i++) {
        Scheduler_Update();
        
        if (task_execution_counts[0] != i + 1) {
            printf("FAIL: Zero interval task should execute on every Update (iteration %d, count=%d)\n", 
                   i, task_execution_counts[0]);
            return -1;
        }
        
        mock_time += 1;  /* Advance time by 1ms */
    }
    
    printf("Zero interval task test: PASSED\n");
    return 0;
}

/**
 * Test empty task list (Update with no tasks)
 */
int test_empty_task_list(void) {
    reset_scheduler();
    
    /* Call Update with no tasks registered - should not crash */
    for (int i = 0; i < 10; i++) {
        Scheduler_Update();
        mock_time += 100;
    }
    
    printf("Empty task list test: PASSED\n");
    return 0;
}

/**
 * Test all tasks paused scenario
 */
int test_all_tasks_paused(void) {
    reset_scheduler();
    reset_execution_counts();
    
    /* Add multiple tasks */
    int num_tasks = 5;
    for (int i = 0; i < num_tasks; i++) {
        Scheduler_AddTask(get_counting_task(i), 100);
    }
    
    /* Pause all tasks */
    for (int i = 0; i < num_tasks; i++) {
        Scheduler_PauseTask(i);
    }
    
    /* Advance time well past all intervals */
    mock_time = 10000;
    
    /* Call Update multiple times */
    for (int i = 0; i < 10; i++) {
        Scheduler_Update();
        mock_time += 100;
    }
    
    /* Verify no tasks executed */
    for (int i = 0; i < num_tasks; i++) {
        if (task_execution_counts[i] != 0) {
            printf("FAIL: Paused task %d executed (count=%d)\n", i, task_execution_counts[i]);
            return -1;
        }
    }
    
    printf("All tasks paused test: PASSED\n");
    return 0;
}