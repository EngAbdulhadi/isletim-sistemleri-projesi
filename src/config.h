/* config.h - Yapılandırma dosyası ayrıştırıcısı
 *
 * Desteklenen satırlar (boşluklar ve // veya # sonrası yorumlar yok sayılır):
 *   A[22]       A tamponu, kapasite 22
 *   t:20        çalışma süresi (sn)
 *   P1>A        P1 üreticisi A'ya üretir
 *   A>C1        C1 tüketicisi A'dan tüketir
 *   B>C3>A      C3, B'den tüketir ve A'ya üretir
 *   P1:2        P1'in aralığı / süresi (ms)
 * İsteğe bağlı ek anahtarlar:
 *   nested:1    tüketici-üretici, giriş tamponunun kilidini tutarak çıkışa yazar
 *               (kilitlenmeyi yapay olarak oluşturmak için - Deney 3)
 *   recover:1   kilitlenme bulununca bir kurban iş parçacığı geri alınır
 *   detect:N    kilitlenme denetim aralığı (ms), 0 = kapalı (varsayılan 250)
 */
#ifndef CONFIG_H
#define CONFIG_H

#define MAX_BUFFERS 8
#define MAX_THREADS 64
#define MAX_NAME    16

typedef struct {
    char name[MAX_NAME];
    int  size;
} buffer_cfg_t;

typedef struct {
    char id[MAX_NAME];       /* P1, C3 ...                        */
    char in_buf[MAX_NAME];   /* tükettiği tampon ("" = yok)       */
    char out_buf[MAX_NAME];  /* ürettiği tampon ("" = yok)        */
    int  interval_ms;        /* üretme / işleme süresi (ms)       */
} thread_cfg_t;

typedef struct {
    buffer_cfg_t buffers[MAX_BUFFERS];
    int          n_buffers;
    thread_cfg_t threads[MAX_THREADS];
    int          n_threads;
    int          duration_sec;   /* t:20                          */
    int          nested;         /* nested:1                      */
    int          recover;        /* recover:1                     */
    int          detect_ms;      /* detect:250                    */
} config_t;

/* Dosyayı okur. Başarılıysa 0, hata varsa mesaj yazıp -1 döner. */
int config_load(const char *path, config_t *cfg);

/* Tampon adından indeksini bulur (yoksa -1) */
int config_buffer_index(const config_t *cfg, const char *name);

/* "Üretici", "Tüketici" veya "Tüketici-Üretici" */
const char *config_role_name(const thread_cfg_t *t);

#endif
