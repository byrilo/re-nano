#include "cat.h"
#if GL_DAILY_MIX
/* Window 0 owns this byte. Reloading its overlay also closes the game. */
#define ACTIVE (*(volatile u8 *)0x0307bbf0)

static struct {
    u32 tick, steps, seed;
    int x, jump, duck, mode, bird;
    unsigned score, unlocked, speed;
} game;

enum { RUN, PAUSE, LOST };
static const u8 lift[] = {0,3,6,9,11,13,14,15,16,16,16,15,14,13,11,9,6,3};

void gl_cat_start(void)
{
    game.tick = game.seed = TICKS;
    game.steps = game.score = 0;
    game.unlocked = SETTINGS[0x241] >> 6;
    game.x = 127;
    game.speed = 2;
    game.jump = game.duck = game.bird = 0;
    game.mode = RUN;
    ACTIVE = 1;
}

static unsigned earned(void)
{
    return game.score >= 100 ? 3 : game.score >= 50 ? 2 : game.score >= 25;
}

static int reward_pending(void)
{
    return earned() > game.unlocked;
}

u32 gl_cat_key(u32 k)
{
    if (k == 0x20000040 || k == 0x40001000) {
        if (game.mode != LOST && reward_pending()) {
            game.mode = LOST;
            return 0;
        }
        ACTIVE = 0;
        fw_msg_post(50);
        fw_msg_post(51);
        return 0;
    }
    if (k == 0x40000040) {
        if (game.mode == LOST) gl_cat_start();
        else game.mode ^= 1;
        game.tick = TICKS;
        return 0;
    }
    unsigned button = k & 0x0fffffff;
    if (button != 4 && button != 8 && button != 64) return k;
    if (game.mode == RUN && !game.jump && !game.duck && k>>28 == 4) {
        if (button == 4) game.jump = -1;
        if (button == 8) game.duck = 19;
    }
    return 0;
}

static const u16 cat[] = {0x840,0xcc0,0xfc1,0xbe1,0xff3,0x7fe,0x3fc};
static const u16 low[] = {0x841,0xffe,0xbfc,0x7fc};
static const u16 bird[] = {0x82,0x44,0x7e,0x3f,0x1c};
static const u16 pipe[] = {255,255,66,126,82,74,126};

static int obstacle_y(void)
{
    return game.bird ? 16 + (game.steps/4)%2 : 19;
}

static unsigned feet(void)
{
    unsigned stride = (game.steps/3)&1;
    return (1u << (3+stride)) | (1u << (9-stride));
}

/* Compare the same pixels we draw, keeping the original tail grace area. */
static int contact(void)
{
    if (game.x < 13 || game.x > 28) return 0;
    int top = game.duck ? 22 : 18-lift[game.jump];
    int height = game.duck ? 4 : 8;
    for (int i=0; i<(game.bird ? 5 : 7); i++) {
        int row = obstacle_y()+i-top;
        if (row < 0 || row >= height) continue;
        unsigned body = game.duck ? low[row] : row == 7 ? feet() : cat[row];
        unsigned obstacle = game.bird ? bird[i] : pipe[i];
        if (((body & ~3u) << 4) & (obstacle << (game.x-13))) return 1;
    }
    return 0;
}

static void advance(void)
{
    game.steps++;
    int old = game.x;
    game.x -= (int)game.speed;
    if (game.jump < 0) game.jump = 1;
    else if (game.jump && ++game.jump == (int)sizeof lift) game.jump = 0;
    if (game.duck) game.duck--;
    if (contact()) {
        game.mode = LOST;
        return;
    }
    if (game.x <= 12 && old > 12) {
        game.score++;
        if (earned() > (SETTINGS[0x241] >> 6))
            SETTINGS[0x241] = (SETTINGS[0x241] & 63) | (earned() << 6);
    }
    if (game.x < -10) {
        /* 40 ms per step. Only accelerate when a new obstacle spawns. */
        game.speed = 2 + (game.steps >= 350) + (game.steps >= 850);
        game.seed = game.seed*1664525u+1013904223u;
        game.bird = game.seed >> 31;
        game.x = 128 + ((game.seed>>16)&31);
    }
}

/* 5x7 uppercase letters, one column per byte. */
static void caption(int x, int y, const char *s)
{
    static const u8 font[][5] = {
        {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},
        {127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},
        {62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},
        {32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
        {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
        {127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},
        {70,73,73,73,49},{1,1,127,1,1},{63,64,64,64,63},
        {31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
        {3,4,120,4,3},{97,81,73,69,67}
    };
    for (; *s; s++,x+=6)
        if (*s != ' ')
            for (int i=0; i<5; i++)
                for (int j=0; j<7; j++)
                    if (font[*s-'A'][i] & (1<<j)) dot(x+i,y+j);
}

static void draw_game(void)
{
    static const u16 moon[] = {12,6,3,3,7,78,60};
    static const u16 digits[] = {0x7b6f,0x749a,0x73e7,0x79e7,0x49ed,
                                 0x79cf,0x7bcf,0x4927,0x7bef,0x79ef};
    clear_screen();
    if (game.mode == LOST && reward_pending()) {
        static const char *const names[] = {"TUNNEL", "CITY", "ORBIT"};
        caption(7,1,"VISUALIZER UNLOCKED");
        for (unsigned i=game.unlocked; i<earned(); i++)
            caption(4+42*i,12,names[i]);
        caption(4,24,"OK RETRY   HOLD EXIT");
        flush();
        return;
    }
    if ((game.steps / 500) & 1) {
        static const u16 sun[] = {73,28,62,127,62,28,73};
        static const u16 cloud[] = {112,508,2046,4095};
        sprite(4,1,sun,7);
        for (int i=0; i<3; i++)
            sprite((i*47+30-game.steps/9)&127,2+i*3,cloud,4);
    } else {
        sprite(4,1,moon,7);
        for (int i = 0; i < 10; i++) dot((i*37-game.steps/6)&127,1+i*7%12);
    }
    for (int x = 0; x < 128; x++) {
        unsigned world = x + game.steps;
        dot(x,26);
        if (world%13) dot(x,28);
        if ((world+6)%13 == 0) dot(x,30);
    }
    int y = 18-lift[game.jump < 0 ? 0 : game.jump];
    if (game.duck) sprite(17,22,low,4);
    else {
        sprite(17,y,cat,7);
        u16 paws = feet();
        sprite(17,y+7,&paws,1);
    }
    sprite(game.x,obstacle_y(),game.bird ? bird : pipe,game.bird ? 5 : 7);
    unsigned n = game.score;
    for (int x = 124; x >= 112; x -= 4, n /= 10)
        for (int i = 0; i < 15; i++)
            if (digits[n%10] & (1<<i)) dot(x+i%3,1+i/3);
    static const u16 pause[] = {99,99,99,99,99,99,99};
    static const u16 retry[] = {60,66,129,129,1,7,15,7,1};
    if (game.mode) sprite(60,8,game.mode == LOST ? retry : pause,
                          game.mode == LOST ? 9 : 7);
    flush();
}

int gl_cat_frame(void)
{
    u32 now = TICKS;
    if (!BANK && now-game.tick >= 4) {
        game.tick = now;
        if (game.mode == RUN) advance();
        draw_game();
    }
    return 1;
}
#endif
