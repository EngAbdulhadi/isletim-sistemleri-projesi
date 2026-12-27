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
    sem_init(&b->empty, 0, (unsigned)capacity); // basta tamamen bos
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

// mutex tutuluyor ve bos yer ayrilmis olmali
static void put_locked(buffer_t *b, int value) {
    b->data[b->tail].value = value;
    b->data[b->tail].enq_us = now_us();
    b->tail = (b->tail + 1) % b->capacity;
    b->count++;
    if (b->count > b->max_count) b->max_count = b->count;
    b->total_put++;
}

// mutex tutuluyor ve dolu yer ayrilmis olmali
static int get_locked(buffer_t *b) {
    item_t it = b->data[b->head];
    b->head = (b->head + 1) % b->capacity;
    b->count--;
    b->total_get++;
    b->residence_us_sum += now_us() - it.enq_us;
    return it.value;
}

int buffer_put(buffer_t *b, int value, actor_t *a, int *occ) {
    int r = sync_sem_wait(&b->empty, a, WAIT_SPACE, b->id); // bos yer ayiriyor
    if (r != SYNC_OK) return r;
    r = sync_mutex_lock(&b->mutex, a, b->id);
    if (r != SYNC_OK) { sem_post(&b->empty); return r; } // kilit olmadiysa yeri geri veriyor
    put_locked(b, value);
    if (occ) *occ = b->count;
    // sira karismasin diye logu mutex icinde yaziyor
    log_msg(LOG_EVENTS, "%s üretti: %d -> %s [%d/%d]", deadlock_thread_name(a->tid), value,
            b->name, b->count, b->capacity);
    sync_mutex_unlock(&b->mutex, a, b->id);
    sem_post(&b->full); // tuketiciye haber veriyor
    return SYNC_OK;
}

int buffer_get_hold(buffer_t *b, int *value, actor_t *a, int *occ) {
    int r = sync_sem_wait(&b->full, a, WAIT_ITEM, b->id); // dolu yer ayiriyor
    if (r != SYNC_OK) return r;
    r = sync_mutex_lock(&b->mutex, a, b->id);
    if (r != SYNC_OK) { sem_post(&b->full); return r; }
    *value = get_locked(b);
    if (occ) *occ = b->count;
    log_msg(LOG_EVENTS, "%s tüketti: %d <- %s [%d/%d]", deadlock_thread_name(a->tid), *value,
            b->name, b->count, b->capacity);
    sem_post(&b->empty); // yer acildi ama kilit bizde kaliyor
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