// deadlock tespit ve kurtarma modulu bekleme grafigi kullaniyor
// mutex bekliyorsa sahibine dolu yer bekliyorsa tuketicilere veri bekliyorsa ureticilere bakiyor
// yanlis alarm olmasin diye ayni durum iki kez ust uste gorulmeli
#ifndef DEADLOCK_H
#define DEADLOCK_H

#include "sync.h"

// kurulum ve isim kaydetme
void deadlock_init(int n_threads, int n_buffers, run_ctx_t *ctx, int recover, int interval_ms);
void deadlock_register_buffer(int id, const char *name);
void deadlock_register_thread(int tid, const char *name, int in_buf, int out_buf);

// loglarda kullanmak icin isimler
const char *deadlock_thread_name(int tid);
const char *deadlock_buffer_name(int buf);

// sync tarafinin cagirdigi bekleme ve kilit bildirimleri
void deadlock_wait_begin(int tid, int kind, int buf);
void deadlock_wait_end(int tid);
void deadlock_mutex_acquired(int tid, int buf);
void deadlock_mutex_released(int buf);

// izleyici thread baslatma ve durdurma interval_ms 0 ise acilmiyor
int deadlock_start(void);
void deadlock_stop(void);

// kilitlenme sayisi ve ilkinin zamani ms yoksa -1
int deadlock_count(void);
long deadlock_first_ms(void);

// dongu bulursa cycle dizisine yazip uzunluk donduruyor yoksa 0
int deadlock_find_cycle(const int next[], int n, int cycle[]);

#endif