/* producer.h - Uretici/Tuketici is parcacigi arayuzu (KISI 2) */
#ifndef PRODUCER_H
#define PRODUCER_H
#include "config.h"
#include "buffer.h"

/* pthread_create ile kullanilacak thread govdeleri; arg = thread_args_t* */
typedef struct {
    int           index;      /* thread numarasi (deadlock izleme icin) */
    thread_cfg_t *cfg;
    buffer_t     *in;         /* NULL ise uretici         */
    buffer_t     *out;        /* NULL ise sadece tuketici */
    volatile int *running;    /* 0 olunca thread biter    */
} thread_args_t;

void *producer_main(void *arg);   /* sadece uretir        */
void *consumer_main(void *arg);   /* tuketir (+ uretebilir) */

#endif
