/* deadlock.h - Kilitlenme (deadlock) tespit ve kurtarma modülü
 *
 * Yöntem: Bekleme Grafiği (Wait-for Graph).
 *   - Bir thread tamponun KİLİDİNİ bekliyorsa, kilit sahibine bağlıdır.
 *   - Bir thread dolu tamponda YER bekliyorsa, o tamponun tüketicilerinden birine bağlıdır.
 *   - Bir thread boş tamponda VERİ bekliyorsa, o tamponun üreticilerinden birine bağlıdır.
 * Bloke olmuş thread kümesinde, her thread'in bağlı olduğu tüm thread'ler de bloke ise
 * bu küme kilitlenmiştir. Yanlış alarmı önlemek için aynı durum art arda iki denetimde
 * (aynı bekleme numaralarıyla) görülmelidir.
 */
#ifndef DEADLOCK_H
#define DEADLOCK_H

#include "sync.h"

/* Kurulum: thread/tampon sayısı, bağlam, kurtarma açık mı, denetim aralığı (ms) */
void deadlock_init(int n_threads, int n_buffers, run_ctx_t *ctx, int recover, int interval_ms);
void deadlock_register_buffer(int id, const char *name);
void deadlock_register_thread(int tid, const char *name, int in_buf, int out_buf);

/* Loglama için isim sorguları */
const char *deadlock_thread_name(int tid);
const char *deadlock_buffer_name(int buf);

/* sync.c tarafından çağrılan olay bildirimleri */
void deadlock_wait_begin(int tid, int kind, int buf);
void deadlock_wait_end(int tid);
void deadlock_mutex_acquired(int tid, int buf);
void deadlock_mutex_released(int buf);

/* İzleyici thread'i başlatır / durdurur (interval_ms = 0 ise başlatılmaz) */
int  deadlock_start(void);
void deadlock_stop(void);

/* Tespit edilen kilitlenme sayısı ve ilkinin zamanı (ms, yoksa -1) */
int  deadlock_count(void);
long deadlock_first_ms(void);

/* Döngüsel bekleme bulucu.
 * next[t]: t thread'inin beklediği thread (bekleme yoksa -1). n: thread sayısı.
 * Bir döngü bulursa üyelerini sırayla cycle[]'a yazar ve uzunluğunu döndürür;
 * yoksa 0 döndürür. (cycle[] en az n elemanlıdır.) */
int  deadlock_find_cycle(const int next[], int n, int cycle[]);

#endif
