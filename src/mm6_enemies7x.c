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
enum { T_LIFT = 18 };                                    /* MM7's own numbers */

/* (The cloud hides MM7's player up to the hips. MM6's is smaller, so he stands 5 px higher in it: 34, not 24.) */
/* first .. first + n - 1 of the set are the kind's frames, each over frame `under` + i % nunder of it when nunder is not 0 */
static const struct { uint8_t type, set, block; uint16_t pal; const char *name; uint8_t w, h, hp, contact, first, n, under, nunder; } k_kind[] = {
    {T_LIFT, 0x07, 0x0B, 0x0F, "Cloud lift", 48, 34, 0x7F, 0, 4, 1, 0, 4},
};
enum { NKIND = sizeof k_kind / sizeof k_kind[0] };
/* The sprite colours of the pages from `page` on */
static const struct { uint8_t stage, page, pal[2][3]; } k_colour[] = {
    {0, 0, {{0x0F, 0x32, 0x30}, {0x0F, 0x16, 0x27}}},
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
static Mm2Anim s_anim[MAXK];
static uint8_t s_chr[NST][MAXV * 16];
static uint16_t s_num[MAXV];                             /* a stage's tile n is tile n of its s_chr */
static unsigned s_nk, s_nf, s_ns;
static struct { int ok; Mm2Stage def; Mm2Obj obj[MAXO]; Mm2Room room[MAXR]; uint16_t kind[MAXK]; uint16_t nvt; } s_st[NST];

static int idx(int k) { return k - MM6X_MM7_FIRST; }
int mm6_en7x_ready(int k) { return mm6x_is_mm7(k) && s_st[idx(k)].ok; }
const Mm2Stage *mm6_en7x_stage(int k) { return &s_st[idx(k)].def; }
const Mm2Obj *mm6_en7x_obj(int k, unsigned i) { return &s_st[idx(k)].obj[i]; }
const Mm2Room *mm6_en7x_room(int k, unsigned r) { return &s_st[idx(k)].room[r]; }
unsigned mm6_en7x_stage_kind(int k, unsigned i) { return s_st[idx(k)].kind[i]; }
const Mm2Kind *mm6_en7x_kind(unsigned i) { return i - MM6_EN7X_KBASE < s_nk ? &s_kind[i - MM6_EN7X_KBASE] : NULL; }
const Mm2Frame *mm6_en7x_frame(unsigned i) { return i - MM6_EN7X_FBASE < s_nf ? &s_frame[i - MM6_EN7X_FBASE] : NULL; }
const Mm2Spr *mm6_en7x_spr(unsigned i) { return i - MM6_EN7X_SBASE < s_ns ? &s_spr[i - MM6_EN7X_SBASE] : NULL; }
const Mm2Anim *mm6_en7x_anim(unsigned i) { return i - MM6_EN7X_ABASE < s_nk ? &s_anim[i - MM6_EN7X_ABASE] : NULL; }

/* ---- pictures ------------------------------------------------------------ */
static uint8_t s_vram[VTILES * 32];
static uint16_t s_far[16][64];                           /* [colour of the set][NES colour] */

static int load_set(int t)
{
    static uint8_t data[0x10000];
    uint8_t rgb[16 * 3];
    const unsigned len = mm6x7_unpack(k_kind[t].block, data, sizeof data);
    uint32_t a = LAYOUTS + mm6x7_u16(LAYOUTS + 2u * k_kind[t].block);
    memset(s_vram, 0, sizeof s_vram);
    if (!len || !mm6x7_colours(k_kind[t].pal, rgb)) return 0;
    if (!mm6x7_u8(a)) memcpy(s_vram, data, len < sizeof s_vram ? len : sizeof s_vram);
    else for (unsigned at = 0, last = 0; !last; a += 2) {
        const unsigned n = mm6x7_u8(a) * 16u, f = mm6x7_u8(a + 1), to = (f & 0x3F) * 512u;
        if (at + n > len || to + n > sizeof s_vram) return 0;
        memcpy(s_vram + to, data + at, n);
        at += n; last = f & 0x80;
    }
    mm6x7_far(rgb, 16, s_far);
    return 1;
}
/* Frame f of the set onto the canvas: its colours, 0 nothing. The first sprite of a frame is in front. */
static int draw(int t, unsigned f, uint8_t c[CANVAS][CANVAS])
{
    const uint32_t a = mm6x7_ptr((FRAMES & 0x70000u) + mm6x7_u16(FRAMES + 2u * k_kind[t].set) + 3 * f);
    for (unsigned i = mm6x7_u8(a); i--; ) {
        const uint32_t p = a + 1 + 4 * i;
        const int x0 = MID + (int8_t)mm6x7_u8(p), y0 = MID + (int8_t)mm6x7_u8(p + 1), size = mm6x7_u8(p + 3) & 1 ? 16 : 8;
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
/* The canvas as the next frame, in the colours pal */
static int cut(int s, uint8_t c[CANVAS][CANVAS], const uint8_t pal[2][3])
{
    int best = 1 << 30, bx = 0, by = 0;
    if (s_nf == MAXF) return 0;
    for (int o = 0; o < 64; ++o) {                       /* the grid with the fewest cells */
        int n = 0;
        for (int y = o >> 3; y + 8 <= CANVAS; y += 8)
            for (int x = o & 7; x + 8 <= CANVAS; x += 8) {
                int any = 0;
                for (int i = 0; i < 64 && !any; ++i) any = c[y + i / 8][x + i % 8];
                n += any;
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
                    any = 1;
                    for (int j = 1; j < 3; ++j) if (s_far[v][pal[r][j]] < s_far[v][pal[r][k]]) k = j;
                    err[r] += s_far[v][pal[r][k]];
                    b[r][i / 8] |= (uint8_t)((k + 1 & 1) << (7 - i % 8)); b[r][8 + i / 8] |= (uint8_t)((k + 1 >> 1) << (7 - i % 8));
                }
            if (!any) continue;
            const int r = err[1] < err[0];
            unsigned v = 0;
            while (v < s_st[s].nvt && memcmp(s_chr[s] + v * 16, b[r], 16)) ++v;
            if (v == MAXV || s_ns == MAXS) return 0;
            if (v == s_st[s].nvt) memcpy(s_chr[s] + 16 * s_st[s].nvt++, b[r], 16);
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
    kd->frame = (uint16_t)(MM6_EN7X_FBASE + s_nf); kd->anim = (uint16_t)(MM6_EN7X_ABASE + s_nk); kd->nanims = 1;
    const int under = k_kind[t].nunder, n = under > k_kind[t].n ? under : k_kind[t].n;
    for (int i = 0; i < n; ++i) {
        memset(c, 0, sizeof c);
        if (under && !draw(t, (unsigned)(k_kind[t].under + i % under), c)) return 0;
        if (!draw(t, (unsigned)(k_kind[t].first + i % k_kind[t].n), c) || !cut(s, c, colours(s, page))) return 0;
    }
    kd->frames = (uint8_t)n;
    s_anim[s_nk].id = 0; s_anim[s_nk].first = 0; s_anim[s_nk].n = kd->frames;
    s_st[s].kind[s_st[s].def.nkinds++] = (uint16_t)(MM6_EN7X_KBASE + s_nk++);
    return 1;
}

/* ---- the stages ----------------------------------------------------------- */
static int place(int s, int type, int page, int x, int y)
{
    Mm2Stage *g = &s_st[s].def;
    int t = 0, have = 0;
    while (t < NKIND && k_kind[t].type != type) ++t;
    if (t == NKIND || g->nobj == MAXO) return 0;
    for (int i = 0; i < g->nkinds; ++i) have |= s_kind[s_st[s].kind[i] - MM6_EN7X_KBASE].type == type;
    if (!have && !make_kind(s, t, page)) return 0;
    s_st[s].obj[g->nobj++] = (Mm2Obj){(uint8_t)page, (uint8_t)x, (uint8_t)y, (uint8_t)type, 0};
    return 1;
}
static int build(int s)
{
    static const char *const names[NST] = {"cloud"};
    const M4Layout *L = mm6x9_layout(MM6X_X9_MM7 + s);
    Mm2Stage *g = &s_st[s].def;
    memset(&s_st[s], 0, sizeof s_st[s]);
    g->name = names[s];
    if (!L) return 0;
    for (int i = 0; i < NLIFT; ++i) if (k_lift[i].stage == s && !place(s, T_LIFT, k_lift[i].page, k_lift[i].x, k_lift[i].y)) return 0;
    for (unsigned i = 0; i < sizeof k_colour / sizeof k_colour[0]; ++i) {
        if (k_colour[i].stage != s) continue;
        if (g->nrooms) s_st[s].room[g->nrooms - 1].last = (uint8_t)(k_colour[i].page - 1);
        Mm2Room *rm = &s_st[s].room[g->nrooms++];
        rm->first = k_colour[i].page; rm->last = (uint8_t)(L->pages - 1);
        memcpy(rm->pal, k_colour[i].pal, sizeof rm->pal);
    }
    if (getenv("MM6X_DEBUG")) fprintf(stderr, "[enemies7x] %s: %u objects, %u kinds, %u tiles\n", g->name, g->nobj, g->nkinds, s_st[s].nvt);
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
void mm6_en7x_dma(int k) { if (mm6_en7x_ready(k)) mm6_en9x_send(s_chr[idx(k)], s_num, s_st[idx(k)].nvt, NULL); }
const uint8_t *mm6_en7x_vtile(int k, int attr, int tile)
{
    const unsigned v = (unsigned)(attr >> 2 & 7) << 8 | (unsigned)tile;
    return !mm6_en7x_ready(k) || v < 256 || v - 256 >= s_st[idx(k)].nvt ? NULL : s_chr[idx(k)] + (v - 256) * 16;
}

/* ---- behaviour ------------------------------------------------------------ */
/* stage RAM: 0-1 the frames since the stage was entered, modulo CLOCK (every lift's period divides it) */
enum { CLOCK = 1440 };
static int clock7(void) { const uint8_t *m = en_stage_ram(); return m[0] | m[1] << 8; }
void mm6_en7x_tick(int k)
{
    if (!mm6_en7x_ready(k)) return;
    const int t = (clock7() + 1) % CLOCK;
    en_stage_ram()[0] = (uint8_t)t; en_stage_ram()[1] = (uint8_t)(t >> 8);
}
int mm6_en7x_margin(uint8_t type) { return type == T_LIFT ? 96 : 0; }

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
AiFn mm6_ai7(uint8_t type) { return type == T_LIFT ? ai_lift : NULL; }
