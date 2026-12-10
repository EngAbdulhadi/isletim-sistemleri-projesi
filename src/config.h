/* config.h - Yapilandirma dosyasi ayristiricisi (KISI 2) */
#ifndef CONFIG_H
#define CONFIG_H

#define MAX_BUFFERS 8
#define MAX_THREADS 64
#define MAX_NAME    16

/* Paylasilan tampon tanimi, ornek: A[22] */
typedef struct {
    char name[MAX_NAME];
    int  size;
} buffer_cfg_t;

/* Is parcacigi tanimi, ornek: B>C3>A ve C3:2 */
typedef struct {
    char id[MAX_NAME];       /* P1, C3 ...                       */
    char in_buf[MAX_NAME];   /* tukettigi tampon ("" = yok)      */
    char out_buf[MAX_NAME];  /* uretip koydugu tampon ("" = yok) */
    int  interval_ms;        /* uretme/tuketme suresi (ms)       */
} thread_cfg_t;

typedef struct {
    buffer_cfg_t buffers[MAX_BUFFERS];
    int          n_buffers;
    thread_cfg_t threads[MAX_THREADS];
    int          n_threads;
    int          duration_sec;   /* t:20 */
} config_t;

/* Dosyayi okur. Basarili ise 0, hata ise -1 doner. */
int config_load(const char *path, config_t *cfg);

#endif
