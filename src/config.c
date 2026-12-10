/* config.c - KISI 2: Yapilandirma ayristiricisi (TODO) */
#include <stdio.h>
#include <string.h>
#include "config.h"

int config_load(const char *path, config_t *cfg) {
    (void)path;
    memset(cfg, 0, sizeof(*cfg));
    /* TODO: A[22], t:20, P1>A, A>C1, B>C3>A, P1:2 satirlarini ayristir */
    fprintf(stderr, "config_load: henuz gerceklestirilmedi\n");
    return -1;
}
