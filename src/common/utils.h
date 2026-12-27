// zaman uyku ve log yardimcilari
#ifndef UTILS_H
#define UTILS_H

#define LOG_QUIET 0 // sadece deadlock ve ozet
#define LOG_EVENTS 1 // uretim tuketim dahil varsayilan
#define LOG_SYNC 2 // kilit ve bekleme olaylari dahil

// zamanin sifir noktasini belirliyor program basinda cagiriliyor
void utils_init(void);

// baslangictan beri gecen sure
long long now_us(void);
long now_ms(void);

// verilen ms kadar uyutuyor
void sleep_ms(int ms);

void log_set_level(int level);
int log_get_level(void);

// thread safe log level seciliden buyukse yazdirmiyor
#ifdef __GNUC__
__attribute__((format(printf, 2, 3)))
#endif
void log_msg(int level, const char *fmt, ...);

#endif