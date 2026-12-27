/* [MM7] The objects of Mega Man 7's stages in the crossover. Their pictures come from the player's own ROM; this source holds where they are,
 * the format, our NES colours and the behaviour, measured in the running game.
 *
 * Pictures. A sprite set is a list of frames ($C7:3600, 3 bytes a frame); a frame is a count and that many sprites of x, y, tile, attributes
 * (bit 0: 16 x 16 px, bit 6 / 7: flipped in x / y). The tiles are one packed block of the ROM, which the block layouts ($C0:F6A1: tiles, page)
 * put into VRAM. Colours: 15 a set. A frame is drawn on a canvas and cut anew into the fewest 8 x 8 cells; each cell takes the nearer of the
 * page's two sprite palettes (rows 2 and 3, k_colour).
 *
 * Tiles are numbered from 256 in the stage and loaded as they are shown, as MM9's (mm6_en9x_send).
 *
 * Coordinates: a page is a room, 1 px = 1 px. An object's place is its middle, in both games. */
#include "mm6_enemies7x.h"
#include "mm6_enemies9x.h"
#include "mm6_crossover.h"
#include "mm6_crossover4.h"
#include "mm6_crossover7.h"
#include "mm6_crossover9.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FRAMES = 0x73600, LAYOUTS = 0xF6A1, VTILES = 512,
       CANVAS = 192, MID = CANVAS / 2,
       NST = MM6X_MM7_STAGES, MAXK = 32, MAXF = 512, MAXS = 8192, MAXV = 1792, MAXO = 128, MAXR = 8 };
enum { T_CANNON = 3, T_JET = 5, T_WALKER = 6, T_FEET = 7, T_SHIELD = 14, T_LIFT = 18, T_FAN = 19, T_ITEM = 31, T_BIRD = 21, T_HELMET = 22, T_TOP = 26,
       T_RAIN = 75,                                      /* MM7's own numbers */
       T_SHOT = 0xE0, T_BOMB, T_EGG, T_CHICK, T_BLAST, T_BOLT, T_BALL,
       T_CLOUD = 0xF0 };   /* what they fire: kinds of their own here */

/* A kind's frame i is frame f[i] of its set over frame g[i] of it (g 0xFF: nothing under it). set, block and pal as in MM7's enemy table
 * (file $9489 + 5 * type: block, set, damage, -, energy). The boxes are by the pictures.
 * (The cloud hides MM7's player up to the hips. MM6's is smaller, so he stands 5 px higher in it: 34, not 24.) */
#define NO 0xFF
enum { BOLT = 5, INTRO = 9 };                            /* a bolt's longest: so many pieces of 16 px and its tip */
static const struct { uint8_t type, set, block; uint16_t pal; const char *name; uint8_t w, h, hp, contact, n, f[24], g[24]; } k_kind[] = {
    {T_LIFT, 0x07, 0x0B, 0x0F, "Cloud lift", 48, 34, 0x7F, 0, 4, {4, 4, 4, 4}, {0, 1, 2, 3}},
    {T_JET, 0x06, 0x0A, 0x0E, "Purple jet", 24, 14, 1, 2, 7, {0, 1, 2, 3, 4, 5, 6}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_TOP, 0x1B, 0x29, 0x2B, "Top robot", 18, 28, 4, 2, 8, {0, 1, 2, 3, 4, 5, 6, 7}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_FEET, 0x0D, 0x10, 0x16, "Two-foot walker", 28, 26, 8, 2, 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_RAIN, 0x69, 0x69, 0x9E, "Weather robot", 18, 30, 0x7F, 1, 12, {0, 1, 2, 3, 4, 5, 11, 12, 13, 14, 15, 16}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_CANNON, 0x08, 0x0C, 0x10, "Cannon robot", 28, 34, 8, 2, 12, {0, 0, 0, 25, 25, 25, 2, 2, 2, 9, 9, 9}, {10, 11, 12, 10, 11, 12, 10, 11, 12, 10, 11, 12}},
    {T_BIRD, 0x22, 0x30, 0x32, "Egg bird", 30, 20, 4, 2, 7, {12, 13, 14, 11, 15, 16, 17}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_HELMET, 0x1F, 0x2D, 0x2F, "Helmet robot", 18, 24, 2, 2, 4, {0, 1, 2, 1}, {3, 4, 5, 7}},
    {T_SHIELD, 0x1A, 0x28, 0x2A, "Shield soldier", 28, 38, 8, 3, 9, {0, 11, 5, 7, 8, 1, 2, 3, 4}, {NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_WALKER, 0x0F, 0x12, 0x18, "Red walker", 26, 40, 8, 2, 3, {0, 1, 2}, {NO, NO, NO}},
    {T_FAN, 0x1E, 0x2C, 0x2E, "Fan robot", 36, 44, 16, 2, 8, {0, 1, 2, 3, 4, 5, 7, 8}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_SHOT, 0x08, 0x0C, 0x10, "Cannon shot", 6, 6, 1, 2, 1, {19}, {NO}},
    {T_BOMB, 0x08, 0x0C, 0x10, "Cannon bomb", 8, 10, 1, 2, 2, {20, 21}, {NO, NO}},
    {T_EGG, 0x22, 0x30, 0x32, "Egg", 24, 24, 4, 2, 1, {6}, {NO}},
    {T_CHICK, 0x22, 0x30, 0x32, "Chick", 10, 8, 1, 2, 3, {3, 4, 5}, {NO, NO, NO}},
    {T_BLAST, 0x1A, 0x28, 0x2A, "Soldier shot", 12, 8, 1, 3, 2, {12, 13}, {NO, NO}},
    /* Cloud Man: floating (3), charged (3), pointing down, arms up (2); from INTRO on: he comes down as a top and his cloud forms */
    {T_CLOUD, 0x6E, 0, 0xA1, "Cloud Man", 36, 52, 28, 4, 20, {0, 1, 2, 14, 15, 16, 17, 22, 23, 3, 5, 3, 5, 9, 10, 11, 12, 13, 17, 0},
     {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_BOLT, 0x6F, 0x6D, 0xA1, "Lightning", 10, 28, 1, 2, 2 * BOLT, {30, 30, 30, 30, 30, 30, 30, 30, 30, 30}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_BALL, 0x6F, 0x6D, 0xA1, "Lightning ball", 22, 18, 1, 2, 4, {15, 17, 16, 18}, {NO, NO, NO, NO}},
};
#undef NO
enum { NKIND = sizeof k_kind / sizeof k_kind[0] };
/* Robot Masters (block 0) and weapons have their tiles raw in the ROM, some pieces for each frame: from this table of bank $81 on a pointer a frame, to
 * pieces of u8 rows of 16 bytes, u24 address, u8 place in VRAM (rows of 8 tiles; bit 7: the last) */
static const struct { uint8_t set; uint16_t table; } k_raw[] = {{0x6E, 0xCF9D}, {0x5C, 0xC09C}};
/* what a kind brings along: loaded with it */
static const uint8_t k_child[][2] = {{T_CANNON, T_SHOT}, {T_CANNON, T_BOMB}, {T_BIRD, T_EGG}, {T_BIRD, T_CHICK}, {T_SHIELD, T_BLAST},
                                      {T_CLOUD, T_BOLT}, {T_CLOUD, T_BALL}};
/* the Robot Master of a stage: he waits in its last room */
static const uint8_t k_master[NST] = {T_CLOUD};
/* The sprite colours of the pages from `page` on. A kind takes those of the first page it stands on, so a kind's pages must have the same */
static const struct { uint8_t stage, page, pal[2][3]; } k_colour[] = {
    {0, 0, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},
    {0, 12, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x27}}},   /* the clouds */
    {0, 17, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},
    {0, 20, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},   /* the soldier */
    {0, 21, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},
    {0, 30, {{0x0F, 0x22, 0x30}, {0x0F, 0x27, 0x30}}},   /* Cloud Man */
};
/* Objects that a stage controller of MM7 makes, not its list: the clouds of Cloud Man's stage go round, clockwise, around x, y. `at`: where
 * on its way each is at clock 0. In MM7 the last two go side by side, 144 px apart; MM6's jump is a block lower and shorter than MM7's, so
 * here they are half a turn apart and meet. */
