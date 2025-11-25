# Design Document

## Overview

The Cooperative Task Scheduler (SimpleScheduler) is a portable, non-preemptive task management library implemented in C. The design emphasizes zero-dependency portability, static memory allocation, and hardware abstraction. The scheduler maintains a fixed-size array of tasks and executes them based on configurable time intervals using an injected time source function.

The architecture follows a polling model where the application repeatedly calls `Scheduler_Update()` in its main loop. The scheduler checks each task's elapsed time and executes tasks whose intervals have expired. This cooperative approach ensures predictable behavior without requiring RTOS primitives or hardware timer interrupts.

## Architecture

### System Components

```
┌─────────────────────────────────────────────────────────────┐
│                     Application Layer                        │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │  Led_Blink   │  │ Sensor_Read  │  │System_Monitor│      │
│  │   Task       │  │    Task      │  │    Task      │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
└─────────────────────────────────────────────────────────────┘
                            │
                            ▼
┌─────────────────────────────────────────────────────────────┐
│                   Scheduler Core (scheduler.c)               │
│  ┌────────────────────────────────────────────────────────┐ │
│  │  Task Array [MAX_TASKS]                                │ │
│  │  ┌──────┐  ┌──────┐  ┌──────┐         ┌──────┐       │ │
│  │  │Task 0│  │Task 1│  │Task 2│   ...   │Task N│       │ │
│  │  └──────┘  └──────┘  └──────┘         └──────┘       │ │
│  └────────────────────────────────────────────────────────┘ │
│                                                               │
│  Scheduler_Update() → Check intervals → Execute tasks        │
└─────────────────────────────────────────────────────────────┘
                            │
                            ▼
┌─────────────────────────────────────────────────────────────┐
│              Time Source Abstraction Layer                   │
│                  (*get_tick_ms)()                            │
└─────────────────────────────────────────────────────────────┘
                            │
                ┌───────────┴───────────┐
                ▼                       ▼
        ┌──────────────┐        ┌──────────────┐
        │   STM32      │        │    Linux     │
        │ HAL_GetTick()│        │clock_gettime │
        └──────────────┘        └──────────────┘
```

### Execution Flow

```
Main Loop:
  │
  ├─→ Scheduler_Update()
  │     │
  │     ├─→ Get current time from time source
  │     │
  │     ├─→ For each task in task array:
  │     │     │
  │     │     ├─→ Is task state READY?
  │     │     │     │
  │     │     │     ├─→ NO: Skip to next task
  │     │     │     │
  │     │     │     └─→ YES: Calculate elapsed = current - last_run
  │     │     │           │
  │     │     │           ├─→ Is elapsed >= interval?
  │     │     │           │     │
  │     │     │           │     ├─→ NO: Skip to next task
  │     │     │           │     │
  │     │     │           │     └─→ YES: Execute task function
  │     │     │           │           Update last_run = current
  │     │     │           │
  │     │     └─→ Next task
  │     │
  │     └─→ Return to main loop
  │
  └─→ Sleep/Delay (platform-specific)
```

## Components and Interfaces

### Public API (scheduler.h)

#### Task State Enumeration
```c
typedef enum {
    TASK_STATE_READY,
    TASK_STATE_PAUSED
} TaskState_t;
```

#### Task Structure
```c
typedef struct {
    void (*task_function)(void);  // Function pointer to task code
    uint32_t interval_ms;          // Execution interval in milliseconds
    uint32_t last_run_ms;          // Timestamp of last execution
    TaskState_t state;             // Current task state
} Task_t;
```

#### Time Source Function Pointer Type
```c
typedef uint32_t (*TickFunction_t)(void);
```

#### Scheduler Functions

**Initialization**
```c
/**
 * @brief Initialize the scheduler with a time source function
 * @param get_tick_ms Function pointer returning current time in milliseconds
 */
void Scheduler_Init(TickFunction_t get_tick_ms);
```

**Task Management**
```c
/**
 * @brief Add a new task to the scheduler
 * @param task_function Pointer to the function to execute
 * @param interval_ms Execution interval in milliseconds
 * @return Task index on success, -1 if task list is full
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
```

**Scheduler Execution**
```c
/**
 * @brief Update scheduler and execute ready tasks
 * Must be called repeatedly in the main loop
 */
void Scheduler_Update(void);
```

### Internal Implementation (scheduler.c)

#### Static Data Structures
```c
#ifndef MAX_TASKS
#define MAX_TASKS 10
#endif

static Task_t task_list[MAX_TASKS];
static uint8_t task_count = 0;
static TickFunction_t get_current_tick = NULL;
```

#### Timer Overflow Handling

The scheduler must handle uint32_t overflow correctly. When the tick counter wraps from `0xFFFFFFFF` to `0x00000000`, naive subtraction would produce incorrect results.

**Overflow-Safe Elapsed Time Calculation:**
```c
// This works correctly even during overflow due to unsigned arithmetic properties
uint32_t elapsed = current_time - last_run_time;

// Example: last_run = 0xFFFFFFF0, current = 0x00000010
// elapsed = 0x00000010 - 0xFFFFFFF0 = 0x00000020 (32 in decimal) ✓
```

