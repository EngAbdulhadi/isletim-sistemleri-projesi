// uretici thread surekli yeni sayi uretip cikis tamponuna ekliyor
#include "worker.h"
#include "utils.h"

void *producer_main(void *arg) {
    worker_t *w = (worker_t *)arg;
    int sayac = 0;

    while (ctx_running(w->actor.ctx)) {
        sleep_ms(w->cfg->interval_ms); // uretim arasi bekle
        if (!ctx_running(w->actor.ctx)) break;

        // her threadin sayisi ayri olsun diye tid kullaniyoruz
        int deger = w->tid * 100000 + (++sayac);
        int doluluk = 0;
        // tampon doluysa buffer_put icinde bekliyor
        int r = buffer_put(w->out, deger, &w->actor, &doluluk);

        if (r == SYNC_OK) {
            w->produced++;
        } else if (r == SYNC_ABORT) {
            // kurtarma icin islem iptal edildiyse sayaci artir
            w->aborted++;
            log_msg(LOG_EVENTS, "%s: ekleme işlemi iptal edildi (kilitlenme kurtarması)", w->cfg->id);
        } else {
            break; // stop geldi cik
        }
    }
    return NULL;
}