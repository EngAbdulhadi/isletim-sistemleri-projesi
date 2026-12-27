#ifndef PRODUCER_H
#define PRODUCER_H
#include "config.h"
#include "buffer.h"

typedef struct {
    int index;
    thread_cfg_t *cfg;
    buffer_t *in;
    buffer_t *out;
    volatile int *running;
} thread_args_t;

void *producer_main(void *arg);
void *consumer_main(void *arg);

#endif