The unsigned subtraction naturally handles overflow because of modular arithmetic in two's complement representation.

## Data Models

### Task_t Structure Layout

```
Task_t (12-16 bytes depending on platform):
┌─────────────────────────────────────┐
│  task_function (4-8 bytes)          │  Function pointer
├─────────────────────────────────────┤
│  interval_ms (4 bytes)              │  uint32_t
├─────────────────────────────────────┤
│  last_run_ms (4 bytes)              │  uint32_t
├─────────────────────────────────────┤
│  state (1-4 bytes)                  │  TaskState_t (enum)
└─────────────────────────────────────┘
```

### Task List Memory Layout

```
Static Array (MAX_TASKS * sizeof(Task_t)):
┌─────────────────────────────────────┐
│  Task 0                             │
├─────────────────────────────────────┤
│  Task 1                             │
├─────────────────────────────────────┤
│  Task 2                             │
├─────────────────────────────────────┤
│  ...                                │
├─────────────────────────────────────┤
│  Task (MAX_TASKS-1)                 │
└─────────────────────────────────────┘
```


## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system—essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*

### Property 1: Task registration increases task count

*For any* valid function pointer and interval value, when Scheduler_AddTask is called and the task list is not full, the function should return a non-negative task ID and the number of registered tasks should increase by one.

**Validates: Requirements 2.1**

### Property 2: Pause operation changes task state

*For any* valid task ID of a registered task, when Scheduler_PauseTask is called, the task's state should be set to TASK_STATE_PAUSED and the function should return success (0).

**Validates: Requirements 2.3**

### Property 3: Paused tasks never execute

*For any* task in PAUSED state, regardless of how much time has elapsed since its last run, calling Scheduler_Update should not execute that task's function.

**Validates: Requirements 2.4, 3.4**

### Property 4: Resume operation restores task state

*For any* valid task ID of a paused task, when Scheduler_ResumeTask is called, the task's state should be set to TASK_STATE_READY and the function should return success (0).

**Validates: Requirements 2.5**

### Property 5: Tasks execute when interval expires

*For any* task in READY state with interval I, if the elapsed time since last_run is greater than or equal to I, then calling Scheduler_Update should execute that task's function exactly once.

**Validates: Requirements 3.2**

### Property 6: Task execution updates timestamp

*For any* task that executes during Scheduler_Update, the task's last_run timestamp should be updated to match the current time returned by the time source function.

**Validates: Requirements 3.3**

### Property 7: Time source function is consistently invoked

*For any* time source function injected via Scheduler_Init, all subsequent calls to Scheduler_Update should invoke that exact time source function to obtain the current time, and no other timing mechanism should be used.

**Validates: Requirements 4.3, 4.4**

### Property 8: Scheduler behavior is time-source agnostic

*For any* two time source functions that return identical sequences of values, the scheduler should execute tasks in exactly the same order and at the same relative times, demonstrating platform independence.

**Validates: Requirements 4.5**

## Error Handling

### Invalid Task ID Handling

When `Scheduler_PauseTask` or `Scheduler_ResumeTask` receives an invalid task ID (negative, >= task_count, or >= MAX_TASKS), the function shall:
- Return -1 to indicate error
- Not modify any task state
- Not cause undefined behavior

### Task List Full Condition

When `Scheduler_AddTask` is called and `task_count >= MAX_TASKS`, the function shall:
- Return -1 to indicate failure
- Not modify the task list
- Not overwrite existing tasks

### Null Function Pointer

When `Scheduler_AddTask` receives a NULL function pointer, the function shall:
- Return -1 to indicate error
- Not add the task to the list
- Not increment task_count

### Uninitialized Scheduler

If `Scheduler_Update` is called before `Scheduler_Init`, the behavior is:
- Undefined if no time source is set (NULL pointer dereference)
- Recommendation: Initialize with a default no-op time source or add initialization check

### Timer Overflow

The scheduler handles uint32_t overflow naturally through unsigned arithmetic:
- No special error handling required
- Elapsed time calculation remains correct across overflow boundary
- Maximum safe interval: 2^31 ms (~24.8 days) to avoid ambiguity

## Testing Strategy

### Unit Testing Approach

Unit tests will verify specific behaviors and edge cases:

**Task Management Tests:**
- Adding tasks up to MAX_TASKS limit
- Attempting to add tasks when list is full (boundary condition)
- Pausing and resuming specific tasks
- Invalid task ID handling (negative, out of range)
- NULL function pointer rejection

**Timing Tests:**
- Tasks execute at correct intervals with mock time source
- Multiple tasks with different intervals execute in correct order
- Tasks don't execute before their interval expires
- Timer overflow handling near UINT32_MAX boundary

**State Management Tests:**
- Paused tasks remain paused across multiple Update calls
- Resumed tasks execute on next interval
- Task state transitions (READY ↔ PAUSED)

### Property-Based Testing Approach

Property-based tests will verify universal correctness properties across many randomly generated inputs using a PBT library appropriate for C testing.

