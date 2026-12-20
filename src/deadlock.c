/* deadlock.c - Kilitlenme tespit ve kurtarma modülünün gerçekleştirimi */
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "deadlock.h"
#include "utils.h"

/* Her iş parçacığı için izleme kaydı */
typedef struct {
    char      name[MAX_NAME];
    int       in_buf, out_buf;      /* tükettiği / ürettiği tampon (-1 = yok) */
    int       wait_kind;            /* WAIT_NONE / WAIT_MUTEX / WAIT_SPACE / WAIT_ITEM */
    int       wait_buf;
    long long wait_seq;             /* her yeni bekleme için artan numara */
} dl_thread_t;

static struct {
    int         n_threads, n_buffers;
    dl_thread_t th[MAX_THREADS];
    char        buf_name[MAX_BUFFERS][MAX_NAME];
    int         holder[MAX_BUFFERS];        /* tampon kilidinin sahibi (-1 = boş) */
    long long   seq_counter;

    run_ctx_t  *ctx;
    int         recover, interval_ms;

    pthread_t   monitor;
    int         monitor_on, stop;

    long long   prev_sig[MAX_THREADS];      /* bir önceki denetimin imzası */
    int         have_prev;
    long long   rep_sig[MAX_THREADS];       /* en son raporlanan kilitlenmenin imzası */
    int         have_rep;

    int         count;                      /* tespit edilen kilitlenme sayısı */
    long        first_ms;
} G;

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;

void deadlock_init(int n_threads, int n_buffers, run_ctx_t *ctx, int recover, int interval_ms) {
    memset(&G, 0, sizeof G);
    G.n_threads = n_threads;
    G.n_buffers = n_buffers;
    G.ctx = ctx;
    G.recover = recover;
    G.interval_ms = interval_ms;
    G.first_ms = -1;
    for (int b = 0; b < MAX_BUFFERS; b++) G.holder[b] = -1;
    for (int t = 0; t < MAX_THREADS; t++) G.th[t].in_buf = G.th[t].out_buf = -1;
}

void deadlock_register_buffer(int id, const char *name) {
    strncpy(G.buf_name[id], name, MAX_NAME - 1);
}

void deadlock_register_thread(int tid, const char *name, int in_buf, int out_buf) {
    strncpy(G.th[tid].name, name, MAX_NAME - 1);
    G.th[tid].in_buf = in_buf;
    G.th[tid].out_buf = out_buf;
}

const char *deadlock_thread_name(int tid) { return G.th[tid].name; }
const char *deadlock_buffer_name(int buf) { return G.buf_name[buf]; }

/* ---------- Olay bildirimleri (sync.c çağırır) ---------- */

void deadlock_wait_begin(int tid, int kind, int buf) {
    pthread_mutex_lock(&mu);
    G.th[tid].wait_kind = kind;
    G.th[tid].wait_buf  = buf;
    G.th[tid].wait_seq  = ++G.seq_counter;
    pthread_mutex_unlock(&mu);
}

void deadlock_wait_end(int tid) {
    pthread_mutex_lock(&mu);
    G.th[tid].wait_kind = WAIT_NONE;
    pthread_mutex_unlock(&mu);
}

void deadlock_mutex_acquired(int tid, int buf) {
    pthread_mutex_lock(&mu);
    G.holder[buf] = tid;
    pthread_mutex_unlock(&mu);
}

void deadlock_mutex_released(int buf) {
    pthread_mutex_lock(&mu);
    G.holder[buf] = -1;
    pthread_mutex_unlock(&mu);
}

/* ---------- Analiz ---------- */

/* t thread'i hâlâ "takılı" sayılır mı?  Bağlı olduğu en az bir thread olmalı
 * ve bağlı olduğu TÜM thread'ler de takılı olmalı. */
static int hala_takili(int t, const int stuck[]) {
    const dl_thread_t *w = &G.th[t];
    int bulundu = 0;

    switch (w->wait_kind) {
    case WAIT_MUTEX: {
        int h = G.holder[w->wait_buf];
        return h >= 0 && h != t && stuck[h];
    }
    case WAIT_SPACE:      /* dolu tampon: tüketicilerinden biri ilerleyebilirse sorun yok */
        for (int u = 0; u < G.n_threads; u++) {
            if (u == t || G.th[u].in_buf != w->wait_buf) continue;
            bulundu = 1;
            if (!stuck[u]) return 0;
        }
        return bulundu;
    case WAIT_ITEM:       /* boş tampon: üreticilerinden biri ilerleyebilirse sorun yok */
        for (int u = 0; u < G.n_threads; u++) {
            if (u == t || G.th[u].out_buf != w->wait_buf) continue;
            bulundu = 1;
            if (!stuck[u]) return 0;
        }
        return bulundu;
    default:
        return 0;
    }
}

/* Kilitlenmiş thread kümesini hesaplar: stuck[t] = 1. Küme boyutunu döndürür.
 * Bloke olan herkesle başlanır; ilerleyebilecek olanlar kümeden çıkarılır (sabit nokta). */
