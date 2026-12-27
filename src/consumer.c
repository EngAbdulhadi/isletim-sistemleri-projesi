// tuketici thread veri aliyor isliyor cikis tamponu varsa oraya da yaziyor
// nested 1 ise ve hem giris hem cikis varsa giris kilidi cikisa yazana kadar tutuluyor
#include "worker.h"
#include "utils.h"

void *consumer_main(void *arg) {
    worker_t *w = (worker_t *)arg;
    int kilit_tut = w->nested && w->in && w->out;

    while (ctx_running(w->actor.ctx)) {
        int deger = 0, doluluk = 0, r;

        // nested aciksa kilidi tutarak aliyor deadlock deneyi icin
        r = kilit_tut ? buffer_get_hold(w->in, &deger, &w->actor, &doluluk)
                      : buffer_get(w->in, &deger, &w->actor, &doluluk);
        if (r == SYNC_STOP) break;
        if (r == SYNC_ABORT) { w->aborted++; continue; }

        w->consumed++;

        sleep_ms(w->cfg->interval_ms); // islem suresi kadar bekle

        if (w->out) {
            r = buffer_put(w->out, deger, &w->actor, &doluluk);
            if (r == SYNC_OK) {
                w->produced++;
            } else if (r == SYNC_ABORT) {
                w->aborted++;
                log_msg(LOG_EVENTS, "%s: öğe %d atıldı, işlem iptal edildi (kilitlenme kurtarması)",
                        w->cfg->id, deger);
            }
            // cikis islemi bittigi icin giris kilidini simdi birakiyor
            if (kilit_tut) buffer_release(w->in, &w->actor);
            if (r == SYNC_STOP) break;
        }
    }
    return NULL;
}