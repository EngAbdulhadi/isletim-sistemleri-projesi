// config dosyasi okuyucu bosluk ve yorum satirlari yok sayiliyor
// desteklenenler A[22] t:20 P1>A A>C1 B>C3>A P1:2
// ek ayarlar nested:1 recover:1 detect:250
#ifndef CONFIG_H
#define CONFIG_H

#define MAX_BUFFERS 8
#define MAX_THREADS 64
#define MAX_NAME 16

typedef struct {
    char name[MAX_NAME];
    int size;
} buffer_cfg_t;

typedef struct {
    char id[MAX_NAME];
    char in_buf[MAX_NAME]; // bossa giris yok
    char out_buf[MAX_NAME]; // bossa cikis yok
    int interval_ms; // uretme veya isleme suresi
} thread_cfg_t;

typedef struct {
    buffer_cfg_t buffers[MAX_BUFFERS];
    int n_buffers;
    thread_cfg_t threads[MAX_THREADS];
    int n_threads;
    int duration_sec;
    int nested;
    int recover;
    int detect_ms;
} config_t;

// config okuyor hata olursa -1 donduruyor
int config_load(const char *path, config_t *cfg);

// tampon adindan index buluyor yoksa -1
int config_buffer_index(const config_t *cfg, const char *name);

// threadin rolunu yazi olarak donduruyor
const char *config_role_name(const thread_cfg_t *t);

#endif