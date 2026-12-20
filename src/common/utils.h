/* utils.h - Ortak yardımcılar: zaman ölçümü, uyku ve seviyeli loglama */
#ifndef UTILS_H
#define UTILS_H

/* Log seviyeleri: seçilen seviye ve altındaki mesajlar yazdırılır */
#define LOG_QUIET  0   /* yalnızca kilitlenme raporları ve özet */
#define LOG_EVENTS 1   /* + üretim / tüketim olayları (varsayılan) */
#define LOG_SYNC   2   /* + kilit alma / bırakma / bekleme olayları */

/* Program başında bir kez çağrılır; zaman sıfır noktasını belirler */
void utils_init(void);

/* Programın başlangıcından beri geçen süre (mikrosaniye / milisaniye) */
long long now_us(void);
long      now_ms(void);

/* Verilen süre (ms) kadar uyur */
void sleep_ms(int ms);

void log_set_level(int level);
int  log_get_level(void);

/* Zaman damgalı, thread-safe log. level > seçili seviye ise yazılmaz. */
#ifdef __GNUC__
__attribute__((format(printf, 2, 3)))
#endif
void log_msg(int level, const char *fmt, ...);

#endif
