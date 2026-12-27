#ifndef SYNC_H
#define SYNC_H

#include <pthread.h>
#include <semaphore.h>
#include "config.h"

//bekleme islemleri 50 ms de bir kontrol ediliyor, boyle program bitince threadler takilmiyor ve deadlock olunca kurban iptal edilebiliyoe

#define SYNC_OK 0
#define SYNC_STOP -1
#define SYNC_ABORT -2

#define WAIT_NONE 0
#define WAIT_MUTEX 1
#define WAIT_SPACE 2
#define WAIT_ITEM 3

typedef struct {
    int running;
    int abort_req[MAX_THREADS]; // kurban secilen thread icin 1
} run_ctx_t;

static inline int ctx_running(run_ctx_t *c) {
    return __atomic_load_n(&c->running, __ATOMIC_ACQUIRE);
}

static inline void ctx_set_running(run_ctx_t *c, int v) {
    __atomic_store_n(&c->running, v, __ATOMIC_RELEASE);
}

static inline void ctx_request_abort(run_ctx_t *c, int t) {
    __atomic_store_n(&c->abort_req[t], 1, __ATOMIC_RELEASE);
}

static inline int ctx_take_abort(run_ctx_t *c, int t) {
    return __atomic_exchange_n(&c->abort_req[t], 0, __ATOMIC_ACQ_REL);
}

typedef struct {
    int tid;
    run_ctx_t *ctx;
    long long blocked_us;
    long long block_events;
} actor_t;

int sync_sem_wait(sem_t *s, actor_t *a, int kind, int buf);
int sync_mutex_lock(pthread_mutex_t *m, actor_t *a, int buf);
void sync_mutex_unlock(pthread_mutex_t *m, actor_t *a, int buf);

#endif