static const struct { uint8_t stage, page, x, y, r; uint16_t period, at; } k_lift[] = {
    {0, 13, 96, 144, 32, 180, 0}, {0, 14, 80, 128, 64, 480, 0}, {0, 14, 224, 96, 64, 480, 240},
};
enum { NLIFT = sizeof k_lift / sizeof k_lift[0] };

static Mm2Kind s_kind[MAXK];
static Mm2Frame s_frame[MAXF];
static Mm2Spr s_spr[MAXS];
static Mm2Anim s_anim[2 * MAXK];                         /* a kind's: all its frames; a Robot Master's intro */
static uint8_t s_chr[NST][2][MAXV * 16];                 /* [stage][1: the last room, the Robot Master's]: his tiles would not fit in with the rest */
static uint16_t s_num[MAXV];                             /* a stage's tile n is tile n of that */
static int s_last;                                       /* building: which of the two */
static unsigned s_nk, s_nf, s_ns;
static struct { int ok; Mm2Stage def; Mm2Obj obj[MAXO]; Mm2Room room[MAXR]; uint16_t kind[MAXK]; uint16_t nvt[2]; } s_st[NST];

static int idx(int k) { return k - MM6X_MM7_FIRST; }
int mm6_en7x_ready(int k) { return mm6x_is_mm7(k) && s_st[idx(k)].ok; }
const Mm2Stage *mm6_en7x_stage(int k) { return &s_st[idx(k)].def; }
const Mm2Obj *mm6_en7x_obj(int k, unsigned i) { return &s_st[idx(k)].obj[i]; }
const Mm2Room *mm6_en7x_room(int k, unsigned r) { return &s_st[idx(k)].room[r]; }
unsigned mm6_en7x_stage_kind(int k, unsigned i) { return s_st[idx(k)].kind[i]; }
const Mm2Kind *mm6_en7x_kind(unsigned i) { return i - MM6_EN7X_KBASE < s_nk ? &s_kind[i - MM6_EN7X_KBASE] : NULL; }
const Mm2Frame *mm6_en7x_frame(unsigned i) { return i - MM6_EN7X_FBASE < s_nf ? &s_frame[i - MM6_EN7X_FBASE] : NULL; }
const Mm2Spr *mm6_en7x_spr(unsigned i) { return i - MM6_EN7X_SBASE < s_ns ? &s_spr[i - MM6_EN7X_SBASE] : NULL; }
const Mm2Anim *mm6_en7x_anim(unsigned i) { return i - MM6_EN7X_ABASE < 2 * s_nk ? &s_anim[i - MM6_EN7X_ABASE] : NULL; }

/* ---- pictures ------------------------------------------------------------ */
static uint8_t s_vram[VTILES * 32];
static uint16_t s_far[16][64];                           /* [colour of the set][NES colour] */

/* a packed block into VRAM as its layout says; block 0: nothing */
static int load_block(unsigned block)
{
    static uint8_t data[0x10000];
    const unsigned len = block ? mm6x7_unpack(block, data, sizeof data) : 0;
    uint32_t a = LAYOUTS + mm6x7_u16(LAYOUTS + 2u * block);
    memset(s_vram, 0, sizeof s_vram);
    if (!len) return !block;
    if (!mm6x7_u8(a)) memcpy(s_vram, data, len < sizeof s_vram ? len : sizeof s_vram);
    else for (unsigned at = 0, last = 0; !last; a += 2) {
        unsigned n = mm6x7_u8(a) * 16u;
        const unsigned f = mm6x7_u8(a + 1), to = (f & 0x3F) * 512u;
        if (at + n > len) n = len - at;                  /* (some layouts ask for more than the block has) */
        if (to + n > sizeof s_vram) return 0;
        memcpy(s_vram + to, data + at, n);
        at += n; last = f & 0x80;
    }
    return 1;
}
static int load_set(int t)
{
    uint8_t rgb[16 * 3];
    if (!load_block(k_kind[t].block) || !mm6x7_colours(k_kind[t].pal, rgb)) return 0;
    mm6x7_far(rgb, 16, s_far);
    return 1;
}
/* the tiles of frame f of a set of k_raw[] (a frame may leave some of the ones before it); other sets have theirs already */
static void raw_tiles(unsigned set, unsigned f)
{
    unsigned i = 0;
    while (k_raw[i].set != set) if (++i == sizeof k_raw / sizeof k_raw[0]) return;
    for (unsigned g = 0; g <= f; ++g)
        for (uint32_t a = 0x10000u + mm6x7_u16(0x10000u + k_raw[i].table + 2 * g); mm6x7_u8(a); a += 5) {
            const uint32_t n = mm6x7_u8(a) * 16u, from = mm6x7_ptr(a + 1), to = (mm6x7_u8(a + 4) & 0x7F) * 512u;
            for (uint32_t j = 0; j < n && to + j < sizeof s_vram; ++j) s_vram[to + j] = mm6x7_u8(from + j);
            if (mm6x7_u8(a + 4) & 0x80) break;
        }
}
/* Frame f of the set onto the canvas: its colours, 0 nothing. The first sprite of a frame is in front. */
static int draw_set(unsigned set, unsigned f, int dy, uint8_t c[CANVAS][CANVAS])
{
    const uint32_t a = mm6x7_ptr((FRAMES & 0x70000u) + mm6x7_u16(FRAMES + 2u * set) + 3 * f);
    raw_tiles(set, f);
    for (unsigned i = mm6x7_u8(a); i--; ) {
        const uint32_t p = a + 1 + 4 * i;
        const int x0 = MID + (int8_t)mm6x7_u8(p), y0 = MID + dy + (int8_t)mm6x7_u8(p + 1), size = mm6x7_u8(p + 3) & 1 ? 16 : 8;
        const unsigned tile = mm6x7_u8(p + 2), at = mm6x7_u8(p + 3);
        if (x0 < 0 || y0 < 0 || x0 + size > CANVAS || y0 + size > CANVAS) return 0;
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                const int sx = at & 0x40 ? size - 1 - x : x, sy = at & 0x80 ? size - 1 - y : y;
                const uint8_t *g = s_vram + ((tile + 16u * (unsigned)(sy >> 3) & 0xF0) | (tile + (unsigned)(sx >> 3) & 15)) * 32u + 2 * (sy & 7);
                const int b = 7 - (sx & 7), v = (g[0] >> b & 1) | (g[1] >> b & 1) << 1 | (g[16] >> b & 1) << 2 | (g[17] >> b & 1) << 3;
                if (v) c[y0 + y][x0 + x] = (uint8_t)v;
            }
    }
    return 1;
}
static int draw_at(int t, unsigned f, int dy, uint8_t c[CANVAS][CANVAS]) { return draw_set(k_kind[t].set, f, dy, c); }
static int draw(int t, unsigned f, uint8_t c[CANVAS][CANVAS]) { return draw_at(t, f, 0, c); }
/* Thunder Bolt, weapon 69 (sprite set $5C, colours 1-6 the ball from white to dark, 11-13 its sparks), as 28 tiles of MM6's: the order
 * is gen_weapon_data.py's. The light ones become MM6's colour 2, the dark ones 3, the edge 1; the sparks are 2 alone. NULL: no ROM */
