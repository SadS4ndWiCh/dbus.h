#ifndef __THREADPOOL_H
#define __THREADPOOL_H

#define _GNU_SOURCE

#include <assert.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/types.h>

// More than that, GET SOME HELP
#define THREAD_POOL_LIMIT 64

typedef enum {
    THREAD_STATE_IDLE,
    THREAD_STATE_RUNNING,
    THREAD_STATE_STOPPED
} Thread_State;

typedef struct {
    pthread_t pid;
    pthread_mutex_t mut;
    pthread_cond_t signal;
    void (*fn)(void*);
    char *data;
    Thread_State state;
} Thread;

int thread_create(Thread *thread);
int thread_set_action(Thread *thread, void (*fn)(void*), void *data);
int thread_run(Thread *thread);
int thread_stop(Thread *thread);
int thread_cancel(Thread *thread);
int thread_join(Thread thread);

typedef struct {
    Thread items[THREAD_POOL_LIMIT];
    uint8_t free[THREAD_POOL_LIMIT];
    uint8_t free_count;
    uint8_t count;
    uint8_t capacity;
} Thread_Pool;

int thread_pool_init(Thread_Pool *pool, uint8_t total);
int thread_pool_take(Thread_Pool *pool, Thread **thread);
int thread_pool_release(Thread_Pool *pool, Thread **thread);
int thread_pool_join(Thread_Pool *pool);
int thread_pool_free(Thread_Pool *pool);

#if defined(THREADPOOL_IMPLEMENTATION)
// Thread Functions
void *thread__handler(void *data) {
    Thread *thread = (Thread*) data;

    while (1) {
        pthread_mutex_lock(&thread->mut);
        while (thread->state == THREAD_STATE_IDLE) {
            pthread_cond_wait(&thread->signal, &thread->mut);
        }

        if (thread->state == THREAD_STATE_STOPPED) {
            pthread_mutex_unlock(&thread->mut);
            break;
        } else if (thread->state == THREAD_STATE_RUNNING) {
            if (thread->fn != NULL) {
                thread->fn(thread->data);
                thread->fn = NULL;
                thread->data = NULL;
            }
            thread->state = THREAD_STATE_IDLE;
        }

        pthread_mutex_unlock(&thread->mut);
    }

    return NULL;
}

int thread_create(Thread *thread) {
    if (pthread_mutex_init(&thread->mut, NULL) != 0) return -1;
    if (pthread_cond_init(&thread->signal, NULL) != 0) return -1;
    if (pthread_create(&thread->pid, NULL, thread__handler, thread) != 0) return -1;
    return 0;
}

int thread_set_action(Thread *thread, void (*fn)(void*), void *data) {
    pthread_mutex_lock(&thread->mut);
    thread->fn = fn;
    thread->data = data;
    pthread_mutex_unlock(&thread->mut);
    return 0;
}

int thread_run(Thread *thread) {
    pthread_mutex_lock(&thread->mut);
    thread->state = THREAD_STATE_RUNNING;
    pthread_cond_signal(&thread->signal);
    pthread_mutex_unlock(&thread->mut);
    return 0;
}

int thread_stop(Thread *thread) {
    pthread_mutex_lock(&thread->mut);
    thread->state = THREAD_STATE_STOPPED;
    pthread_cond_signal(&thread->signal);
    pthread_mutex_unlock(&thread->mut);
    return 0;
}

int thread_cancel(Thread *thread) {
    pthread_cancel(thread->pid);
    return 0;
}

int thread_join(Thread thread) {
    if (pthread_join(thread.pid, NULL) != 0) return -1;
    return 0;
}

// Thread Pool Functions
int thread_pool_init(Thread_Pool *pool, uint8_t total) {
    assert(total <= THREAD_POOL_LIMIT);

    pool->count = total;
    pool->capacity = THREAD_POOL_LIMIT;
    pool->free_count = total;

    for (uint8_t i = 0; i < total; ++i) {
        pool->free[i] = i;
        if (thread_create(&pool->items[i]) != 0) {
            return -1;
        }
    }

    return 0;
}

int thread_pool_take(Thread_Pool *pool, Thread **thread) {
    if (pool->free_count == 0) return -1;
    *thread = pool->items + (pool->free[--pool->free_count]);
    return 0;
}

int thread_pool_release(Thread_Pool *pool, Thread **thread) {
    if (pool->free_count == pool->count) return -1;
    for (uint8_t i = 0; i < pool->count; ++i) {
        if (pool->items[i].pid == (*thread)->pid) {
            pool->free[pool->free_count++] = i;
            *thread = NULL;
            return 0;
        }
    }
    return -1;
}

int thread_pool_join(Thread_Pool *pool) {
    for (uint8_t i = 0; i < pool->count; ++i) {
        if (thread_join(pool->items[i]) != 0) return -1;
    }
    return 0;
}

int thread_pool_free(Thread_Pool *pool) {
    for (uint8_t i = 0; i < pool->count; ++i) {
        if (thread_cancel(&pool->items[i]) != 0) return -1;
    }

    return 0;
}
#endif

#endif
