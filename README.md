# Cooperative Task Scheduler

A lightweight, portable, non-preemptive task scheduler for embedded systems and C applications. The scheduler executes periodic tasks based on configurable time intervals without relying on hardware-specific timers, enabling seamless portability across microcontrollers, Linux, and RTOS environments.

## What is Cooperative Scheduling?

Cooperative scheduling is a multitasking approach where tasks voluntarily yield control back to the scheduler by completing their execution. Unlike preemptive scheduling, the scheduler does not forcibly interrupt running tasks. Instead, each task runs to completion, and the scheduler determines which task to execute next based on timing intervals.

**Key Characteristics:**
- **Non-preemptive**: Tasks run to completion without interruption
- **Polling-based**: The application repeatedly calls the scheduler in its main loop
- **Time-interval driven**: Tasks execute when their configured interval has elapsed
- **Cooperative**: Tasks must complete quickly to avoid blocking other tasks

## Features

- ✅ **Zero dependencies**: Pure C implementation with no external libraries
- ✅ **Static memory allocation**: Predictable memory usage, no heap fragmentation
- ✅ **Platform independent**: Hardware abstraction through function pointer injection
- ✅ **Overflow-safe timing**: Handles 32-bit timer wraparound correctly
- ✅ **Dynamic task control**: Pause and resume tasks at runtime
- ✅ **Lightweight**: ~168 bytes RAM footprint (with MAX_TASKS=10)

## Task Scheduling Visualization

Here's how tasks with different intervals interleave over time:

```
Time (ms):  0    100   200   300   400   500   600   700   800
            |     |     |     |     |     |     |     |     |
Task A      |     |     |     |     |     |     |     |     |
(100ms)     X     X     X     X     X     X     X     X     X

Task B      |     |     |     |     |     |     |     |     |
(200ms)     X           X           X           X           X

Legend:
  X = Task executes
  | = Time marker
```

In this example:
- **Task A** (100ms interval) executes at: 0, 100, 200, 300, 400, 500, 600, 700, 800ms
- **Task B** (200ms interval) executes at: 0, 200, 400, 600, 800ms
- At time 200ms, 400ms, 600ms, and 800ms, both tasks execute in the same scheduler update

## Quick Start

### 1. Include the Header

```c
#include "scheduler.h"
```

### 2. Define Your Tasks

```c
void led_blink(void) {
    // Toggle LED
    GPIO_TogglePin(LED_PORT, LED_PIN);
}

void read_sensor(void) {
    // Read temperature sensor
    float temp = ADC_ReadTemperature();
    process_temperature(temp);
}
```

### 3. Initialize and Run

```c
int main(void) {
    // Initialize with platform-specific time source
    Scheduler_Init(HAL_GetTick);
    
    // Add tasks with their intervals
    Scheduler_AddTask(led_blink, 500);    // Blink every 500ms
    Scheduler_AddTask(read_sensor, 2000); // Read every 2 seconds
    
    // Main loop
    while(1) {
        Scheduler_Update();  // Execute ready tasks
    }
}
```

## API Reference

### Initialization

```c
void Scheduler_Init(TickFunction_t get_tick_ms);
```
Initialize the scheduler with a time source function that returns milliseconds.

**Parameters:**
- `get_tick_ms`: Function pointer with signature `uint32_t (*)(void)` that returns current time in milliseconds

**Example:**
```c
Scheduler_Init(HAL_GetTick);  // STM32
Scheduler_Init(GetTimeMs);    // Custom implementation
```

### Task Management

```c
int8_t Scheduler_AddTask(void (*task_function)(void), uint32_t interval_ms);
```
Register a new task with the scheduler.

**Parameters:**
- `task_function`: Pointer to the function to execute periodically
- `interval_ms`: Execution interval in milliseconds

**Returns:**
- Task ID (0 to MAX_TASKS-1) on success
- -1 if task list is full or function pointer is NULL

**Example:**
```c
int8_t task_id = Scheduler_AddTask(my_task, 1000);
if (task_id < 0) {
    // Handle error: task list full
}
```

---

```c
int8_t Scheduler_PauseTask(int8_t task_id);
```
Pause a task to prevent it from executing.

**Parameters:**
- `task_id`: Index of the task to pause (returned by Scheduler_AddTask)

**Returns:**
- 0 on success
- -1 if task_id is invalid

---

```c
int8_t Scheduler_ResumeTask(int8_t task_id);
```
Resume a paused task.

**Parameters:**
- `task_id`: Index of the task to resume

**Returns:**
- 0 on success
- -1 if task_id is invalid

### Scheduler Execution

```c
void Scheduler_Update(void);
```
Update the scheduler and execute ready tasks. Must be called repeatedly in the main loop.