const uint8_t *mm6_en7x_weapon_chr(void)
{
    enum { BALL, RING, SPARK, FLASH };
    /* a run of tiles n from t on, w a row: frame f from x, y on; past `fold` pixels (0: none) it goes back, its halves are alike */
    static const struct { uint8_t t, n, w, f, how, fold; int8_t x, y; } k[] = {
        {0, 1, 1, 0, BALL, 12, -22, -12}, {1, 1, 1, 0, BALL, 12, -14, -12}, {2, 1, 1, 0, BALL, 12, -22, -4}, {3, 1, 1, 0, BALL, 12, -14, -4},
        {4, 1, 1, 0, SPARK, 0, 3, -11}, {5, 1, 1, 0, SPARK, 0, -8, -16}, {6, 1, 1, 0, SPARK, 0, 5, 3}, {7, 1, 1, 0, SPARK, 0, -6, 8}, {8, 1, 1, 0, SPARK, 0, 18, -9},
        {9, 1, 1, 2, SPARK, 0, -19, -16}, {10, 1, 1, 2, SPARK, 0, 16, 2}, {11, 1, 1, 2, SPARK, 0, -9, 11}, {12, 1, 1, 2, SPARK, 0, -11, -15}, {13, 1, 1, 2, SPARK, 0, -23, 5},
        {14, 1, 1, 8, BALL, 0, -8, -8}, {15, 4, 2, 17, FLASH, 0, -16, -16}, {19, 3, 1, 18, RING, 0, -8, -24}, {22, 4, 1, 19, RING, 0, -8, -32},
        {26, 1, 1, 14, SPARK, 0, -4, -4}, {27, 1, 1, 15, SPARK, 0, -4, -4},
    };
    static const uint8_t k_of[2][16] = {{0, 2, 2, 2, 3, 1, 1}, {0, 2, 2, 3, 3, 1, 1, 0, 0, 0, 0, 2, 2}};
    static uint8_t chr[28 * 16];
    static int done;
    if (done) return chr;
    if (!mm6_crossover_has_mm7()) return NULL;
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i) {
        uint8_t c[CANVAS][CANVAS] = {{0}};
        memset(s_vram, 0, sizeof s_vram);
        if (!draw_set(0x5C, k[i].f, 0, c)) return NULL;
        for (int p = 0; p < k[i].n * 64; ++p) {
            int x = MID + k[i].x + p / 64 % k[i].w * 8 + p % 8, y = MID + k[i].y + p / 64 / k[i].w * 8 + p / 8 % 8;
            const int x0 = MID - 22, y0 = MID - 12;      /* (the big ball's box) */
            if (k[i].fold && x - x0 >= k[i].fold) x = 2 * (x0 + k[i].fold) - 1 - x;
            if (k[i].fold && y - y0 >= k[i].fold) y = 2 * (y0 + k[i].fold) - 1 - y;
            const int v = c[y][x], on_ball = (2 * (x - MID) + 21) * (2 * (x - MID) + 21) + (2 * (y - MID) + 1) * (2 * (y - MID) + 1) < 23 * 23;
            const unsigned q = k[i].how <= RING ? k_of[k[i].how][v] : k[i].how == FLASH ? (v ? 2 : 0) : (v == 1 || v == 11 || v == 12) && (k[i].f > 2 || !on_ball) ? 2 : 0;
            chr[(k[i].t + p / 64) * 16 + p / 8 % 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[(k[i].t + p / 64) * 16 + 8 + p / 8 % 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    done = 1;
    return chr;
}
/* The canvas as the next frame, in the colours pal. Cells with fewer pixels than `least` go: MM6 has 64 sprites in all */
static int cut(int s, uint8_t c[CANVAS][CANVAS], const uint8_t pal[2][3], int least)
{
    int best = 1 << 30, bx = 0, by = 0;
    if (s_nf == MAXF) return 0;
    for (int o = 0; o < 64; ++o) {                       /* the grid with the fewest cells */
        int n = 0;
        for (int y = o >> 3; y + 8 <= CANVAS; y += 8)
            for (int x = o & 7; x + 8 <= CANVAS; x += 8) {
                int any = 0;
                for (int i = 0; i < 64; ++i) any += c[y + i / 8][x + i % 8] != 0;
                n += any >= least;
            }
        if (n < best) { best = n; bx = o & 7; by = o >> 3; }
    }
    Mm2Frame *fr = &s_frame[s_nf++];
    fr->spr = MM6_EN7X_SBASE + s_ns; fr->n = 0; fr->dur = 8;
    for (int y = by; y + 8 <= CANVAS; y += 8)
        for (int x = bx; x + 8 <= CANVAS; x += 8) {
            uint8_t b[2][16] = {{0}};
            long err[2] = {0, 0};
            int any = 0;
            for (int r = 0; r < 2; ++r)
                for (int i = 0; i < 64; ++i) {
                    const uint8_t v = c[y + i / 8][x + i % 8];
                    int k = 0;
                    if (!v) continue;
                    ++any;
                    for (int j = 1; j < 3; ++j) if (s_far[v][pal[r][j]] < s_far[v][pal[r][k]]) k = j;
                    err[r] += s_far[v][pal[r][k]];
                    b[r][i / 8] |= (uint8_t)((k + 1 & 1) << (7 - i % 8)); b[r][8 + i / 8] |= (uint8_t)((k + 1 >> 1) << (7 - i % 8));
                }
            if (any < least) continue;
            const int r = err[1] < err[0];
            unsigned v = 0;
            while (v < s_st[s].nvt[s_last] && memcmp(s_chr[s][s_last] + v * 16, b[r], 16)) ++v;
            if (v == MAXV || s_ns == MAXS) return 0;
            if (v == s_st[s].nvt[s_last]) memcpy(s_chr[s][s_last] + 16 * s_st[s].nvt[s_last]++, b[r], 16);
            Mm2Spr *o = &s_spr[s_ns++];
            o->x = (int8_t)(x - MID); o->y = (int8_t)(y - MID);
            o->chr = (uint8_t)(256 + v); o->attr = (uint8_t)(2 + r | (256 + v) >> 8 << 2);
            fr->n++;
        }
    return 1;
}
static const uint8_t (*colours(int s, int page))[3]
{
    unsigned at = 0;
    for (unsigned i = 0; i < sizeof k_colour / sizeof k_colour[0]; ++i) if (k_colour[i].stage == s && k_colour[i].page <= page) at = i;
    return k_colour[at].pal;
}
static int make_kind(int s, int t, int page)
{
    static uint8_t c[CANVAS][CANVAS];
    if (s_nk == MAXK || !load_set(t)) return 0;
    Mm2Kind *kd = &s_kind[s_nk];
    memset(kd, 0, sizeof *kd);
    kd->type = k_kind[t].type; kd->game = 7; kd->name = k_kind[t].name; kd->hp = k_kind[t].hp; kd->contact = k_kind[t].contact; kd->buster = 1;
    kd->hit_w = k_kind[t].w; kd->hit_h = k_kind[t].h;
    kd->frame = (uint16_t)(MM6_EN7X_FBASE + s_nf); kd->anim = (uint16_t)(MM6_EN7X_ABASE + 2 * s_nk); kd->nanims = 2;
    const int n = k_kind[t].n;
    for (int i = 0; i < n; ++i) {
        memset(c, 0, sizeof c);
        if (k_kind[t].g[i] != 0xFF && !draw(t, k_kind[t].g[i], c)) return 0;
        if (kd->type == T_BOLT) {                        /* its tip is the object's place; the second half: the pieces' other look */
            for (int j = 0; j <= i % BOLT; ++j) if (!draw_at(t, (i / BOLT + j) % 2 ? 31 : 12, -18 - 16 * j, c)) return 0;
            if (!draw_at(t, 30, -7, c)) return 0;
        } else if (!draw(t, k_kind[t].f[i], c)) return 0;
        if (!cut(s, c, colours(s, page), kd->type == T_CLOUD ? 9 : 1)) return 0;
    }
    kd->frames = (uint8_t)n;
    if (getenv("MM6X_DEBUG")) for (int i = 0; i < n; ++i) fprintf(stderr, " %u", s_frame[s_nf - (unsigned)(n - i)].n);
    Mm2Anim *a = &s_anim[2 * s_nk];
    a[0].id = 0; a[0].first = 0; a[0].n = kd->frames;
    a[1].id = 1; a[1].first = kd->type >= T_CLOUD ? INTRO : 0; a[1].n = (uint8_t)(kd->frames - a[1].first);
    s_st[s].kind[s_st[s].def.nkinds++] = (uint16_t)(MM6_EN7X_KBASE + s_nk++);
    return 1;
}

/* MM6's item for an item of MM7: 1 the large energy, 22 the extra life; 5 is a large bolt, money for MM7's shop: weapon energy here */
int mm6_en7x_item(uint8_t type, uint8_t sub) { return type != T_ITEM ? -1 : sub == 1 ? 0x39 : sub == 22 ? 0x37 : sub == 5 ? 0x4A : -1; }

/* ---- the stages ----------------------------------------------------------- */
static int kind_of(int type) { int t = 0; while (t < NKIND && k_kind[t].type != type) ++t; return t < NKIND ? t : -1; }
static int need(int s, int type, int page)
{
    const int t = kind_of(type);
    for (int i = 0; i < s_st[s].def.nkinds; ++i) if (s_kind[s_st[s].kind[i] - MM6_EN7X_KBASE].type == type) return 1;
    const unsigned had = s_st[s].nvt[s_last];
    if (t < 0 || !make_kind(s, t, page)) { fprintf(stderr, "[enemies7x] type %d: not decoded (%u tiles, %u sprites, %u frames)\n", type, s_st[s].nvt[s_last], s_ns, s_nf); return 0; }
    if (getenv("MM6X_DEBUG")) fprintf(stderr, "[enemies7x] %s: %u tiles\n", k_kind[t].name, s_st[s].nvt[s_last] - had);
    for (unsigned i = 0; i < sizeof k_child / sizeof k_child[0]; ++i) if (k_child[i][0] == type && !need(s, k_child[i][1], page)) return 0;
    return 1;
}
static int place(int s, int type, int sub, int page, int x, int y)
{
    Mm2Stage *g = &s_st[s].def;
    if (g->nobj == MAXO || (type != T_ITEM && !need(s, type, page))) return 0;
    s_st[s].obj[g->nobj++] = (Mm2Obj){(uint8_t)page, (uint8_t)x, (uint8_t)y, (uint8_t)type, (uint8_t)sub};
    return 1;
}
/* The stage's own list ($C1:D2F5: u8 class, u8 type, u8 sub-type, u16 x, u16 y), as far as the route and the kinds here have it. An enemy just below
 * a room of the route comes up into it: it waits at the bottom. */
static int enemies(int s)
{
    const Mm7Look *l = mm6x7_look(s);
    if (!l) return 0;
    for (uint32_t a = 0x10000u + mm6x7_u16(0x1D2F5u + 2u * l->stage); !(mm6x7_u8(a) & 0x80); a += 7) {
        const int type = mm6x7_u8(a + 1), x = mm6x7_u16(a + 3);
        int y = mm6x7_u16(a + 5), p = mm6x9_page_of(MM6X_X9_MM7 + s, x >> 8, y >> 8);
        if (mm6x7_u8(a) != 3 || (type == T_ITEM ? mm6_en7x_item((uint8_t)type, mm6x7_u8(a + 2)) < 0 : kind_of(type) < 0)) continue;
        if (p < 0 && (y & 255) < 16 && y >= 256) { p = mm6x9_page_of(MM6X_X9_MM7 + s, x >> 8, (y >> 8) - 1); y = 239; }
        if (p < 0) continue;
        y &= 255;
        if (!place(s, type, mm6x7_u8(a + 2), p, x & 255, y > 239 ? 239 : y)) return 0;
    }
    return 1;
}
static int build(int s)
{
    static const char *const names[NST] = {"cloud"};
    const M4Layout *L = mm6x9_layout(MM6X_X9_MM7 + s);
    Mm2Stage *g = &s_st[s].def;
    memset(&s_st[s], 0, sizeof s_st[s]);
    s_last = 0;
    g->name = names[s];
    if (!L) return 0;
    for (int i = 0; i < NLIFT; ++i) if (k_lift[i].stage == s && !place(s, T_LIFT, 0, k_lift[i].page, k_lift[i].x, k_lift[i].y)) return 0;
    if (!enemies(s)) return 0;
    s_last = 1;
    if (!need(s, k_master[s], L->pages - 1)) return 0;
    for (unsigned i = 0; i < sizeof k_colour / sizeof k_colour[0]; ++i) {
        if (k_colour[i].stage != s) continue;
        if (g->nrooms) s_st[s].room[g->nrooms - 1].last = (uint8_t)(k_colour[i].page - 1);
        Mm2Room *rm = &s_st[s].room[g->nrooms++];
        rm->first = k_colour[i].page; rm->last = (uint8_t)(L->pages - 1);
        memcpy(rm->pal, k_colour[i].pal, sizeof rm->pal);
    }
    if (getenv("MM6X_DEBUG")) fprintf(stderr, "[enemies7x] %s: %u objects, %u kinds, %u + %u tiles\n", g->name, g->nobj, g->nkinds, s_st[s].nvt[0], s_st[s].nvt[1]);
    return 1;
}
int mm6_en7x_build(void)
{
    int n = 0;
    s_nk = s_nf = s_ns = 0;
    for (unsigned i = 0; i < MAXV; ++i) s_num[i] = (uint16_t)i;
    for (int s = 0; s < NST; ++s) {
        s_st[s].ok = 0;
        if (!mm6_crossover_has_mm7() || !mm6x9_layout(MM6X_X9_MM7 + s)) continue;
        s_st[s].ok = build(s);
        if (s_st[s].ok) ++n; else fprintf(stderr, "[enemies7x] MM7 stage %d: objects not decoded\n", s);
    }
    return n;
}
int mm6_en7x_boss(int k, Mm2Boss *b)
{
    if (!mm6_en7x_ready(k)) return 0;
    const int s = idx(k), t = kind_of(k_master[s]);
    memset(b, 0, sizeof *b);
    b->body = k_master[s]; b->intro = 1; b->pose = (uint8_t)(k_kind[t].n - INTRO - 1);
    b->probe_x = 11; b->probe_y = 37; b->iframes = 60;
    memcpy(b->pal, colours(s, 255), sizeof b->pal);
    return 1;
}
/* ---- his stage's intro ------------------------------------------------------ */
int mm6_en7x_name(int s, uint8_t px[16][96])
{
    enum { SET = 0x7F, BLOCK_NAMES = 132, X = -32, Y = -8 };
    static const uint8_t frame[NST] = {0}, k_of[16] = {1, 3, 3, 3, 2, 2, 2};   /* (colours 1-6 from white down, 15 the edge) */
    static uint8_t c[CANVAS][CANVAS];
    memset(c, 0, sizeof c);
    if (s < 0 || s >= NST || !load_block(BLOCK_NAMES) || !draw_set(SET, frame[s], 0, c)) return 0;
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 96; ++x) px[y][x] = k_of[c[MID + Y + y][MID + X + x]];
    return 1;
}
int mm6_en7x_intro(int k, int pose, int8_t oam[64][4], uint8_t chr[64][16], uint8_t pal[2][3])
{
    static const uint8_t k_pose[NST][3] = {{0, 1, 6}};  /* frames of his kind */
    if (!mm6_en7x_ready(k) || pose < 0 || pose > 2) return 0;
    const int s = idx(k);
    int i = 0;
    while (i < s_st[s].def.nkinds && s_kind[s_st[s].kind[i] - MM6_EN7X_KBASE].type != k_master[s]) ++i;
    if (i == s_st[s].def.nkinds) return 0;
    const Mm2Frame *f = mm6_en7x_frame((unsigned)s_kind[s_st[s].kind[i] - MM6_EN7X_KBASE].frame + k_pose[s][pose]);
    memcpy(pal, colours(s, 255), 6);
    int n = 0;
    for (; f && n < f->n && n < 64; ++n) {
        const Mm2Spr *p = mm6_en7x_spr(f->spr + (unsigned)n);
        const unsigned v = (unsigned)(p->attr >> 2 & 7) << 8 | p->chr;
        oam[n][0] = p->y; oam[n][1] = (int8_t)n; oam[n][2] = (int8_t)(p->attr & 3); oam[n][3] = p->x;
        memcpy(chr[n], s_chr[s][1] + (v - 256) * 16, 16);
    }
    return n;
}
static int last_room(int s) { return mm6_enemies_room() == s_st[s].def.nrooms - 1; }
void mm6_en7x_dma(int k)
{
    if (!mm6_en7x_ready(k)) return;
    const int s = idx(k), l = last_room(s);
    mm6_en9x_send(s_chr[s][l], s_num, s_st[s].nvt[l], NULL);
}
const uint8_t *mm6_en7x_vtile(int k, int attr, int tile)
{
    const unsigned v = (unsigned)(attr >> 2 & 7) << 8 | (unsigned)tile;
    if (!mm6_en7x_ready(k) || v < 256) return NULL;
    const int s = idx(k), l = last_room(s);
    return v - 256 >= s_st[s].nvt[l] ? NULL : s_chr[s][l] + (v - 256) * 16;
}

/* ---- behaviour ------------------------------------------------------------ */
/* Measured frame by frame in the running original. What is ours is said where it is.
 * stage RAM: 0-1 the frames since the stage was entered, modulo CLOCK (every lift's period divides it); 2-3 where the jets of a group turn */
enum { CLOCK = 1440 };
static int clock7(void) { const uint8_t *m = en_stage_ram(); return m[0] | m[1] << 8; }
void mm6_en7x_tick(int k)
{
    if (!mm6_en7x_ready(k)) return;
    const int t = (clock7() + 1) % CLOCK;
    en_stage_ram()[0] = (uint8_t)t; en_stage_ram()[1] = (uint8_t)(t >> 8);
}
int mm6_en7x_margin(uint8_t type) { return type == T_LIFT ? 96 : type == T_JET ? 160 : type == T_CHICK ? 32 : 0; }

/* sin of n / d of a turn, * 256 (Bhaskara's formula: within 0.2 %, and the same on every machine) */
static int sine(int n, int d)
{
    n %= d;
    const int neg = 2 * n >= d;
    const int32_t a = (neg ? 2 * n - d : 2 * n) * 1800 / d, p = a * (1800 - a) / 100;      /* a: tenths of a degree, 0-1799 */
    const int v = (int)(4 * p * 256 / (40500 - p));
    return neg ? -v : v;
}
static void ai_lift(Obj *o)
{
    const int32_t x0 = o->x, y0 = o->y;
    const int s = idx(o->stage);
    int t = clock7();
    if (!o->phase) {                                     /* which one: by where the list has it */
        for (int i = 0; i < NLIFT; ++i)
            if (k_lift[i].stage == s && px(o->x) == k_lift[i].page * 256 + k_lift[i].x && px(o->y) == k_lift[i].y) o->phase = i + 1;
        if (!o->phase) { o->fate = 2; return; }
    }
    const int i = o->phase - 1, d = k_lift[i].period;
    const int ride = en_rider(o);
    en_hold(o, t / 4 % 4);
    t += k_lift[i].at;
    o->x = (k_lift[i].page * 256 + k_lift[i].x) * 256 + k_lift[i].r * sine(t % d + d / 4, d);
    o->y = k_lift[i].y * 256 + k_lift[i].r * sine(t % d, d);
    o->right = 0;
    en_oneway(o);
    en_carry(o, ride, x0, y0);
}

static int dist_x(const Obj *o) { int x, y; en_player_pos(&x, &y); return x - px(o->x); }
static int dist_y(const Obj *o) { int x, y; en_player_pos(&x, &y); return y - px(o->y); }
static int fire(const Obj *o, uint8_t type, int dx, int dy, int vx, int vy)
{
    const int s = en_spawn(o->stage, type, px(o->x) + (o->right ? -dx : dx), px(o->y) + dy, o->right);
    if (s >= 0) en_set_speed(s, o->right ? -vx : vx, vy);
    return s;
}
/* what flies on and hurts: no shot stops it */
static void ai_shot(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer / 3 % o->kd->frames);
    o->timer = (o->timer + 1) & 255;
    en_move_free(o);
}
static void ai_bomb(Obj *o)
{
    ai_shot(o);
    en_gravity4(o);
    if (en_solid(en_tile(o->stage, px(o->x), px(o->y) + 6))) { SOUND(0x35); o->fate = 5; }
}

/* Four in a row, 32 px apart, 2 px a frame. The first turns when it is 32 px from the player, dives until it is at his height and flies on; the
 * others turn at the same place. */
static void ai_jet(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (!o->phase) {
        o->phase = 1; o->right = 0;
        if (!o->aux) {
            m[2] = m[3] = 0;
            for (int i = 1; i < 4; ++i) { const int s = en_spawn(o->stage, T_JET, px(o->x) + 32 * i, px(o->y), 0); if (s >= 0) W(O_AUX + s, i); }
        }
    }
    if (en_take_hits(o) == 2) return;
    const int turn = m[2] | m[3] << 8;
    ++o->timer;
    if (o->phase == 1 && (turn ? px(o->x) <= turn : dist_x(o) >= -32 && dist_x(o) < 64)) {
        if (!turn) { m[2] = (uint8_t)px(o->x); m[3] = (uint8_t)(px(o->x) >> 8); }
        o->phase = 2; o->timer = 0;
    }
    if (o->phase == 2 && dist_y(o) <= 8) o->phase = 3;
    if (o->phase == 2) { o->vx = 0xE4; o->vy = 0x1C9; en_hold(o, o->timer < 4 ? 3 : o->timer < 8 ? 4 : o->timer < 12 ? 5 : 6); }
    else { o->vx = -0x200; o->vy = 0; en_hold(o, o->timer / 2 % 3); }
    if (o->timer > 239) o->timer = 200;
    en_move_free(o);
}
/* It waits below the screen until the player is within 64 px, comes up 3 px a frame to his height, then sinks swinging to and fro. */
static void ai_top(Obj *o)
{
    o->timer = (o->timer + 1) & 255;
    en_hold(o, o->timer / 4 % 8);
    if (!o->phase) { o->phase = 1; o->y = 239 << 8; o->right = 0; }
    if (o->phase == 1) {
        o->hidden = 1; o->cls = 0;
        if (dist_x(o) < -62 || dist_x(o) > 62) return;
        o->phase = 2; o->hidden = 0; o->cls = (uint8_t)(0x10 | o->kd->contact);
    }
    if (en_take_hits(o) == 2) return;
    if (o->phase == 2) {
        o->vx = 0; o->vy = -0x300;
        if (dist_y(o) >= 0 || px(o->y) < 24) { o->phase = 3; o->aux = 1; o->vy = 0x140; }
    } else {
        o->vx += o->aux ? 0x40 : -0x40;
        if (o->vx >= 0x300 || o->vx <= -0x300) o->aux ^= 1;
    }
    en_move_free(o);
}
/* Steps of 36 px, swinging one foot over the other; back again where there is no more floor. aux: 0 to the left. */
static void ai_feet(Obj *o)
{
    static const uint8_t step[10] = {1, 2, 4, 6, 5, 5, 6, 4, 2, 1};
    if (en_take_hits(o) == 2) return;
    o->right = 0;
    if (!o->phase) { o->phase = 2; o->timer = 0; }
    if (o->phase == 2) {                                 /* on both feet */
        static const uint8_t blink[5] = {2, 1, 0, 1, 2};
        en_hold(o, blink[o->timer / 2 % 5]);
        if (++o->timer < 10) return;
        o->timer = 0;
        for (int i = 0; i < 2; ++i, o->aux ^= 1) {
            const int x = px(o->x) + (o->aux ? 36 + 24 : -36 - 24), y = px(o->y);
            if (en_solid(en_tile(o->stage, x, y + 20)) && !en_solid(en_tile(o->stage, x, y + 8))) { o->phase = 1; break; }
        }
        return;
    }
    const int k = o->timer / 2;
    en_hold(o, k == 9 ? 2 : o->aux ? 11 - k : 3 + k);
    if (!(o->timer & 1)) o->x += (o->aux ? 1 : -1) * step[k] * 256;
    if (++o->timer == 20) { o->phase = 2; o->timer = 0; }
}
/* Nothing hurts it. In MM7 a hit turns it over and the weather with it; here it only hangs in the air (upside down where it rains in MM7). */
static void ai_rain(Obj *o)
{
    static const uint8_t look[12] = {2, 3, 3, 2, 1, 0, 4, 5, 5, 4, 0, 1};
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); o->right = 0; }
    en_shield(o); en_take_hits(o);
    o->timer = (o->timer + 1) % 195;
    o->y = (o->aux - 6) * 256 + 16 * sine(o->timer % 65, 65);
    en_hold(o, look[o->timer * 12 / 195] + (px(o->x) >> 8 > 6 ? 6 : 0));
}
/* Up and down 20 px. Every 96 frames it fires three shots; when the player is right below or above it drops two bombs instead.
 * vx: frames to the next attack, vy: frames of the attack */
