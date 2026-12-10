/* deadlock.c - KISI 3: Kilitlenme tespiti (TODO) */
#include "deadlock.h"

int  deadlock_start(int t, int r, int ms) { (void)t; (void)r; (void)ms; return 0; }
void deadlock_stop(void) {}
void deadlock_on_wait(int t, int r)    { (void)t; (void)r; }
void deadlock_on_acquire(int t, int r) { (void)t; (void)r; }
void deadlock_on_release(int t, int r) { (void)t; (void)r; }
int  deadlock_detect(void) { return 0; /* TODO: wait-for graph + dongu tespiti */ }