**Behavior:**
- Calls the time source function to get current time
- Iterates through all registered tasks
- Executes tasks whose interval has elapsed and state is READY
- Updates last_run timestamp for executed tasks

## How to Port to Microcontrollers

The scheduler is designed to be platform-independent. To port it to your target platform, you only need to provide a **time source function** that returns the current time in milliseconds.

### Time Source Function Requirement

The time source function must:
- Have signature: `uint32_t (*get_tick_ms)(void)`
- Return monotonically increasing time in milliseconds
- Handle overflow naturally (uint32_t wraps from 0xFFFFFFFF to 0x00000000)

### Platform-Specific Examples

#### STM32 with HAL

```c
#include "stm32f4xx_hal.h"
#include "scheduler.h"

// Time source using STM32 HAL
uint32_t STM32_GetTickMs(void) {
    return HAL_GetTick();
}

int main(void) {
    // Initialize HAL
    HAL_Init();
    SystemClock_Config();
    
    // Initialize scheduler
    Scheduler_Init(STM32_GetTickMs);
    
    // Add tasks
    Scheduler_AddTask(led_blink, 500);
    Scheduler_AddTask(read_sensor, 1000);
    
    // Main loop
    while(1) {
        Scheduler_Update();
    }
}
```

#### Linux / Raspberry Pi

```c
#include <sys/time.h>
#include <unistd.h>
#include "scheduler.h"

// Time source using gettimeofday
uint32_t Linux_GetTickMs(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000) + (tv.tv_usec / 1000);
}

// Alternative: Using clock_gettime (more precise)
uint32_t Linux_GetTickMs_ClockGetTime(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ts.tv_sec * 1000) + (ts.tv_nsec / 1000000);
}

int main(void) {
    // Initialize scheduler
    Scheduler_Init(Linux_GetTickMs);
    
    // Add tasks
    Scheduler_AddTask(led_blink, 500);
    Scheduler_AddTask(read_sensor, 2000);
    
    // Main loop
    while(1) {
        Scheduler_Update();
        usleep(1000);  // Sleep 1ms to reduce CPU usage
    }
    
    return 0;
}
```

#### FreeRTOS

```c
#include "FreeRTOS.h"
#include "task.h"
#include "scheduler.h"

// Time source using FreeRTOS tick count
uint32_t FreeRTOS_GetTickMs(void) {
    return xTaskGetTickCount() * portTICK_PERIOD_MS;
}

void scheduler_task(void *params) {
    // Initialize scheduler
    Scheduler_Init(FreeRTOS_GetTickMs);
    
    // Add tasks
    Scheduler_AddTask(led_blink, 500);
    Scheduler_AddTask(read_sensor, 1000);
    
    // Task loop
    while(1) {
        Scheduler_Update();
        vTaskDelay(pdMS_TO_TICKS(1));  // Yield for 1ms
    }
}

int main(void) {
    // Create FreeRTOS task for scheduler
    xTaskCreate(scheduler_task, "Scheduler", 256, NULL, 1, NULL);
    
    // Start FreeRTOS scheduler
    vTaskStartScheduler();
    
    while(1);  // Should never reach here
}
```

#### Arduino

```c
#include "scheduler.h"

// Time source using Arduino millis()
uint32_t Arduino_GetTickMs(void) {
    return millis();
}

void setup() {
    // Initialize scheduler
    Scheduler_Init(Arduino_GetTickMs);
    
    // Add tasks
    Scheduler_AddTask(led_blink, 500);
    Scheduler_AddTask(read_sensor, 1000);
}

void loop() {
    Scheduler_Update();
    delay(1);  // Optional: reduce CPU usage
}
```

## Timer Overflow Handling

The scheduler uses 32-bit unsigned integers (uint32_t) for timestamps. This means the timer will overflow approximately every 49.7 days:

```
Maximum value: 0xFFFFFFFF (4,294,967,295 ms)
Time to overflow: ~49.7 days
```

### How Overflow is Handled

The scheduler handles overflow automatically through **unsigned arithmetic properties**. When calculating elapsed time, the subtraction works correctly even when the timer wraps around:

```c
uint32_t elapsed = current_time - last_run_time;
```

**Example of overflow handling:**

```
Scenario: Timer wraps from maximum to zero
  last_run_time = 0xFFFFFFF0  (4,294,967,280 ms)
  current_time  = 0x00000010  (16 ms after overflow)
  
Calculation:
  elapsed = 0x00000010 - 0xFFFFFFF0
  elapsed = 0x00000020  (32 ms) ✓ CORRECT!
```

This works because of **modular arithmetic** in two's complement representation. The unsigned subtraction naturally produces the correct result across the overflow boundary.

### Implementation Details

