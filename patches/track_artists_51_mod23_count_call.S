@ Track Artists: mod23 list refill FUN_0307b2ae "bl FUN_0307a768" -> artist_count
@ (track_artists_50_mod23_setup.S).
@ patch 23 0307b2b0
#include "fw.inc"
    .equ    artist_count, 0x0307b1c2
#if GL_DAILY_MIX
    fbl     0x0307b220
#else
    fbl     artist_count
#endif
