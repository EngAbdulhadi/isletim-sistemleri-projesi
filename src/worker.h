#ifndef WORKER_H
#define WORKER_H

#include <pthread.h>
#include "config.h"
#include "buffer.h"
#include "sync.h"

typedef struct {
    int tid;
    const thread_cfg_t *cfg;
    buffer_t *in;
    buffer_t *out;
    int nested; // 1 ise giris kilidini tutarken cikisa yaziyo
    actor_t actor;

    long long produced;
    long long consumed;
    long long aborted;
    pthread_t th;
} worker_t;

void *producer_main(void *arg);
void *consumer_main(void *arg);

#endif