/* buffer.h - Sınırlı (bounded) tampon
 *
 * Dairesel dizi + 1 mutex (karşılıklı dışlama) + 2 sayaç semaforu:
 *   empty: boş yer sayısı (üretici bekler), full: dolu yer sayısı (tüketici bekler).
 * Tüm fonksiyonlar SYNC_OK / SYNC_STOP / SYNC_ABORT döndürür (bkz. sync.h).
 */
#ifndef BUFFER_H
#define BUFFER_H

#include <pthread.h>
#include <semaphore.h>
#include "sync.h"

typedef struct {
    int       value;
    long long enq_us;       /* tampona girdiği an (tamponda kalma süresi için) */
} item_t;

typedef struct {
    char            name[MAX_NAME];
    int             id;
    item_t         *data;
    int             capacity, head, tail, count;
    pthread_mutex_t mutex;
    sem_t           empty, full;

    /* İstatistikler (mutex altında güncellenir) */
    int             max_count;
    long long       total_put, total_get;
    long long       residence_us_sum;   /* öğelerin tamponda kaldığı toplam süre */
} buffer_t;

int  buffer_init(buffer_t *b, int id, const char *name, int capacity);
void buffer_destroy(buffer_t *b);

/* Tampon doluysa bekler. occ: ekleme sonrası doluluk (NULL olabilir). */
int  buffer_put(buffer_t *b, int value, actor_t *a, int *occ);

/* Tampon boşsa bekler. Öğe tampondan silinir. */
int  buffer_get(buffer_t *b, int *value, actor_t *a, int *occ);

/* buffer_get gibi, ama tamponun kilidi TUTULARAK döner (Deney 3'teki iç içe kilit için).
 * Çağıran, işi bitince buffer_release ile kilidi bırakmalıdır. */
int  buffer_get_hold(buffer_t *b, int *value, actor_t *a, int *occ);
void buffer_release(buffer_t *b, actor_t *a);

#endif