static void ai_cannon(Obj *o)
{
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); o->timer = 86; o->vx = 92; }
    if (en_take_hits(o) == 2) return;
    const int prop = R(0xF3) / 2 % 3;
    int body = 0;
    if (o->phase == 1) {
        en_face_player(o);
        o->timer = (o->timer + 1) % 172;
        o->y = o->aux * 256 + 20 * sine(o->timer, 172);
        body = o->vx > 60 && o->vx < 72;
        if (--o->vx <= 0) { const int d = dist_x(o); o->phase = d > -24 && d < 24 ? 3 : 2; o->vy = 0; }
    } else if (o->phase == 2) {
        const int k = o->vy % 18;
        if (k == 4) { SOUND(0x25); fire(o, T_SHOT, -20, 0, -0x200, 0); }
        body = k > 3 && k < 13 ? 2 : 0;
        if (++o->vy == 54) { o->phase = 1; o->vx = 96; }
    } else {
        if (o->vy == 31 || o->vy == 52) fire(o, T_BOMB, o->vy == 31 ? 10 : -10, 12, 0, 0);
        body = o->vy > 8 && o->vy < 60 ? 3 : 0;
        if (++o->vy == 72) { o->phase = 1; o->vx = 32; }
    }
    en_hold(o, body * 3 + prop);
}
/* Left at 2 px a frame; above the player it lets its egg go. */
static void ai_bird(Obj *o)
{
    if (en_take_hits(o) == 2) return;
    o->right = 0; o->vx = -0x200; o->vy = 0;
    o->timer = (o->timer + 1) & 255;
    if (!o->phase) {
        en_hold(o, o->timer / 3 % 3);
        if (dist_x(o) >= 0) { o->phase = 1; o->timer = 0; fire(o, T_EGG, 0, 23, 0, 0); }
    } else { en_hold(o, o->timer < 4 && o->phase == 1 ? 3 : 4 + o->timer / 4 % 3); if (o->timer > 8) o->phase = 2; }
    en_move_free(o);
}
/* It falls for 18 frames and breaks. MM7 has eight chicks in it, all in one go; MM6 has not the objects and sprites for them: five here. */
static void ai_egg(Obj *o)
{
    if (en_take_hits(o) == 2) return;
    en_hold(o, 0);
    en_gravity4(o); en_move_free(o);
    if (++o->timer < 18) return;
    for (int i = 0; i < 5; ++i) { const int s = en_spawn(o->stage, T_CHICK, px(o->x), px(o->y), 0); if (s >= 0) W(O_AUX + s, i); }
    o->fate = 5;
}
static void ai_chick(Obj *o)
{
    static const int8_t way[5][2] = {{0, 0}, {-1, -1}, {-1, 1}, {1, 1}, {1, -1}};
    if (en_take_hits(o) == 2) return;
    en_hold(o, o->timer / 3 % 3);
    if (o->phase) { en_move_free(o); o->timer = (o->timer + 1) & 255; return; }
    if (++o->timer < 10) return;
    if (o->timer < 40) { o->x += way[o->aux % 5][0] * 256; o->y += way[o->aux % 5][1] * 256; }
    if (o->timer < 88) return;
    const int dx = dist_x(o), dy = dist_y(o);
    int n = 1;
    while (n * n < dx * dx + dy * dy) ++n;
    o->vx = dx * 0x200 / n; o->vy = dy * 0x200 / n; o->right = dx > 0; o->phase = 1;
}
/* To the player in waves of 32 px, 1 px a frame; it turns when it is well past him. vy: where in its wave it is */
static void ai_helmet(Obj *o)
{
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); en_face_player(o); }
    if (en_take_hits(o) == 2) return;
    o->timer = (o->timer + 1) & 255;
    en_hold(o, o->timer / 3 % 4);
    if (dist_x(o) > 64) o->right = 1;
    if (dist_x(o) < -64) o->right = 0;
    o->vy = (o->vy + 1) % 264;
    o->x += o->right ? 0x100 : -0x100;
    o->y = o->aux * 256 - 32 * sine(o->vy, 264);
}
/* Behind his shield shots bounce off. He shoots, or jumps when the player is close; both leave him open. */
static void ai_soldier(Obj *o)
{
    const uint8_t hurts = o->kd->contact;
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); en_face_player(o); }
    ++o->timer;
    o->cls = (uint8_t)(0x30 | hurts);
    switch (o->phase) {
    case 1:
        en_hold(o, 0);
        if (o->timer < 32) break;
        en_face_player(o); o->timer = 0;
        o->phase = dist_x(o) > -56 && dist_x(o) < 56 ? 3 : 2;
        break;
    case 2:
        en_hold(o, o->timer < 17 ? 1 : o->timer < 35 ? 0 : o->timer < 38 ? 2 : o->timer < 46 ? 4 : 3);
        if (o->timer >= 35) o->cls = (uint8_t)(0x10 | hurts);
        if (o->timer == 39) { SOUND(0x25); fire(o, T_BLAST, -26, 3, -0x400, 0); }
        if (o->timer == 100) { o->phase = 1; o->timer = 0; }
        break;
    case 3:
        en_hold(o, o->timer < 4 ? 5 : 6); o->cls = (uint8_t)(0x10 | hurts);
        if (o->timer == 10) { o->phase = 4; o->vx = 0; o->vy = -0x49A; }
        break;
    case 4:
        en_hold(o, o->vy < 0 ? 7 : 8); o->cls = (uint8_t)(0x10 | hurts);
        o->y += o->vy; o->vy += 0x3B;
        if (o->y >= o->aux * 256) { o->y = o->aux * 256; o->phase = 5; o->timer = 0; }
        break;
    default:
        en_hold(o, 6); o->cls = (uint8_t)(0x10 | hurts);
        if (o->timer == 10) { o->phase = 1; o->timer = 0; }
    }
    en_take_hits(o);
}
/* To and fro on its floor, 32 frames of rest at each end. (In MM7 its upper half flies off when it is hit.) */
static void ai_walker(Obj *o)
{
    if (!o->phase) { o->phase = 1; o->y -= 8 << 8; o->right = 0; }
    if (en_take_hits(o) == 2) return;
    if (o->phase == 2) { if (++o->timer < 32) return; o->phase = 1; o->timer = 0; o->right ^= 1; }
    const int x = px(o->x) + (o->right ? 17 : -17), y = px(o->y);
    if (!en_solid(en_tile(o->stage, x, y + 28)) || en_solid(en_tile(o->stage, x, y + 12))) { o->phase = 2; o->timer = 0; return; }
    en_hold(o, o->timer / 3 % 3);
    o->timer = (o->timer + 1) % 9;
    o->x += o->right ? 0x100 : -0x100;
}
/* It draws the player in for 131 frames, 1 px a frame, turns its fan over (92 frames) and blows him away for as long. vy: the clock, aux: 1 blows.
 * How far it reaches is ours: 128 px to its front. */
