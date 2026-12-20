/* sync.c - Senkronizasyon sarmalayıcılarının gerçekleştirimi */
#include <errno.h>
#include <time.h>
#include "sync.h"
#include "deadlock.h"
#include "utils.h"

#define POLL_MS 50   /* bekleme döngüsünde durma / iptal kontrol aralığı */

/* Şu andan itibaren ms milisaniye sonrasının mutlak zamanı (timedwait için) */
static void mutlak_zaman(struct timespec *ts, int ms) {
    clock_gettime(CLOCK_REALTIME, ts);
    ts->tv_sec  += ms / 1000;
    ts->tv_nsec += (long)(ms % 1000) * 1000000L;
    if (ts->tv_nsec >= 1000000000L) { ts->tv_sec++; ts->tv_nsec -= 1000000000L; }
}

/* Bekleyen thread'in durması / iptal edilmesi gerekip gerekmediğini söyler */
static int durum_kontrol(actor_t *a) {
    if (!ctx_running(a->ctx))        return SYNC_STOP;
    if (ctx_take_abort(a->ctx, a->tid)) return SYNC_ABORT;
    return SYNC_OK;
}

int sync_sem_wait(sem_t *s, actor_t *a, int kind, int buf) {
    /* Hızlı yol: beklemeye gerek yoksa hiçbir kayıt tutulmaz */
    if (sem_trywait(s) == 0) return SYNC_OK;

    /* Yavaş yol: bloke olunuyor */
    long long t0 = now_us();
    a->block_events++;
    (void)ctx_take_abort(a->ctx, a->tid);          /* eski bir iptal isteğini temizle */
    deadlock_wait_begin(a->tid, kind, buf);
    log_msg(LOG_SYNC, "%s bekliyor: %s tamponunda %s", deadlock_thread_name(a->tid),
            deadlock_buffer_name(buf), kind == WAIT_SPACE ? "boş yer yok (dolu)" : "veri yok (boş)");

    int sonuc;
    for (;;) {
        struct timespec ts;
        mutlak_zaman(&ts, POLL_MS);
        if (sem_timedwait(s, &ts) == 0) { sonuc = SYNC_OK; break; }
        sonuc = durum_kontrol(a);
        if (sonuc != SYNC_OK) break;
    }

    deadlock_wait_end(a->tid);
    a->blocked_us += now_us() - t0;
    return sonuc;
}

int sync_mutex_lock(pthread_mutex_t *m, actor_t *a, int buf) {
    int sonuc = SYNC_OK;
    if (pthread_mutex_trylock(m) != 0) {
        /* Kilit başkasında: bekleme kaydı açılır */
        long long t0 = now_us();
        a->block_events++;
        (void)ctx_take_abort(a->ctx, a->tid);
        deadlock_wait_begin(a->tid, WAIT_MUTEX, buf);
        log_msg(LOG_SYNC, "%s bekliyor: %s kilidi dolu", deadlock_thread_name(a->tid),
                deadlock_buffer_name(buf));

        for (;;) {
            struct timespec ts;
            mutlak_zaman(&ts, POLL_MS);
            if (pthread_mutex_timedlock(m, &ts) == 0) { sonuc = SYNC_OK; break; }
            sonuc = durum_kontrol(a);
            if (sonuc != SYNC_OK) break;
        }
        deadlock_wait_end(a->tid);
        a->blocked_us += now_us() - t0;
    }
    if (sonuc == SYNC_OK) {
        deadlock_mutex_acquired(a->tid, buf);      /* kilit sahibi kaydedilir */
        log_msg(LOG_SYNC, "%s, %s kilidini aldı", deadlock_thread_name(a->tid),
                deadlock_buffer_name(buf));
    }
    return sonuc;
}

void sync_mutex_unlock(pthread_mutex_t *m, actor_t *a, int buf) {
    /* Önce kayıt silinir, sonra gerçek kilit açılır: sıra, yeni sahibin kaydını ezmemeyi sağlar */
    deadlock_mutex_released(buf);
    log_msg(LOG_SYNC, "%s, %s kilidini bıraktı", deadlock_thread_name(a->tid),
            deadlock_buffer_name(buf));
    pthread_mutex_unlock(m);
}
