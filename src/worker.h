/* worker.h - Üretici / tüketici iş parçacıklarının ortak yapısı */
#ifndef WORKER_H
#define WORKER_H

#include <pthread.h>
#include "config.h"
#include "buffer.h"
#include "sync.h"

typedef struct {
    int                 tid;      /* iş parçacığı numarası (config sırası)          */
    const thread_cfg_t *cfg;
    buffer_t           *in;       /* tükettiği tampon, yoksa NULL                   */
    buffer_t           *out;      /* ürettiği tampon, yoksa NULL                    */
    int                 nested;   /* 1: giriş kilidini tutarak çıkışa yazar          */
    actor_t             actor;    /* senkronizasyon kimliği ve bloke süre sayaçları  */

    long long           produced; /* tampona eklenen öğe sayısı                     */
    long long           consumed; /* tampondan alınan öğe sayısı                    */
    long long           aborted;  /* kilitlenme kurtarmasında iptal edilen işlemler  */
    pthread_t           th;
} worker_t;

/* Yalnızca üretir */
void *producer_main(void *arg);

/* Tüketir; çıkış tamponu tanımlıysa işleyip oraya da üretir */
void *consumer_main(void *arg);

#endif
