/*
 * Host stand-in for the CMSIS-RTOS v1 API (cmsis_os.h) on FreeRTOS, as far
 * as the firmware uses it: one thread, which osKernelStart() runs. The
 * thread loops forever; a test ends it from osThreadYield() (see
 * fake_rtos.yield_limit).
 */
#ifndef FAKE_CMSIS_OS_H
#define FAKE_CMSIS_OS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { osPriorityIdle = -3, osPriorityNormal = 0 } osPriority;
typedef enum { osOK = 0 } osStatus;
typedef void (*os_pthread)(void const *argument);
typedef struct {
    const char *name;
    os_pthread pthread;
    osPriority tpriority;
    uint32_t instances;
    uint32_t stacksize;
} osThreadDef_t;
typedef const osThreadDef_t *osThreadId;

#define osThreadDef(name, thread, priority, instances, stacksz)                                                        \
    const osThreadDef_t os_thread_def_##name = {#name, (thread), (priority), (instances), (stacksz)}
#define osThread(name) (&os_thread_def_##name)

osThreadId osThreadCreate(const osThreadDef_t *thread_def, void *argument);
osStatus osKernelStart(void);
osStatus osThreadYield(void);
osStatus osDelay(uint32_t millisec);
void osSystickHandler(void);

typedef struct {
    /* A copy of the created thread's definition (the firmware's own may
       live on the stack of the function that created it); NULL if none. */
    const osThreadDef_t *thread;
    osThreadDef_t thread_def;
    void *argument;
    int kernel_started;
    int yields;
    int systicks;
    /* Called on every yield, after it is counted. */
    void (*on_yield)(void);
    /* After this many yields, at_yield_limit is called; it must exit(). */
    int yield_limit;
    void (*at_yield_limit)(void);
} fake_rtos_t;

/* What the fake scheduler has recorded since fake_hal_reset(). */
fake_rtos_t *fake_rtos_state(void);

#ifdef __cplusplus
}

/** The fake scheduler's record, for C++ tests. */
inline fake_rtos_t &fake_rtos() { return *fake_rtos_state(); }
#endif

#endif
