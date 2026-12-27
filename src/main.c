// program girisi argumanlari okuyup tamponlari ve threadleri baslatiyor
// -l log seviyesi 0 1 2 -t sureyi degistirmek icin
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "buffer.h"
#include "worker.h"
#include "deadlock.h"
#include "stats.h"
#include "utils.h"

static buffer_t bufs[MAX_BUFFERS];
static worker_t workers[MAX_THREADS];
static run_ctx_t ctx;

static void kullanim(const char *prog) {
    fprintf(stderr, "Kullanım: %s <yapılandırma dosyası> [-l 0|1|2] [-t saniye]\n", prog);
}

// dosya yolundan sadece adi alip uzantiyi siliyor
static void temel_ad(const char *yol, char *out, size_t n) {
    const char *s = strrchr(yol, '/');
    const char *b = strrchr(yol, '\\');
    if (b && (!s || b > s)) s = b;
    strncpy(out, s ? s + 1 : yol, n - 1);
    out[n - 1] = '\0';
    char *nokta = strrchr(out, '.');
    if (nokta) *nokta = '\0';
}

int main(int argc, char **argv) {
    const char *yol = NULL;
    int sure_override = 0;

    // komut satiri argumanlarini kontrol ediyor
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-l") == 0 && i + 1 < argc) log_set_level(atoi(argv[++i]));
        else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) sure_override = atoi(argv[++i]);
        else if (argv[i][0] != '-' && !yol) yol = argv[i];
        else { kullanim(argv[0]); return 1; }
    }
    if (!yol) { kullanim(argv[0]); return 1; }

    utils_init();

    // config dosyasini yukle -t verildiyse sureyi ez
    config_t cfg;
    if (config_load(yol, &cfg) != 0) return 1;
    if (sure_override > 0) cfg.duration_sec = sure_override;

    char ad[64];
    temel_ad(yol, ad, sizeof ad);

    // tamponlari olusturuyor
    for (int i = 0; i < cfg.n_buffers; i++) {
        if (buffer_init(&bufs[i], i, cfg.buffers[i].name, cfg.buffers[i].size) != 0) {
            fprintf(stderr, "Bellek hatası\n");
            return 1;
        }
    }

    // deadlock modulunu hazirliyor ve tampon adlarini kaydediyor
    ctx_set_running(&ctx, 1);
    deadlock_init(cfg.n_threads, cfg.n_buffers, &ctx, cfg.recover, cfg.detect_ms);
    for (int i = 0; i < cfg.n_buffers; i++) deadlock_register_buffer(i, cfg.buffers[i].name);

    // her thread icin giris cikis tamponlarini bagliyor
    for (int i = 0; i < cfg.n_threads; i++) {
        const thread_cfg_t *tc = &cfg.threads[i];
        int gi = tc->in_buf[0] ? config_buffer_index(&cfg, tc->in_buf) : -1;
        int ci = tc->out_buf[0] ? config_buffer_index(&cfg, tc->out_buf) : -1;

        worker_t *w = &workers[i];
        memset(w, 0, sizeof *w);
        w->tid = i;
        w->cfg = tc;
        w->in = gi >= 0 ? &bufs[gi] : NULL;
        w->out = ci >= 0 ? &bufs[ci] : NULL;
        w->nested = cfg.nested;
        w->actor.tid = i;
        w->actor.ctx = &ctx;
        deadlock_register_thread(i, tc->id, gi, ci);
    }

    log_msg(LOG_QUIET, "Başlıyor: %s | %d tampon, %d iş parçacığı, süre %d sn | nested=%d recover=%d",
            ad, cfg.n_buffers, cfg.n_threads, cfg.duration_sec, cfg.nested, cfg.recover);

    // izleyiciyi ve tum worker threadleri baslatiyor
    long long baslangic = now_us();
    deadlock_start();
    for (int i = 0; i < cfg.n_threads; i++) {
        void *(*fn)(void *) = workers[i].in ? consumer_main : producer_main;
        if (pthread_create(&workers[i].th, NULL, fn, &workers[i]) != 0) {
            fprintf(stderr, "pthread_create hatası\n");
            return 1;
        }
    }

    sleep_ms(cfg.duration_sec * 1000); // t saniye calisiyor

    // once izleyiciyi sonra diger threadleri durduruyor
    deadlock_stop();
    ctx_set_running(&ctx, 0);
    for (int i = 0; i < cfg.n_threads; i++) pthread_join(workers[i].th, NULL);
    double gercek_sure = (double)(now_us() - baslangic) / 1e6;

    // sonuclari hesaplayip ekrana yaziyor
    summary_t ozet;
    stats_compute(workers, cfg.n_threads, bufs, cfg.n_buffers, gercek_sure, &ozet);
    stats_print(workers, cfg.n_threads, bufs, cfg.n_buffers, &ozet, ad,
                deadlock_count(), deadlock_first_ms());

    // cikarken tamponlari temizliyor
    for (int i = 0; i < cfg.n_buffers; i++) buffer_destroy(&bufs[i]);
    return 0;
}