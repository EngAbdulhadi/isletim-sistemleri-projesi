/* consumer.c - Tüketici (ve tüketici-üretici) iş parçacığı
 *
 * Döngü: tampondan öğe al -> interval_ms kadar işlem yap (sleep) -> varsa çıkış tamponuna ekle.
 * nested=1 ve hem giriş hem çıkış tamponu varsa, giriş tamponunun kilidi çıkışa yazılana kadar
 * TUTULUR. Bu, farklı sırada kilit alan thread'lerde döngüsel bekleme (deadlock) oluşturur. */
#include "worker.h"
#include "utils.h"

void *consumer_main(void *arg) {
    worker_t *w = (worker_t *)arg;
    int kilit_tut = w->nested && w->in && w->out;

    while (ctx_running(w->actor.ctx)) {
        int deger = 0, doluluk = 0, r;

        r = kilit_tut ? buffer_get_hold(w->in, &deger, &w->actor, &doluluk)
                      : buffer_get(w->in, &deger, &w->actor, &doluluk);
        if (r == SYNC_STOP)  break;
        if (r == SYNC_ABORT) { w->aborted++; continue; }

        w->consumed++;

        sleep_ms(w->cfg->interval_ms);               /* hesaplamayı simüle et */

        if (w->out) {
            r = buffer_put(w->out, deger, &w->actor, &doluluk);
            if (r == SYNC_OK) {
                w->produced++;
            } else if (r == SYNC_ABORT) {
                w->aborted++;
                log_msg(LOG_EVENTS, "%s: öğe %d atıldı, işlem iptal edildi (kilitlenme kurtarması)",
                        w->cfg->id, deger);
            }
            if (kilit_tut) buffer_release(w->in, &w->actor);   /* giriş kilidini şimdi bırak */
            if (r == SYNC_STOP) break;
        }
    }
    return NULL;
}
