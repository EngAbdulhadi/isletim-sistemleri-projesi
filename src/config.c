/* config.c - Yapılandırma dosyası ayrıştırıcısı
 * Üç geçişte okunur: (1) tamponlar, (2) akış satırları, (3) anahtar:değer satırları.
 * Böylece satır sırası önemli olmaz (ör. P1>A, A[22] satırından önce gelebilir). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "config.h"

#define MAX_LINES 512
#define LINE_LEN  128

static int hata(int satir, const char *mesaj) {
    fprintf(stderr, "Yapılandırma hatası (satır %d): %s\n", satir, mesaj);
    return -1;
}

/* Yorumu keser ve satırdaki tüm boşlukları siler ("P1 > A" -> "P1>A") */
static void temizle(char *s) {
    char *c = strstr(s, "//");
    if (c) *c = '\0';
    c = strchr(s, '#');
    if (c) *c = '\0';
    char *w = s;
    for (char *r = s; *r; r++)
        if (!isspace((unsigned char)*r)) *w++ = *r;
    *w = '\0';
}

/* Negatif olmayan tamsayı okur; hata varsa -1 döner */
static int sayi(const char *s, int *out) {
    if (!*s) return -1;
    char *end;
    long v = strtol(s, &end, 10);
    if (*end != '\0' || v < 0 || v > 1000000) return -1;
    *out = (int)v;
    return 0;
}

int config_buffer_index(const config_t *cfg, const char *name) {
    for (int i = 0; i < cfg->n_buffers; i++)
        if (strcmp(cfg->buffers[i].name, name) == 0) return i;
    return -1;
}

static int thread_index(const config_t *cfg, const char *id) {
    for (int i = 0; i < cfg->n_threads; i++)
        if (strcmp(cfg->threads[i].id, id) == 0) return i;
    return -1;
}

const char *config_role_name(const thread_cfg_t *t) {
    if (t->in_buf[0] && t->out_buf[0]) return "Tüketici-Üretici";
    if (t->in_buf[0])                  return "Tüketici";
    return "Üretici";
}

/* "A[22]" satırı */
static int tampon_satiri(config_t *cfg, const char *s, int satir) {
    const char *lb = strchr(s, '[');
    size_t n = strlen(s);
    if (!lb || lb == s || s[n - 1] != ']')
        return hata(satir, "tampon tanımı 'A[22]' biçiminde olmalı");

    size_t ad_len = (size_t)(lb - s);
    size_t sz_len = n - ad_len - 2;              /* '[' ve ']' çıkarılır */
    char ad[MAX_NAME], sz[16];
    if (ad_len >= MAX_NAME) return hata(satir, "tampon adı çok uzun");
    if (sz_len == 0 || sz_len >= sizeof sz) return hata(satir, "tampon boyutu geçersiz");
    memcpy(ad, s, ad_len);  ad[ad_len] = '\0';
    memcpy(sz, lb + 1, sz_len);  sz[sz_len] = '\0';

    int boyut;
    if (sayi(sz, &boyut) != 0 || boyut < 1) return hata(satir, "tampon boyutu pozitif bir sayı olmalı");
    if (config_buffer_index(cfg, ad) >= 0)  return hata(satir, "tampon iki kez tanımlanmış");
    if (cfg->n_buffers >= MAX_BUFFERS)      return hata(satir, "çok fazla tampon");

    strcpy(cfg->buffers[cfg->n_buffers].name, ad);
    cfg->buffers[cfg->n_buffers].size = boyut;
    cfg->n_buffers++;
    return 0;
}

/* "P1>A", "A>C1" ve "B>C3>A" satırları */
static int akis_satiri(config_t *cfg, const char *s, int satir) {
    size_t n = strlen(s);
    if (s[0] == '>' || s[n - 1] == '>' || strstr(s, ">>"))
        return hata(satir, "akış satırı geçersiz");

    char kopya[LINE_LEN];
    if (n >= sizeof kopya) return hata(satir, "akış satırı çok uzun");
    memcpy(kopya, s, n + 1);

    char *tok[4];
    int nt = 0;
    for (char *p = strtok(kopya, ">"); p && nt < 4; p = strtok(NULL, ">")) {
        if (strlen(p) >= MAX_NAME) return hata(satir, "ad çok uzun");
        tok[nt++] = p;
    }
    if (nt < 2 || nt > 3) return hata(satir, "akış 'P1>A', 'A>C1' veya 'B>C3>A' biçiminde olmalı");

    const char *ad = NULL, *giris = NULL, *cikis = NULL;
    if (nt == 2) {
        int b0 = config_buffer_index(cfg, tok[0]);
        int b1 = config_buffer_index(cfg, tok[1]);
        if (b0 >= 0 && b1 < 0)      { giris = tok[0]; ad = tok[1]; }   /* A>C1 */
        else if (b0 < 0 && b1 >= 0) { ad = tok[0]; cikis = tok[1]; }   /* P1>A */
        else return hata(satir, "satırda tam olarak bir tampon ve bir iş parçacığı olmalı");
    } else {
        if (config_buffer_index(cfg, tok[0]) < 0 || config_buffer_index(cfg, tok[2]) < 0 ||
            config_buffer_index(cfg, tok[1]) >= 0)
            return hata(satir, "'B>C3>A' biçiminde tampon>iş parçacığı>tampon olmalı");
        giris = tok[0]; ad = tok[1]; cikis = tok[2];
    }

    int t = thread_index(cfg, ad);
    if (t < 0) {
        if (cfg->n_threads >= MAX_THREADS) return hata(satir, "çok fazla iş parçacığı");
        t = cfg->n_threads++;
        strcpy(cfg->threads[t].id, ad);
    }
    if (giris) {
        if (cfg->threads[t].in_buf[0]) return hata(satir, "iş parçacığının zaten bir giriş tamponu var");
        strcpy(cfg->threads[t].in_buf, giris);
    }
    if (cikis) {
        if (cfg->threads[t].out_buf[0]) return hata(satir, "iş parçacığının zaten bir çıkış tamponu var");
        strcpy(cfg->threads[t].out_buf, cikis);
    }
    return 0;
}

