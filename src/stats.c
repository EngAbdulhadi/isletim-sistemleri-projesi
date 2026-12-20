/* stats.c - Performans metrikleri */
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include "stats.h"
#include "config.h"

/* >>> KULLANICI_PARCASI_2 BASLA: Metriklerin hesaplanması */
void stats_compute(const worker_t *w, int n_workers, const buffer_t *b, int n_buffers,
                   double wall_s, summary_t *out) {
    memset(out, 0, sizeof *out);
    out->duration_s = wall_s;

    long long blocked_us = 0, islem = 0;
    for (int i = 0; i < n_workers; i++) {
        out->produced += w[i].produced;
        out->consumed += w[i].consumed;
        blocked_us    += w[i].actor.blocked_us;
        islem         += w[i].produced + w[i].consumed;
    }

    long long toplam_cikis = 0, kalma_us = 0;
    for (int i = 0; i < n_buffers; i++) {
        toplam_cikis += b[i].total_get;
        kalma_us     += b[i].residence_us_sum;
    }

    out->throughput       = wall_s > 0 ? (double)out->consumed / wall_s : 0;
    out->avg_block_ms     = islem > 0 ? (double)blocked_us / 1000.0 / (double)islem : 0;
    out->avg_residence_ms = toplam_cikis > 0 ? (double)kalma_us / 1000.0 / (double)toplam_cikis : 0;
    out->total_blocked_s  = (double)blocked_us / 1e6;

    /* CPU kullanımı = (kullanıcı + sistem CPU süresi) / gerçek süre. Çok çekirdekte %100'ü aşabilir. */
    struct rusage ru;
    out->cpu_pct = -1;
    if (getrusage(RUSAGE_SELF, &ru) == 0 && wall_s > 0) {
        double cpu = (double)ru.ru_utime.tv_sec + ru.ru_utime.tv_usec / 1e6 +
                     (double)ru.ru_stime.tv_sec + ru.ru_stime.tv_usec / 1e6;
        out->cpu_pct = 100.0 * cpu / wall_s;
    }
}
/* <<< KULLANICI_PARCASI_2 BITIS */

void stats_print(const worker_t *w, int n_workers, const buffer_t *b, int n_buffers,
                 const summary_t *s, const char *config_name, int deadlocks, long first_deadlock_ms) {
    printf("\n======================== ÖZET ========================\n");
    printf("Yapılandırma           : %s\n", config_name);
    printf("Süre                   : %.2f sn\n", s->duration_s);
    printf("Üretilen / Tüketilen   : %lld / %lld\n", s->produced, s->consumed);
    printf("Verim (throughput)     : %.1f öğe/sn\n", s->throughput);
    printf("Ort. bloke süresi      : %.3f ms/işlem\n", s->avg_block_ms);
    printf("Ort. tamponda kalma    : %.3f ms\n", s->avg_residence_ms);
    printf("Toplam bloke süre      : %.2f sn (tüm thread'ler)\n", s->total_blocked_s);
    if (s->cpu_pct >= 0) printf("CPU kullanımı          : %.1f %%\n", s->cpu_pct);
    else                 printf("CPU kullanımı          : n/a\n");
    printf("Kilitlenme sayısı      : %d", deadlocks);
    if (deadlocks > 0) printf(" (ilki %ld ms'de)", first_deadlock_ms);
    printf("\n");

    printf("\nİş parçacıkları:\n");
    printf("  %-5s %-17s %9s %9s %7s %12s %10s\n", "ID", "Rol", "Üretilen", "Tüketilen",
           "İptal", "Bloke (ms)", "Bloke say.");
    for (int i = 0; i < n_workers; i++)
        printf("  %-5s %-17s %9lld %9lld %7lld %12.1f %10lld\n", w[i].cfg->id,
               config_role_name(w[i].cfg), w[i].produced, w[i].consumed, w[i].aborted,
               (double)w[i].actor.blocked_us / 1000.0, w[i].actor.block_events);

    printf("\nTamponlar:\n");
    printf("  %-5s %8s %10s %10s %10s %10s\n", "Ad", "Kapasite", "Maks dol.", "Son dol.", "Eklenen", "Alınan");
    for (int i = 0; i < n_buffers; i++)
        printf("  %-5s %8d %10d %10d %10lld %10lld\n", b[i].name, b[i].capacity, b[i].max_count,
               b[i].count, b[i].total_put, b[i].total_get);

    /* Betik tarafından okunan tek satırlık özet */
    printf("\nSUMMARY config=%s duration_s=%.2f produced=%lld consumed=%lld throughput=%.1f "
           "avg_block_ms=%.3f avg_residence_ms=%.3f total_blocked_s=%.2f deadlocks=%d first_deadlock_ms=%ld",
           config_name, s->duration_s, s->produced, s->consumed, s->throughput, s->avg_block_ms,
           s->avg_residence_ms, s->total_blocked_s, deadlocks, deadlocks > 0 ? first_deadlock_ms : -1L);
    if (s->cpu_pct >= 0) printf(" cpu_pct=%.1f\n", s->cpu_pct);
    else                 printf(" cpu_pct=NA\n");
    printf("======================================================\n");
}
