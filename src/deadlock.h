/* deadlock.h - Kilitlenme tespit modulu arayuzu (KISI 3) */
#ifndef DEADLOCK_H
#define DEADLOCK_H

/* Izleme baslatma/durdurma (arka planda periyodik kontrol eder) */
int  deadlock_start(int max_threads, int max_resources, int interval_ms);
void deadlock_stop(void);

/* Kilit alma/birakma olaylari - KISI 1 bunlari senkronizasyon kodunda cagirir */
void deadlock_on_wait(int thread_id, int resource_id);     /* kaynagi bekliyor  */
void deadlock_on_acquire(int thread_id, int resource_id);  /* kaynagi aldi      */
void deadlock_on_release(int thread_id, int resource_id);  /* kaynagi biraktı   */

/* Wait-for graph'ta dongu varsa 1, yoksa 0 doner */
int  deadlock_detect(void);

#endif
