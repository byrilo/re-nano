@ Gapless Settings toggle: leaf confirm setter (see gapless_menu_10_mod32_cave.S).
@ Stock: bl 0x0307d090
@ patch 32 0307b53c
#include "fw.inc"
#if GL_DAILY_MIX
    fbl     0x0307b2c6
#else
    fbl     0x0307b2be
#endif
