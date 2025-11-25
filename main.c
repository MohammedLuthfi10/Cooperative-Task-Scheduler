#include <stdio.h>
#include <sys/time.h>
#include <unistd.h>
#include "scheduler.h"

/**
 * @brief Get current time in milliseconds for Linux/Raspberry Pi platform
 * @return Current time in milliseconds since epoch
 */
uint32_t GetTimeMs(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000) + (tv.tv_usec / 1000);
}

/**
 * @brief LED blink task - prints LED TOGGLE message
 */
void Led_Blink(void) {
    printf("LED TOGGLE\n");
}

/**
 * @brief Sensor read task - prints temperature reading message
 */
void Sensor_Read(void) {
    printf("Reading Temp...\n");
}

/**
 * @brief System monitor task - prints current tick count
 */
void System_Monitor(void) {
    printf("System Tick: %u\n", GetTimeMs());
}

/**
 * @brief Main function - initializes scheduler and runs main loop
 * @return Exit status (0 for success)
 */
int main(void) {
    /* Initialize scheduler with GetTimeMs function pointer */
    Scheduler_Init(GetTimeMs);
    
    /* Add Led_Blink task with 500ms interval */
    Scheduler_AddTask(Led_Blink, 500);
    
    /* Add Sensor_Read task with 2000ms interval */
    Scheduler_AddTask(Sensor_Read, 2000);
    
    /* Add System_Monitor task with 5000ms interval */
    Scheduler_AddTask(System_Monitor, 5000);
    
    /* Infinite main loop */
    while (1) {
        /* Call Scheduler_Update to execute ready tasks */
        Scheduler_Update();
        
        /* Sleep for 1ms to simulate 1ms system tick */
        usleep(1000);
    }
    
    return 0;
}