static int analiz_et(int stuck[]) {
    int n = G.n_threads, degisti = 1, say = 0;
    for (int t = 0; t < n; t++) stuck[t] = (G.th[t].wait_kind != WAIT_NONE);
    while (degisti) {
        degisti = 0;
        for (int t = 0; t < n; t++)
            if (stuck[t] && !hala_takili(t, stuck)) { stuck[t] = 0; degisti = 1; }
    }
    for (int t = 0; t < n; t++) say += stuck[t];
    return say;
}

/* Bekleme grafiğinin tek-kenarlı hâli: her thread için bir "beklediği thread" seçilir */
static void sonraki_kenarlar(const int stuck[], int next[]) {
    for (int t = 0; t < G.n_threads; t++) {
        next[t] = -1;
        if (!stuck[t]) continue;
        const dl_thread_t *w = &G.th[t];
        if (w->wait_kind == WAIT_MUTEX) { next[t] = G.holder[w->wait_buf]; continue; }
        for (int u = 0; u < G.n_threads; u++) {
            if (u == t || !stuck[u]) continue;
            if ((w->wait_kind == WAIT_SPACE && G.th[u].in_buf  == w->wait_buf) ||
                (w->wait_kind == WAIT_ITEM  && G.th[u].out_buf == w->wait_buf)) { next[t] = u; break; }
        }
    }
}

/* t thread'inin ne beklediğini Türkçe açıklar */
static void acikla(int t, char *out, size_t n) {
    const dl_thread_t *w = &G.th[t];
    const char *tb = G.buf_name[w->wait_buf];
    if (w->wait_kind == WAIT_MUTEX) {
        int h = G.holder[w->wait_buf];
        snprintf(out, n, "%s tamponunun kilidini bekliyor (kilit sahibi: %s)", tb, h >= 0 ? G.th[h].name : "?");
    } else if (w->wait_kind == WAIT_SPACE) {
        snprintf(out, n, "%s tamponunda boş yer bekliyor (tampon dolu)", tb);
    } else {
        snprintf(out, n, "%s tamponunda veri bekliyor (tampon boş)", tb);
    }
}

/* Kurtarma için kurban seçimi:
 *  1) kilit tutarken başka bir şey bekleyen thread (kilit döngüsünü kırar),
 *  2) elinde öğe taşıyıp dolu tamponda bekleyen thread (öğesi atılınca yer açılır),
 *  3) aksi hâlde takılı thread'lerden ilki. */
static int kurban_sec(const int stuck[]) {
    for (int t = 0; t < G.n_threads; t++) {
        if (!stuck[t]) continue;
        for (int b = 0; b < G.n_buffers; b++)
            if (G.holder[b] == t) return t;
    }
    for (int t = 0; t < G.n_threads; t++)
        if (stuck[t] && G.th[t].wait_kind == WAIT_SPACE && G.th[t].in_buf >= 0) return t;
    for (int t = 0; t < G.n_threads; t++)
        if (stuck[t]) return t;
    return -1;
}

/* Kilitlenme raporu (mu tutulurken çağrılır) */
static void rapor_yaz(const int stuck[], int say, int victim) {
    int next[MAX_THREADS], cycle[MAX_THREADS];
    char acik[160];

    log_msg(LOG_QUIET, "======================= KİLİTLENME TESPİT EDİLDİ =======================");
    log_msg(LOG_QUIET, "Kilitlenme no: %d | Bloke olan iş parçacığı sayısı: %d", G.count, say);
    for (int t = 0; t < G.n_threads; t++) {
        if (!stuck[t]) continue;
        acikla(t, acik, sizeof acik);
        log_msg(LOG_QUIET, "  %-4s -> %s", G.th[t].name, acik);
    }

    sonraki_kenarlar(stuck, next);
    int len = deadlock_find_cycle(next, G.n_threads, cycle);
    if (len > 0) {
        char yol[256] = "";
        for (int i = 0; i < len; i++) {
            strncat(yol, G.th[cycle[i]].name, sizeof yol - strlen(yol) - 6);
            strncat(yol, " -> ", sizeof yol - strlen(yol) - 1);
        }
        strncat(yol, G.th[cycle[0]].name, sizeof yol - strlen(yol) - 1);
        log_msg(LOG_QUIET, "Döngüsel bekleme (circular wait): %s", yol);
    }

    /* Kaynak çekişmesi: kilidi tutulan ve etrafında bekleyenler olan tamponlar */
    for (int b = 0; b < G.n_buffers; b++) {
        char bekleyenler[160] = "";
        int nb = 0;
        for (int t = 0; t < G.n_threads; t++) {
            if (stuck[t] && G.th[t].wait_kind == WAIT_MUTEX && G.th[t].wait_buf == b) {
                if (nb++) strncat(bekleyenler, ", ", sizeof bekleyenler - strlen(bekleyenler) - 1);
                strncat(bekleyenler, G.th[t].name, sizeof bekleyenler - strlen(bekleyenler) - 1);
            }
        }
        if (nb && G.holder[b] >= 0)
            log_msg(LOG_QUIET, "Kaynak çekişmesi: %s kilidi %s tarafından tutuluyor, bekleyenler: %s",
                    G.buf_name[b], G.th[G.holder[b]].name, bekleyenler);
    }

    if (G.recover && victim >= 0)
        log_msg(LOG_QUIET, "Kurtarma: %s kurban seçildi, işlemi geri alınacak", G.th[victim].name);
    else
        log_msg(LOG_QUIET, "Kurtarma kapalı: kilitlenme sürüyor");
    log_msg(LOG_QUIET, "========================================================================");
}

