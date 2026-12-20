/* stats.h - Performans metrikleri ve özet çıktısı */
#ifndef STATS_H
#define STATS_H

#include "worker.h"
#include "buffer.h"

typedef struct {
    double    duration_s;          /* gerçek çalışma süresi (sn)                          */
    long long produced, consumed;  /* toplam üretilen / tüketilen öğe                     */
    double    throughput;          /* verim: tüketilen öğe / sn                           */
    double    avg_block_ms;        /* işlem başına ortalama bloke olma süresi (ms)        */
    double    avg_residence_ms;    /* bir öğenin tamponda ortalama kalma süresi (ms)      */
    double    total_blocked_s;     /* tüm thread'lerin toplam bloke süresi (sn)           */
    double    cpu_pct;             /* CPU kullanımı % (hesaplanamadıysa < 0)              */
} summary_t;

/* Thread ve tampon sayaçlarından metrikleri hesaplar */
void stats_compute(const worker_t *w, int n_workers, const buffer_t *b, int n_buffers,
                   double wall_s, summary_t *out);

/* Özet tabloları ve makine tarafından okunabilir SUMMARY satırını yazdırır */
void stats_print(const worker_t *w, int n_workers, const buffer_t *b, int n_buffers,
                 const summary_t *s, const char *config_name, int deadlocks, long first_deadlock_ms);

#endif