**PBT Library Selection:** We will use **theft** (https://github.com/silentbicycle/theft), a property-based testing library for C that supports:
- Custom data generators
- Shrinking for minimal failing cases
- Configurable iteration counts
- Integration with standard C test frameworks

**Configuration:** Each property test shall run a minimum of 100 iterations to ensure adequate coverage of the input space.

**Property Test Specifications:**

Each property-based test must include a comment tag in this exact format:
```c
// **Feature: cooperative-task-scheduler, Property N: [property description]**
```

**Test 1: Task Registration Property**
- Generate: Random function pointers (from a pool), random intervals (1-10000ms)
- Property: Adding tasks increases count and returns valid ID
- Validates: Property 1

**Test 2: Pause State Property**
- Generate: Random number of tasks, random task ID to pause
- Property: Paused task has PAUSED state
- Validates: Property 2

**Test 3: Paused Execution Property**
- Generate: Random tasks with random intervals, random subset to pause, random time advances
- Property: Paused tasks never execute regardless of elapsed time
- Validates: Property 3

**Test 4: Resume State Property**
- Generate: Random tasks, random subset to pause then resume
- Property: Resumed task has READY state
- Validates: Property 4

**Test 5: Interval Execution Property**
- Generate: Random tasks with random intervals, random time sequence
- Property: Tasks execute when and only when elapsed >= interval
- Validates: Property 5

**Test 6: Timestamp Update Property**
- Generate: Random tasks, random time advances that trigger execution
- Property: Executed task's last_run equals current time
- Validates: Property 6

**Test 7: Time Source Invocation Property**
- Generate: Random task configurations, random Update call sequences
- Property: Mock time source is called exactly once per Update
- Validates: Property 7

**Test 8: Platform Independence Property**
- Generate: Two equivalent time sources with identical return sequences
- Property: Task execution order and timing identical for both
- Validates: Property 8

### Edge Cases

The following edge cases will be explicitly tested:

1. **Task list full:** Adding MAX_TASKS + 1 tasks
2. **Timer overflow:** Tasks with last_run near UINT32_MAX, current time wraps to 0
3. **Zero interval:** Task with interval = 0 (should execute every Update)
4. **Maximum interval:** Task with interval = UINT32_MAX
5. **Empty task list:** Calling Update with no tasks registered
6. **All tasks paused:** Calling Update when all tasks are PAUSED

### Integration Testing

Integration tests will verify the complete system with realistic scenarios:

1. **Multi-task scheduling:** 3+ tasks with different intervals running concurrently
2. **Dynamic pause/resume:** Pausing and resuming tasks during execution
3. **Long-running simulation:** Scheduler running for extended periods (simulated time)
4. **Platform time sources:** Testing with actual Linux (gettimeofday) and mock STM32 (simulated HAL_GetTick)

## Implementation Notes

### Compilation Configuration

The scheduler can be configured at compile time:
```c
// In build system or before including scheduler.h
#define MAX_TASKS 20  // Override default of 10
```

### Memory Footprint

Approximate memory usage (32-bit platform):
- Task_t structure: 16 bytes
- Task array (MAX_TASKS=10): 160 bytes
- Scheduler state: 8 bytes (task_count + function pointer)
- **Total: ~168 bytes static RAM**

### Performance Characteristics

- **Scheduler_Update complexity:** O(n) where n = task_count
- **Scheduler_AddTask complexity:** O(1)
- **Scheduler_PauseTask complexity:** O(1)
- **Worst-case Update time:** n × (task_function execution time)

### Porting Checklist

To port the scheduler to a new platform:

1. **Implement time source function:**
   ```c
   uint32_t Platform_GetTickMs(void) {
       // Return milliseconds since boot/epoch
   }
   ```

2. **Initialize scheduler:**
   ```c
   Scheduler_Init(Platform_GetTickMs);
   ```

3. **Call Update in main loop:**
   ```c
   while(1) {
       Scheduler_Update();
       // Optional: sleep/yield to reduce CPU usage
   }
   ```

### Platform-Specific Examples

**STM32 with HAL:**
```c
uint32_t STM32_GetTickMs(void) {
    return HAL_GetTick();
}

int main(void) {
    HAL_Init();
    Scheduler_Init(STM32_GetTickMs);
    // ... add tasks ...
    while(1) {
        Scheduler_Update();
    }
}
```

**Linux/Raspberry Pi:**
```c
#include <sys/time.h>

uint32_t Linux_GetTickMs(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000) + (tv.tv_usec / 1000);
}

int main(void) {
    Scheduler_Init(Linux_GetTickMs);
    // ... add tasks ...
    while(1) {
        Scheduler_Update();
        usleep(1000);  // 1ms sleep
    }
}
```

**FreeRTOS:**
```c
uint32_t FreeRTOS_GetTickMs(void) {
    return xTaskGetTickCount() * portTICK_PERIOD_MS;
}

void scheduler_task(void *params) {
    Scheduler_Init(FreeRTOS_GetTickMs);
    // ... add tasks ...
    while(1) {
        Scheduler_Update();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
```