/* ---------- İzleyici thread'i ---------- */

static int imza_esit(const long long a[], const long long b[]) {
    return memcmp(a, b, sizeof(long long) * (size_t)G.n_threads) == 0;
}

static void *izleyici(void *arg) {
    (void)arg;
    int stuck[MAX_THREADS];
    long long sig[MAX_THREADS];

    for (;;) {
        /* interval_ms kadar uyu, ama durdurma isteğine hızlı tepki ver */
        for (int gecen = 0; gecen < G.interval_ms; gecen += 20) {
            if (__atomic_load_n(&G.stop, __ATOMIC_ACQUIRE)) return NULL;
            sleep_ms(20);
        }
        if (__atomic_load_n(&G.stop, __ATOMIC_ACQUIRE)) return NULL;

        pthread_mutex_lock(&mu);
        int say = analiz_et(stuck);
        for (int t = 0; t < G.n_threads; t++) sig[t] = stuck[t] ? G.th[t].wait_seq : 0;

        /* Aynı takılı küme (aynı bekleme numaralarıyla) iki denetimde de görüldüyse kesindir */
        int kesin = say > 0 && G.have_prev && imza_esit(sig, G.prev_sig);
        memcpy(G.prev_sig, sig, sizeof(long long) * (size_t)G.n_threads);
        G.have_prev = 1;

        if (kesin && !(G.have_rep && imza_esit(sig, G.rep_sig))) {
            G.count++;
            if (G.first_ms < 0) G.first_ms = now_ms();
            memcpy(G.rep_sig, sig, sizeof(long long) * (size_t)G.n_threads);
            G.have_rep = 1;

            int victim = G.recover ? kurban_sec(stuck) : -1;
            rapor_yaz(stuck, say, victim);
            if (victim >= 0) {
                ctx_request_abort(G.ctx, victim);
                G.have_prev = 0;       /* kurtarmadan sonra durumu yeniden değerlendir */
            }
        }
        pthread_mutex_unlock(&mu);
    }
}

int deadlock_start(void) {
    if (G.interval_ms <= 0) return 0;
    G.stop = 0;
    if (pthread_create(&G.monitor, NULL, izleyici, NULL) != 0) return -1;
    G.monitor_on = 1;
    return 0;
}

void deadlock_stop(void) {
    if (!G.monitor_on) return;
    __atomic_store_n(&G.stop, 1, __ATOMIC_RELEASE);
    pthread_join(G.monitor, NULL);
    G.monitor_on = 0;
}

int deadlock_count(void) {
    pthread_mutex_lock(&mu);
    int c = G.count;
    pthread_mutex_unlock(&mu);
    return c;
}

long deadlock_first_ms(void) {
    pthread_mutex_lock(&mu);
    long v = G.first_ms;
    pthread_mutex_unlock(&mu);
    return v;
}

/* >>> KULLANICI_PARCASI_1 BASLA: Döngüsel bekleme bulucu
 * TODO: Bu fonksiyonu yaz (Claude'un sohbette gönderdiği kodu buraya yapıştır).
 * Şimdilik 0 döndürür: kilitlenme yine tespit edilir, sadece "Döngüsel bekleme: A -> B -> A"
 * satırı raporda görünmez. */
// int deadlock_find_cycle(const int next[], int n, int cycle[]) {
//     (void)next; (void)n; (void)cycle;
//     return 0;
// }

int deadlock_find_cycle(const int next[], int n, int cycle[]) {
    int durum[MAX_THREADS] = {0};     /* 0: görülmedi, 1: şu anki yolda, 2: tamamen incelendi */

    for (int s = 0; s < n; s++) {
        if (durum[s] != 0 || next[s] < 0) continue;

        /* s'den başlayıp "beklediği thread" bağlantılarını izle */
        int t = s;
        while (t >= 0 && durum[t] == 0) {
            durum[t] = 1;
            t = next[t];
        }

        /* Yoldaki bir thread'e geri döndüysek bir döngü bulduk */
        if (t >= 0 && durum[t] == 1) {
            int len = 0, u = t;
            do {
                cycle[len++] = u;
                u = next[u];
            } while (u != t);
            return len;
        }

        /* Bu yol döngüye varmadı: yoldaki thread'leri "incelendi" olarak işaretle */
        for (int u = s; u >= 0 && durum[u] == 1; u = next[u]) durum[u] = 2;
    }
    return 0;
}
/* <<< KULLANICI_PARCASI_1 BITIS */
