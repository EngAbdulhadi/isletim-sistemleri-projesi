/* utils.h - Ortak yardimci fonksiyonlar (zaman, uyku, loglama) */
#ifndef UTILS_H
#define UTILS_H

/* Programin basladigi andan itibaren gecen sure (ms) */
long now_ms(void);

/* Verilen sure (ms) kadar uyur */
void sleep_ms(int ms);

/* Zaman damgali, thread-safe log yazar (printf bicimi) */
void log_msg(const char *fmt, ...);

#endif