In `scheduler.c`, the elapsed time calculation includes inline comments explaining this mechanism:

```c
// Calculate elapsed time (handles overflow automatically)
// Unsigned subtraction works correctly even when current_time < last_run
// due to modular arithmetic properties of two's complement
uint32_t elapsed = current_time - task->last_run_ms;
```

### Important Notes

- **No special overflow handling code is needed** - it works automatically
- **Maximum safe interval**: 2^31 ms (~24.8 days) to avoid ambiguity
- **Intervals longer than 24.8 days** may cause unexpected behavior
- For most embedded applications, this is more than sufficient

## Configuration

### Adjusting Maximum Tasks

The maximum number of tasks can be configured at compile time:

```c
// Define before including scheduler.h or in build system
#define MAX_TASKS 20

#include "scheduler.h"
```

**Default:** MAX_TASKS = 10

### Memory Footprint

Approximate memory usage on a 32-bit platform:

| Component | Size |
|-----------|------|
| Task_t structure | 16 bytes |
| Task array (MAX_TASKS=10) | 160 bytes |
| Scheduler state | 8 bytes |
| **Total static RAM** | **~168 bytes** |

## Usage Examples

### Example 1: LED Blinker with Sensor Reading

```c
#include "scheduler.h"

void led_toggle(void) {
    GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
}

void read_temperature(void) {
    float temp = read_temp_sensor();
    if (temp > 30.0f) {
        trigger_cooling();
    }
}

int main(void) {
    HAL_Init();
    Scheduler_Init(HAL_GetTick);
    
    Scheduler_AddTask(led_toggle, 1000);        // Blink every second
    Scheduler_AddTask(read_temperature, 5000);  // Check temp every 5s
    
    while(1) {
        Scheduler_Update();
    }
}
```

### Example 2: Dynamic Task Control

```c
int8_t sensor_task_id;
int8_t display_task_id;

void check_battery(void) {
    if (battery_low()) {
        // Pause non-critical tasks to save power
        Scheduler_PauseTask(display_task_id);
    } else {
        // Resume normal operation
        Scheduler_ResumeTask(display_task_id);
    }
}

int main(void) {
    Scheduler_Init(HAL_GetTick);
    
    sensor_task_id = Scheduler_AddTask(read_sensor, 1000);
    display_task_id = Scheduler_AddTask(update_display, 500);
    Scheduler_AddTask(check_battery, 10000);
    
    while(1) {
        Scheduler_Update();
    }
}
```

### Example 3: Multiple Task Frequencies

```c
void fast_task(void) {
    // Critical control loop - 10ms
    update_motor_control();
}

void medium_task(void) {
    // UI updates - 100ms
    update_display();
}

void slow_task(void) {
    // Background processing - 1000ms
    log_system_status();
}

int main(void) {
    Scheduler_Init(HAL_GetTick);
    
    Scheduler_AddTask(fast_task, 10);      // 100 Hz
    Scheduler_AddTask(medium_task, 100);   // 10 Hz
    Scheduler_AddTask(slow_task, 1000);    // 1 Hz
    
    while(1) {
        Scheduler_Update();
    }
}
```

## Building and Testing

### Compilation

```bash
# Compile the library
gcc -c scheduler.c -o scheduler.o

# Compile your application
gcc main.c scheduler.o -o my_app

# Run
./my_app
```

### Running Tests

The project includes property-based tests using the `theft` library:

```bash
# Compile and run tests
gcc test_scheduler_properties.c scheduler.c -o test_scheduler -ltheft
./test_scheduler
```

## Best Practices

1. **Keep tasks short**: Tasks should complete quickly (< 1ms ideally) to avoid blocking other tasks
2. **Use appropriate intervals**: Choose intervals based on your application's timing requirements
3. **Avoid blocking operations**: Don't use delays or blocking I/O inside tasks
4. **Handle task failures gracefully**: Check return values from Scheduler_AddTask
5. **Consider task priorities**: Add critical tasks first if execution order matters
6. **Test overflow behavior**: Verify your application works correctly across timer wraparound

## Limitations

- **Non-preemptive**: Long-running tasks will block other tasks
- **No priority levels**: All tasks have equal priority (FIFO execution order)
- **Fixed task list size**: Maximum tasks defined at compile time
- **No dynamic task removal**: Tasks cannot be removed once added (only paused)
- **Single-threaded**: Not designed for multi-threaded environments

## License

This is a reference implementation for educational and commercial use.

## Contributing

Contributions are welcome! Please ensure:
- Code follows the existing style
- All property-based tests pass
- Documentation is updated for new features

## Support

For questions or issues, please refer to the design and requirements documents in `.kiro/specs/cooperative-task-scheduler/`.