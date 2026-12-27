// sinirli tampon dairesel dizi 1 mutex ve empty full semaforlari kullaniyor
#ifndef BUFFER_H
#define BUFFER_H

#include <pthread.h>
#include <semaphore.h>
#include "sync.h"

typedef struct {
    int value;
    long long enq_us; // tamponda ne kadar kaldigini olcmek icin
} item_t;

typedef struct {
    char name[MAX_NAME];
    int id;
    item_t *data;
    int capacity, head, tail, count;
    pthread_mutex_t mutex;
    sem_t empty, full;

    // istatistikler mutex icinde guncelleniyor
    int max_count;
    long long total_put, total_get;
    long long residence_us_sum;
} buffer_t;

int buffer_init(buffer_t *b, int id, const char *name, int capacity);
void buffer_destroy(buffer_t *b);

// doluysa bekliyor occ null olabilir
int buffer_put(buffer_t *b, int value, actor_t *a, int *occ);
// bossa bekliyor ogeyi tampondan aliyor
int buffer_get(buffer_t *b, int *value, actor_t *a, int *occ);

// buffer_get gibi ama kilidi tutuyor is bitince buffer_release cagirilmali
int buffer_get_hold(buffer_t *b, int *value, actor_t *a, int *occ);
void buffer_release(buffer_t *b, actor_t *a);

#endif