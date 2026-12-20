/* producer.c - Üretici iş parçacığı
 * Her interval_ms milisaniyede bir tamsayı üretir ve çıkış tamponuna ekler.
 * Tampon doluysa buffer_put içinde bekler. */
#include "worker.h"
#include "utils.h"

void *producer_main(void *arg) {
    worker_t *w = (worker_t *)arg;
    int sayac = 0;

    while (ctx_running(w->actor.ctx)) {
        sleep_ms(w->cfg->interval_ms);               /* üretim aralığı */
        if (!ctx_running(w->actor.ctx)) break;

        int deger = w->tid * 100000 + (++sayac);     /* her thread'in değerleri ayrışsın */
        int doluluk = 0;
        int r = buffer_put(w->out, deger, &w->actor, &doluluk);

        if (r == SYNC_OK) {
            w->produced++;
        } else if (r == SYNC_ABORT) {
            w->aborted++;
            log_msg(LOG_EVENTS, "%s: ekleme işlemi iptal edildi (kilitlenme kurtarması)", w->cfg->id);
        } else {
            break;                                   /* SYNC_STOP */
        }
    }
    return NULL;
}
