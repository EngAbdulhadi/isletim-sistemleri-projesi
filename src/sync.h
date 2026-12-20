/* sync.h - Senkronizasyon sarmalayıcıları (mutex / semafor)
 *
 * Tüm bekleme işlemleri zaman aşımlı döngülerle yapılır (50 ms'de bir kontrol):
 *   - program bitince bekleyen thread'ler takılı kalmaz (SYNC_STOP),
 *   - kilitlenme kurtarmasında seçilen "kurban" bekleyişten çıkarılabilir (SYNC_ABORT).
 * Bekleme başladığında ve bittiğinde kilitlenme tespit modülüne bildirim yapılır.
 */
#ifndef SYNC_H
#define SYNC_H

#include <pthread.h>
#include <semaphore.h>
#include "config.h"

/* Dönüş kodları */
#define SYNC_OK     0
#define SYNC_STOP  -1    /* program sonlanıyor */
#define SYNC_ABORT -2    /* kilitlenme kurtarması: işlem iptal edilmeli */

/* Bir iş parçacığının neyi beklediği */
#define WAIT_NONE  0
#define WAIT_MUTEX 1     /* tamponun kilidini bekliyor */
#define WAIT_SPACE 2     /* tamponda boş yer bekliyor (tampon dolu) */
#define WAIT_ITEM  3     /* tamponda veri bekliyor (tampon boş)  */

/* Tüm thread'lerin paylaştığı çalışma bağlamı (atomik erişim) */
typedef struct {
    int running;                   /* 0 olunca herkes durur */
    int abort_req[MAX_THREADS];    /* kurban seçilen thread için 1 */
} run_ctx_t;

static inline int  ctx_running(run_ctx_t *c)           { return __atomic_load_n(&c->running, __ATOMIC_ACQUIRE); }
static inline void ctx_set_running(run_ctx_t *c, int v) { __atomic_store_n(&c->running, v, __ATOMIC_RELEASE); }
static inline void ctx_request_abort(run_ctx_t *c, int t) { __atomic_store_n(&c->abort_req[t], 1, __ATOMIC_RELEASE); }
static inline int  ctx_take_abort(run_ctx_t *c, int t)  { return __atomic_exchange_n(&c->abort_req[t], 0, __ATOMIC_ACQ_REL); }

/* Senkronizasyon işlemini yapan iş parçacığının kimliği ve sayaçları */
typedef struct {
    int         tid;
    run_ctx_t  *ctx;
    long long   blocked_us;     /* toplam bloke kalınan süre */
    long long   block_events;   /* kaç kez bloke olundu */
} actor_t;

/* Semaforu bekler. kind: WAIT_SPACE veya WAIT_ITEM. buf: tampon indeksi. */
int  sync_sem_wait(sem_t *s, actor_t *a, int kind, int buf);

/* Tamponun kilidini alır / bırakır (buf: tampon indeksi, loglama ve izleme için) */
int  sync_mutex_lock(pthread_mutex_t *m, actor_t *a, int buf);
void sync_mutex_unlock(pthread_mutex_t *m, actor_t *a, int buf);

#endif