static void ai_fan(Obj *o)
{
    static const uint8_t turn[23] = {0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 3, 3, 4, 4, 5, 5, 2, 2, 2, 1, 1, 0};
    o->right = 0;
    if (en_take_hits(o) == 2) return;
    if (o->vy < 131) {
        const int dx = dist_x(o), dy = dist_y(o);
        en_hold(o, 6 + (o->vy >> 1 & 1));
        if (dx > -128 && dx < -20 && dy > -40 && dy < 40) en_push_player(o->stage, o->aux ? -0x100 : 0x100);
    } else en_hold(o, turn[(o->vy - 131) / 4]);
    if (++o->vy == 223) { o->vy = 0; o->aux ^= 1; }
}
/* Cloud Man, as MM7 has him, 28 energy. He hovers 37 px above his feet's floor.
 *   Storm: he waits 48 frames, a bolt comes down on him (19), it charges him (42), he raises his arms (11) and strikes: two balls run off to
 *   each side, the second pair 9 frames after the first (20); 64 frames of rest. Three times in a row.
 *   Flight: up 20 px, over the player and back 2 px a frame, then to him, slower, and down on him.
 *   Strike: up 92 px, a bolt charges him there, he points and sends it down below him, and comes down.
 * In MM7 the storm pushes nobody, but darkens the picture: not here. MM7 has pits at the room's sides, here there is floor.
 * phase: what he does, timer: its frames, aux: which attack is next (low three bits), the way he flies (bit 3), the passes (from bit 4) */
