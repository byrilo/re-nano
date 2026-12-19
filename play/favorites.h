#ifndef NANO_FAVORITES_H
#define NANO_FAVORITES_H
#include "fw.h"

int favorites_load(unsigned songs, volatile u8 *flags);
void favorites_service(void);
void favorites_reset(void);
int favorites_restore(unsigned songs);
#endif
