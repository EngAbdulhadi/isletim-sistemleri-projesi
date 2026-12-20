/* utils.c - Ortak yardımcıların gerçekleştirimi */
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <pthread.h>
#include "utils.h"

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
static long long start_us = 0;
static int log_level = LOG_EVENTS;

/* Monotonic saatten ham mikrosaniye değeri */
static long long raw_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
}

void utils_init(void)  { start_us = raw_us(); }
long long now_us(void) { return raw_us() - start_us; }
long now_ms(void)      { return (long)(now_us() / 1000); }

void sleep_ms(int ms) {
    struct timespec ts;
    ts.tv_sec  = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

void log_set_level(int level) { log_level = level; }
int  log_get_level(void)      { return log_level; }

void log_msg(int level, const char *fmt, ...) {
    if (level > log_level) return;

    /* Satırların birbirine karışmaması için tek bir mutex ile yazdırılır */
    pthread_mutex_lock(&log_mutex);
    printf("[%7ld ms] ", now_ms());
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
    if (level == LOG_QUIET) fflush(stdout);   /* önemli mesajlar hemen görünsün */
    pthread_mutex_unlock(&log_mutex);
}
