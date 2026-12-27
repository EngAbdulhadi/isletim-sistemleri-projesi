#ifndef STATS_H
#define STATS_H

#include "worker.h"
#include "buffer.h"

typedef struct {
    double duration_s;
    long long produced, consumed;
    double throughput;
    double avg_block_ms;
    double avg_residence_ms;
    double total_blocked_s;
    double cpu_pct; // hesaplanamazsa -1
} summary_t;

void stats_compute(const worker_t *w, int n_workers, const buffer_t *b, int n_buffers,
                   double wall_s, summary_t *out);

void stats_print(const worker_t *w, int n_workers, const buffer_t *b, int n_buffers,
                 const summary_t *s, const char *config_name, int deadlocks, long first_deadlock_ms);

#endif