enum { B_WAIT, B_IDLE, B_CALL, B_CHARGE, B_ARMS, B_STRIKE, B_REST, B_UP, B_FLY, B_BRAKE, B_DOWN,
       B_RISE, B_HOVER, B_CALL2, B_CHARGE2, B_AIM, B_SHOOT, B_LAND };
static void ai_cloud(Obj *o)
{
    enum { HOME = 192 - 37, HIGH = HOME - 92, FAST = 0x220, SLOW = 0x130 };
    static const uint8_t spark[14] = {3, 4, 4, 5, 5, 4, 4, 3, 4, 4, 5, 5, 4, 4}, sway[4] = {0, 1, 2, 1};
    if (en_boss_hits(o) == 2) return;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    const int t = o->timer, dx = dist_x(o), x = px(o->x) & 255;
    int f = sway[t / 8 % 4], next = -1;
    switch (o->phase) {
    case B_WAIT:
        en_face_player(o);
        if (t == 31) next = (o->aux & 7) < 3 ? B_IDLE : (o->aux & 7) == 3 ? B_UP : B_RISE;
        break;
    case B_IDLE: if (t == 47) next = B_CALL; break;
    case B_CALL:
    case B_CALL2:                                        /* the bolt goes as far as his top */
        if (!t) { const int s = fire(o, T_BOLT, 0, 0, 0, 0); if (s >= 0) { W(O_Y + s, 8); W(O_AUX + s, px(o->y) - 28); W(O_PHASE + s, 1); } }
        if (t == (o->phase == B_CALL ? 18 : 8)) next = o->phase + 1;
        break;
    case B_CHARGE:
    case B_CHARGE2:
        if (!t) SOUND(0x35);
        f = spark[t / 3 % 14];
        if (t == 41) next = o->phase + 1;
        break;
    case B_ARMS: f = t < 7 ? sway[t / 2 % 4] : 7; if (t == 10) next = B_STRIKE; break;
    case B_STRIKE:
        f = 8;
        if (!t || t == 9) {
            SOUND(0x25);
            for (int r = 0; r < 2; ++r) { const int s = en_spawn(o->stage, T_BALL, px(o->x), px(o->y) + 31, r); if (s >= 0) en_set_speed(s, r ? 0x200 : -0x200, 0); }
        }
        if (t == 19) next = B_REST;
        break;
    case B_REST: if (t == 63) { ++o->aux; next = (o->aux & 7) < 3 ? B_IDLE : B_WAIT; } break;
    case B_UP:
        o->y -= 0x100;
        if (t == 19) { o->aux = (uint8_t)((o->aux & 7) | (dx > 0 ? 8 : 0)); o->right = dx > 0; next = B_FLY; }
        break;
    case B_FLY: {
        const int way = o->aux & 8 ? 1 : -1, pass = o->aux >> 4, top = pass < 2 ? FAST : SLOW;
        o->vx += way * 0x20;
        if (o->vx * way > top) o->vx = way * top;
        o->x += o->vx;
        if (dx * way <= (pass < 2 ? -72 : 12) || (way > 0 ? x >= 206 : x < 58)) next = B_BRAKE;
        break;
    }
    case B_BRAKE:
        o->vx -= o->vx / 8;
        if (x > 40 && x < 216) o->x += o->vx;
        if (t == 15) {
            o->vx = 0; o->right = dx > 0;
            if (o->aux >> 4 == 2) next = B_DOWN;
            else { o->aux = (uint8_t)((o->aux & 7) + (o->aux >> 4 << 4) + 16 + (dx > 0 ? 8 : 0)); next = B_FLY; }
        }
        break;
    case B_DOWN: o->y += 0x100; if (t == 19) { o->aux = 4; next = B_WAIT; } break;
    case B_RISE:
        o->vy = -0x100 - 0x20 * t;
        o->y += o->vy;
        if (px(o->y) <= HIGH) { o->y = HIGH * 256; next = B_HOVER; }
        break;
    case B_HOVER: if (t == 47) next = B_CALL2; break;
    case B_AIM: f = t < 7 ? sway[t / 2 % 4] : 6; if (t == 7) next = B_SHOOT; break;
    case B_SHOOT:
        f = 6;
        if (!t) { SOUND(0x25); const int s = fire(o, T_BOLT, 0, 32, 0, 0); if (s >= 0) { W(O_AUX + s, px(o->y) + 32); W(O_PHASE + s, 2); } }
        if (t == 15) next = B_LAND;
        break;
    case B_LAND:
        o->y += 0x200;
        if (px(o->y) >= HOME) { o->y = HOME * 256; o->aux = 0; next = B_WAIT; }
        break;
    }
    en_hold(o, f);
    if (next < 0) o->timer = t + 1; else { o->phase = next; o->timer = 0; }
}
/* Its tip falls 11 px a frame, then the rest of it follows into what it met. phase 1: from the top of the screen down to y = aux (Cloud Man);
 * 2: out of his cloud at y = aux down to the floor; 3: it has met it. vx: frames since */
