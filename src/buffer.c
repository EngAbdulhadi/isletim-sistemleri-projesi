/* buffer.c - Sınırlı tamponun gerçekleştirimi */
#include <stdlib.h>
#include <string.h>
#include "buffer.h"
#include "utils.h"
#include "deadlock.h"

int buffer_init(buffer_t *b, int id, const char *name, int capacity) {
    memset(b, 0, sizeof *b);
    strncpy(b->name, name, sizeof b->name - 1);
    b->id = id;
    b->capacity = capacity;
    b->data = calloc((size_t)capacity, sizeof(item_t));
    if (!b->data) return -1;
    pthread_mutex_init(&b->mutex, NULL);
    sem_init(&b->empty, 0, (unsigned)capacity);   /* başta tamamen boş */
    sem_init(&b->full, 0, 0);
    return 0;
}

void buffer_destroy(buffer_t *b) {
    sem_destroy(&b->empty);
    sem_destroy(&b->full);
    pthread_mutex_destroy(&b->mutex);
    free(b->data);
    b->data = NULL;
}

/* Kritik bölge: çağıran mutex'i tutuyor ve boş yer ayırmış olmalı */
static void put_locked(buffer_t *b, int value) {
    b->data[b->tail].value  = value;
    b->data[b->tail].enq_us = now_us();
    b->tail = (b->tail + 1) % b->capacity;
    b->count++;
    if (b->count > b->max_count) b->max_count = b->count;
    b->total_put++;
}

/* Kritik bölge: çağıran mutex'i tutuyor ve dolu yer ayırmış olmalı */
static int get_locked(buffer_t *b) {
    item_t it = b->data[b->head];
    b->head = (b->head + 1) % b->capacity;
    b->count--;
    b->total_get++;
    b->residence_us_sum += now_us() - it.enq_us;
    return it.value;
}

int buffer_put(buffer_t *b, int value, actor_t *a, int *occ) {
    int r = sync_sem_wait(&b->empty, a, WAIT_SPACE, b->id);   /* boş yer ayır */
    if (r != SYNC_OK) return r;
    r = sync_mutex_lock(&b->mutex, a, b->id);
    if (r != SYNC_OK) { sem_post(&b->empty); return r; }     /* ayrılan yeri geri ver */
    put_locked(b, value);
    if (occ) *occ = b->count;
    /* Olay kritik bölge içinde loglanır: log sırası gerçek işlem sırasıyla aynı olur */
    log_msg(LOG_EVENTS, "%s üretti: %d -> %s [%d/%d]", deadlock_thread_name(a->tid), value,
            b->name, b->count, b->capacity);
    sync_mutex_unlock(&b->mutex, a, b->id);
    sem_post(&b->full);                                       /* tüketiciye haber ver */
    return SYNC_OK;
}

int buffer_get_hold(buffer_t *b, int *value, actor_t *a, int *occ) {
    int r = sync_sem_wait(&b->full, a, WAIT_ITEM, b->id);     /* dolu yer ayır */
    if (r != SYNC_OK) return r;
    r = sync_mutex_lock(&b->mutex, a, b->id);
    if (r != SYNC_OK) { sem_post(&b->full); return r; }
    *value = get_locked(b);
    if (occ) *occ = b->count;
    log_msg(LOG_EVENTS, "%s tüketti: %d <- %s [%d/%d]", deadlock_thread_name(a->tid), *value,
            b->name, b->count, b->capacity);
    sem_post(&b->empty);                                      /* yer boşaldı (kilit hâlâ bizde) */
    return SYNC_OK;
}

void buffer_release(buffer_t *b, actor_t *a) {
    sync_mutex_unlock(&b->mutex, a, b->id);
}

int buffer_get(buffer_t *b, int *value, actor_t *a, int *occ) {
    int r = buffer_get_hold(b, value, a, occ);
    if (r != SYNC_OK) return r;
    buffer_release(b, a);
    return SYNC_OK;
}
