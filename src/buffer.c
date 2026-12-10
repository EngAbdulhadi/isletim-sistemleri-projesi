/* buffer.c - KISI 1: Sinirli tampon gerceklestirimi (TODO) */
#include <stdlib.h>
#include <string.h>
#include "buffer.h"

int buffer_init(buffer_t *b, const char *name, int capacity) {
    memset(b, 0, sizeof(*b));
    strncpy(b->name, name, sizeof(b->name) - 1);
    b->capacity = capacity;
    b->data = calloc((size_t)capacity, sizeof(int));
    /* TODO: mutex ve semaforlari baslat (empty = capacity, full = 0) */
    return b->data ? 0 : -1;
}

void buffer_destroy(buffer_t *b) { free(b->data); }

int buffer_put(buffer_t *b, int item, int thread_id) {
    (void)b; (void)item; (void)thread_id; /* TODO */
    return -1;
}

int buffer_get(buffer_t *b, int *item, int thread_id) {
    (void)b; (void)item; (void)thread_id; /* TODO */
    return -1;
}

int buffer_is_full(buffer_t *b)  { return b->count == b->capacity; }
int buffer_is_empty(buffer_t *b) { return b->count == 0; }
