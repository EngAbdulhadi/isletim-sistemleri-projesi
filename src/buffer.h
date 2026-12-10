/* buffer.h - Sinirli tampon (bounded buffer) arayuzu (KISI 1) */
#ifndef BUFFER_H
#define BUFFER_H

#include <pthread.h>
#include <semaphore.h>

typedef struct {
    char            name[16];
    int            *data;      /* dairesel dizi          */
    int             capacity;
    int             head, tail, count;
    pthread_mutex_t mutex;     /* karsilikli dislama     */
    sem_t           empty;     /* bos yer sayisi         */
    sem_t           full;      /* dolu yer sayisi        */
} buffer_t;

int  buffer_init(buffer_t *b, const char *name, int capacity);
void buffer_destroy(buffer_t *b);
/* Dolu ise bekler. thread_id loglama ve deadlock izleme icindir. */
int  buffer_put(buffer_t *b, int item, int thread_id);
/* Bos ise bekler. */
int  buffer_get(buffer_t *b, int *item, int thread_id);
int  buffer_is_full(buffer_t *b);
int  buffer_is_empty(buffer_t *b);

#endif
