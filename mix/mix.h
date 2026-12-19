#ifndef NANO_MIX_H
#define NANO_MIX_H
#include <stdint.h>

enum { MIX_SIZE = 100, MIX_DEFAULT = 50 };
typedef struct {
    uint16_t ids[MIX_SIZE];
    uint8_t count, pos;
    uint8_t heart[MIX_SIZE];
} Mix;

typedef struct {
    uint8_t total, favorites;
} MixOptions;

void mix_build(Mix *, const volatile uint8_t *, unsigned, uint32_t, MixOptions);
#endif