/* "t:20", "nested:1", "recover:1", "detect:250" ve "P1:2" satırları */
static int anahtar_satiri(config_t *cfg, const char *s, int satir) {
    const char *iki = strchr(s, ':');
    if (!iki || iki == s) return hata(satir, "tanınmayan satır");

    char anahtar[LINE_LEN];
    size_t len = (size_t)(iki - s);
    if (len >= sizeof anahtar) return hata(satir, "anahtar çok uzun");
    memcpy(anahtar, s, len);
    anahtar[len] = '\0';

    int v;
    if (sayi(iki + 1, &v) != 0) return hata(satir, "değer negatif olmayan bir tamsayı olmalı");

    if (strcmp(anahtar, "t") == 0) {
        if (v < 1) return hata(satir, "çalışma süresi en az 1 sn olmalı");
        cfg->duration_sec = v;
    } else if (strcmp(anahtar, "nested") == 0) {
        cfg->nested = v ? 1 : 0;
    } else if (strcmp(anahtar, "recover") == 0) {
        cfg->recover = v ? 1 : 0;
    } else if (strcmp(anahtar, "detect") == 0) {
        cfg->detect_ms = v;
    } else {
        int t = thread_index(cfg, anahtar);
        if (t < 0)  return hata(satir, "aralığı verilen iş parçacığı için akış tanımı yok");
        if (v < 1)  return hata(satir, "aralık en az 1 ms olmalı");
        cfg->threads[t].interval_ms = v;
    }
    return 0;
}

int config_load(const char *path, config_t *cfg) {
    memset(cfg, 0, sizeof *cfg);
    cfg->duration_sec = 20;
    cfg->detect_ms = 250;

    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return -1; }

    static char satirlar[MAX_LINES][LINE_LEN];
    int numara[MAX_LINES], ns = 0;
    char ham[512];
    int no = 0;
    while (fgets(ham, sizeof ham, f)) {
        no++;
        temizle(ham);
        if (ham[0] == '\0') continue;
        if (ns >= MAX_LINES || strlen(ham) >= LINE_LEN) { fclose(f); return hata(no, "satır çok uzun veya dosya çok büyük"); }
        strcpy(satirlar[ns], ham);
        numara[ns++] = no;
    }
    fclose(f);

    /* Geçiş 1: tamponlar  */
    for (int i = 0; i < ns; i++)
        if (strchr(satirlar[i], '['))
            if (tampon_satiri(cfg, satirlar[i], numara[i]) != 0) return -1;
    /* Geçiş 2: akışlar */
    for (int i = 0; i < ns; i++)
        if (strchr(satirlar[i], '>'))
            if (akis_satiri(cfg, satirlar[i], numara[i]) != 0) return -1;
    /* Geçiş 3: anahtar:değer */
    for (int i = 0; i < ns; i++)
        if (!strchr(satirlar[i], '[') && !strchr(satirlar[i], '>'))
            if (anahtar_satiri(cfg, satirlar[i], numara[i]) != 0) return -1;

    /* Doğrulama */
    if (cfg->n_buffers < 1) { fprintf(stderr, "Yapılandırma hatası: hiç tampon tanımlanmamış\n"); return -1; }
    for (int i = 0; i < cfg->n_threads; i++) {
        if (cfg->threads[i].interval_ms < 1) {
            fprintf(stderr, "Yapılandırma hatası: %s için aralık (ör. %s:10) tanımlanmamış\n",
                    cfg->threads[i].id, cfg->threads[i].id);
            return -1;
        }
    }
    if (cfg->n_threads < 3)
        fprintf(stderr, "Uyarı: yapılandırmada en az 3 iş parçacığı olmalı (şu an %d)\n", cfg->n_threads);

    for (int b = 0; b < cfg->n_buffers; b++) {
        int uretici = 0, tuketici = 0;
        for (int i = 0; i < cfg->n_threads; i++) {
            if (strcmp(cfg->threads[i].out_buf, cfg->buffers[b].name) == 0) uretici++;
            if (strcmp(cfg->threads[i].in_buf,  cfg->buffers[b].name) == 0) tuketici++;
        }
        if (!uretici || !tuketici)
            fprintf(stderr, "Uyarı: %s tamponunun %s yok\n", cfg->buffers[b].name,
                    !uretici ? "üreticisi" : "tüketicisi");
    }
    return 0;
}
