#pragma once
// Host stand-in for the little of FreeRTOS se_scene.c uses: a task is a
// thread, a binary semaphore a mutex and a condition variable.
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
typedef int      BaseType_t;
typedef uint32_t TickType_t;
#define pdPASS        1
#define pdTRUE        1
#define portMAX_DELAY 0xFFFFFFFFu
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t  c;
    bool            given;
} host_sem_t;
typedef host_sem_t* SemaphoreHandle_t;
typedef void*       TaskHandle_t;
static inline SemaphoreHandle_t xSemaphoreCreateBinary(void) {
    host_sem_t* s = calloc(1, sizeof(*s));
    pthread_mutex_init(&s->m, NULL);
    pthread_cond_init(&s->c, NULL);
    return s;
}
static inline void vSemaphoreDelete(SemaphoreHandle_t s) { free(s); }
static inline BaseType_t xSemaphoreGive(SemaphoreHandle_t s) {
    pthread_mutex_lock(&s->m);
    s->given = true;
    pthread_cond_signal(&s->c);
    pthread_mutex_unlock(&s->m);
    return pdTRUE;
}
static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t s, TickType_t t) {
    (void)t;
    pthread_mutex_lock(&s->m);
    while (!s->given) pthread_cond_wait(&s->c, &s->m);
    s->given = false;
    pthread_mutex_unlock(&s->m);
    return pdTRUE;
}
typedef struct {
    void (*fn)(void*);
    void* arg;
} host_task_t;
static inline void* host_task_main(void* p) {
    host_task_t t = *(host_task_t*)p;
    free(p);
    t.fn(t.arg);
    return NULL;
}
static inline BaseType_t xTaskCreatePinnedToCore(void (*fn)(void*), char const* name, uint32_t stack, void* arg,
                                                 int prio, TaskHandle_t* out, int core) {
    (void)name; (void)stack; (void)prio; (void)out; (void)core;
    host_task_t* t = malloc(sizeof(*t));
    *t             = (host_task_t){fn, arg};
    pthread_t th;
    if (pthread_create(&th, NULL, host_task_main, t) != 0) return 0;
    pthread_detach(th);
    return pdPASS;
}
