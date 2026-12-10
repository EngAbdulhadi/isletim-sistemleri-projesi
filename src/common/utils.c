/* utils.c - Ortak yardimci fonksiyonlarin gerceklestirimi */
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <pthread.h>
#include "utils.h"

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
static long start_ms = -1;

static long raw_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

long now_ms(void) {
    if (start_ms < 0) start_ms = raw_ms();
    return raw_ms() - start_ms;
}

void sleep_ms(int ms) {
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

void log_msg(const char *fmt, ...) {
    va_list ap;
    pthread_mutex_lock(&log_mutex);
    printf("[%6ld ms] ", now_ms());
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
    fflush(stdout);
    pthread_mutex_unlock(&log_mutex);
}