static void ai_bolt(Obj *o)
{
    enum { V = 11, FLOOR = 192 };
    const int from = o->phase == 2 ? o->aux : 0;
    int len;
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    o->timer = (o->timer + 1) & 255;
    if (o->phase < 3) {
        const int to = o->phase == 1 ? o->aux : FLOOR;
        o->y += V << 8;
        len = px(o->y) - from;
        if (px(o->y) >= to) { len = to - from; o->y = to << 8; o->phase = 3; o->vy = len > 16 * BOLT + 10 ? 16 * BOLT + 10 : len; }
    } else { o->vy -= V; len = o->vy; }
    int n = (len - 10) / 16;
    if (n > BOLT) n = BOLT;
    if (o->phase == 3 && n < 1) { o->fate = 2; return; }
    if (n < 1) { o->hidden = 1; n = 1; }
    en_hold(o, n - 1 + (o->timer / 2 & 1 ? BOLT : 0));
}
/* 2 px a frame at first, faster by 36 / 256 each frame, along the floor to the wall */
static void ai_ball(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer / 2 % 4);
    o->timer = (o->timer + 1) & 7;
    o->vx += o->vx > 0 ? 36 : -36;
    en_move_free(o);
    if (en_solid(en_tile(o->stage, px(o->x) + (o->vx > 0 ? 10 : -10), px(o->y)))) o->fate = 5;
}
AiFn mm6_ai7(uint8_t type)
{
    switch (type) {
    case T_LIFT: return ai_lift;
    case T_JET: return ai_jet;
    case T_TOP: return ai_top;
    case T_FEET: return ai_feet;
    case T_RAIN: return ai_rain;
    case T_CANNON: return ai_cannon;
    case T_BIRD: return ai_bird;
    case T_HELMET: return ai_helmet;
    case T_SHIELD: return ai_soldier;
    case T_WALKER: return ai_walker;
    case T_FAN: return ai_fan;
    case T_EGG: return ai_egg;
    case T_CHICK: return ai_chick;
    case T_BOMB: return ai_bomb;
    case T_CLOUD: return ai_cloud;
    case T_BOLT: return ai_bolt;
    case T_BALL: return ai_ball;
    case T_SHOT: case T_BLAST: return ai_shot;
    }
    return NULL;
}
