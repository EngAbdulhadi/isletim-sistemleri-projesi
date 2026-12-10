/* main.c - Program girisi (KISI 2): config oku, thread'leri baslat, t sn sonra bitir */
#include <stdio.h>
#include "config.h"
#include "utils.h"

int main(int argc, char **argv) {
    config_t cfg;
    if (argc < 2) {
        fprintf(stderr, "Kullanim: %s <config dosyasi>\n", argv[0]);
        return 1;
    }
    if (config_load(argv[1], &cfg) != 0) {
        log_msg("Yapilandirma okunamadi: %s", argv[1]);
        return 1;
    }
    /* TODO: tamponlari olustur, deadlock izleyiciyi baslat, thread'leri olustur,
             cfg.duration_sec sonra durdur, istatistikleri yazdir */
    return 0;
}
