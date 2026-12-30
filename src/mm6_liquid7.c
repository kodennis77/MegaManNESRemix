/* [MM7] The liquids of Burst Man's laboratory.
 *
 * Measured in the running original ($0BE2: the surface; $0C04 x, $0C07 y):
 *   Orange, pages 6 to 13: a third of the room is free in the first three, the rest is full. He walks as in the air; gravity is .20, half of it, and he falls at
 *   4.20 at most. He jumps with the same 5.B4, so nearly twice as high.
 *   Purple, page 13 once the crab machine is beaten, 14, and pages 15-17 and 23-27, where it goes up and down between rows 80 and 207, about 12 s a round.
 *   It carries him up, .C0 a frame: his speed goes there by .3C a frame, he cannot jump in it, and Down does nothing. At the surface he rests with his feet
 *   26 px under it, walks, and jumps as from a floor.
 * That floor is an object that nobody sees, right under him (mm6_burst7.h, ai_raft): MM6 knows all about standing on those.
 *
 * MM7 mixes the liquid's colour with the picture (the SNES' colour math). Here it is the picture's own NES colours, exchanged below the surface: before
 * the sprites are drawn, so they keep theirs (mm6_view.c). The console's own picture (--screenshot) does not have it. */
#include "mm6_liquid7.h"
#include "mm6_crossover.h"
#include "mm6_crossover7.h"
#include "mm6_crossover9.h"
#include "mm6_enemies_ai.h"
#include "mm6_keep.h"
#include "mm6_weapons.h"
#include "mm6_wget.h"
#include "cyc_mod.h"
#include "cyc_render.h"
#include <string.h>

void mm6_view_overlay_liquid7(int on);                  /* mm6_view.c */
enum { BURST = 6, WILY3 = 12, W3_IN = 23, W3_UP = 31, W3_TOP = 112, FULL = 80, TIDE = 720, LOW = 207, SLACK = 1, FEET = 12, FLOOD = 96 };
static struct { uint8_t rest, flood; } s;                /* the page the picture stood on last; page 13: frames since the purple one came */

static int here(void) { return !cyc_mod_isolated() && (mm6_crossover_current() == MM6X_MM7_FIRST + BURST || mm6_crossover_current() == MM6X_MM7_FIRST + WILY3); }
static int wily(void) { return mm6_crossover_current() == MM6X_MM7_FIRST + WILY3; }
int mm6_liquid7_crab(void) { return !here() ? -1 : wily() ? LQ_CRAB3 : LQ_CRAB; }
static int tide(void)
{
    const uint8_t *m = en_stage_ram();
    const int t = (m[0] | m[1] << 8) % TIDE, half = TIDE / 2, d = t < half ? t : TIDE - t;         /* 0: low, half: high */
    const int e = d < half / 2 ? d : half - d, q = (127 * e * e + half * half / 4) / (half * half / 2);   /* 0 - 63 */
    return d < half / 2 ? LOW - q : FULL + q;
}
int mm6_liquid7_surface(int page, int *kind)
{
    *kind = LQ_NONE;
    if (wily()) {                                        /* Wily 3: down through the orange one, and up in the purple one */
        if (page < W3_IN || page > W3_UP) return 240;
        *kind = page > LQ_CRAB3 || (page == LQ_CRAB3 && s.flood >= FLOOD) ? LQ_PURPLE : LQ_ORANGE;
        return page == W3_IN || page == W3_UP ? W3_TOP : 0;
    }
    if (page >= 6 && page <= LQ_CRAB) {
        *kind = page == LQ_CRAB && s.flood >= FLOOD ? LQ_PURPLE : LQ_ORANGE;
        return page <= 8 ? FULL : 0;
    }
    if (page == LQ_CRAB + 1) { *kind = LQ_PURPLE; return 0; }
    if ((page > LQ_CRAB + 1 && page <= 17) || (page >= 23 && page <= 27)) { *kind = LQ_PURPLE; return tide(); }
    return 240;
}
int mm6_liquid7_deep(void)
{
    int kind;
    if (!here() || R(0x4B4)) return 0;
    const int top = mm6_liquid7_surface(R(0x46F), &kind);
    return kind == LQ_PURPLE && (!top || R(0x4CB) + FEET > top + LQ_FLOAT + SLACK);
}
int mm6_liquid7_move(int vy, int ground, int *lift)
{
    int kind;
    *lift = 0;
    if (!here() || R(0x4B4)) return vy;
    const int top = mm6_liquid7_surface(R(0x46F), &kind), feet = R(0x4CB) + FEET;
    if (kind == LQ_ORANGE && !ground && feet > top + 16) return (vy > 0x420 ? 0x420 : vy) - 0x20;
    if (kind != LQ_PURPLE || (top && feet <= top + LQ_FLOAT + SLACK)) return vy;
    if (ground) *lift = 1;
    vy = ground ? 0 : (vy & ~15) - 0x3C;
    if (vy < -0xC0) vy = -0xC0;
    if (top && feet <= top + LQ_FLOAT + SLACK + 2 && vy < 0) vy = 0x10;       /* there: onto the floor */
    return (vy & ~15) - 0x40;                            /* (not $C at the end: MM6 would take it for a jump, and stop it) */
}
void mm6_liquid7_tick(int on)
{
    if (!on) { mm6_view_overlay_liquid7(0); return; }
    if (!R(0xF9)) s.rest = R(0x57);
    if (R(0x46F) == mm6_liquid7_crab() && mm6x_group_on(mm6_crossover_current(), M7_SW_OUT)) { if (s.flood < FLOOD) ++s.flood; }
    else if (R(0x46F) < mm6_liquid7_crab()) s.flood = 0;
    mm6_view_overlay_liquid7(1);
}

/* ---- the picture ------------------------------------------------------------ */
static uint8_t tint(int kind, int c)
{
    static const uint8_t k[2][4][3] = {   /* [liquid][how light][black and greys, warm and green, blue] */
        {{0x07, 0x08, 0x08}, {0x17, 0x18, 0x18}, {0x27, 0x28, 0x28}, {0x37, 0x37, 0x37}},
        {{0x04, 0x04, 0x03}, {0x13, 0x14, 0x13}, {0x23, 0x24, 0x23}, {0x34, 0x34, 0x33}}};
    const int h = c & 15, black = h > 12, light = black ? 0 : h ? c >> 4 : c == 0x00 ? 1 : c == 0x10 ? 2 : 3;
    return k[kind - 1][light][black || !h ? 0 : h < 5 || h > 11 ? 2 : 1];
}
static uint32_t s_from[64], s_to[2][64], s_foam[2];
static int s_have;
static void colours(void)
{
    for (int i = 0; i < 64; ++i) {
        s_from[i] = cyc_render_color_value((uint8_t)i);
        for (int k = 1; k <= 2; ++k) s_to[k - 1][i] = cyc_render_color_value(tint(k, i));
    }
    s_foam[0] = cyc_render_color_value(0x37); s_foam[1] = cyc_render_color_value(0x34);
    s_have = 1;
}
static uint32_t dyed(int kind, uint32_t c)
{
    static uint32_t was[2], is[2];                       /* (runs of one colour) */
    if (s_have && was[kind - 1] == c && is[kind - 1]) return is[kind - 1];
    int i = 0;
    while (i < 64 && s_from[i] != c) ++i;
    was[kind - 1] = c;
    return is[kind - 1] = i < 64 ? s_to[kind - 1][i] : c;
}
/* the room that row y shows, and which row of it */
static int room_of(int y, int page, int *row)
{
    const int v = cyc_render_line_scroll_y(y) % 240, first = cyc_render_line_scroll_y(0) % 240;
    *row = v;
    if (!R(0xF9)) return page;
    const int st = MM6X_X9_MM7 + mm6_crossover_current() - MM6X_MM7_FIRST, other = R(0x46F) != s.rest ? R(0x46F) : R(0x57);
    int x0, y0, x1, y1;
    if (other == s.rest || !mm6x9_at(st, s.rest, &x0, &y0) || !mm6x9_at(st, other, &x1, &y1) || y0 == y1) return page;
    const int upper = y0 < y1 ? s.rest : other, lower = y0 < y1 ? other : s.rest;
    return v >= first ? upper : lower;
}
/* the stage is what the picture shows: not a menu, not the screens after it, and there is light */
static int shown(void)
{
    if (!here() || mm6_crossover_menu() || mm6_weapons_menu_open() || mm6_wget_on()) return 0;
    for (int i = 0; i < 16; ++i) if (i % 4 && (cyc_render_palette(i) & 15) < 13) return 1;
    return 0;
}
int mm6_liquid7_paint(uint32_t *out, int W, int origin, const uint32_t *only)
{
    if (!shown()) return 0;
    int near = 0, kind;
    for (int p = R(0x57) - 1; p <= R(0x57) + 2; ++p) near |= p >= 0 && mm6_liquid7_surface(p, &kind) < 240;
    if (!near || !out) return near;
    colours();
    const uint8_t *m = en_stage_ram();
    const int cam = CAM_X, wave = (m[0] | m[1] << 8) / 8;
    for (int y = 0; y < 240; ++y)
        for (int x = 0; x < W; ++x) {
            const int wx = cam + x - origin, page = wx < 0 ? 0 : wx >> 8;
            int row;
            if (x >= origin && x < origin + 8 && !(cyc_render_line_mask(y) & 2)) continue;   /* (the console leaves these columns black) */
            const int p = room_of(y, page, &row), top = mm6_liquid7_surface(p, &kind);
            if (kind == LQ_NONE || row < top || (only && (x < origin || x >= origin + 256 || out[y * W + x] != only[y * 256 + x - origin]))) continue;
            if (p == mm6_liquid7_crab() && kind == LQ_ORANGE && s.flood && row >= 240 - 240 * s.flood / FLOOD) kind = LQ_PURPLE;   /* it wells up from the floor */
            uint32_t *q = out + y * W + x;
            *q = top && row < top + 2 && (row == top) == (((wx + wave) & 15) < 8) ? s_foam[kind - 1] : dyed(kind, *q);
        }
    return 1;
}
NES_MOD_CONSTRUCTOR(keep_mm6_liquid7) { MM6_KEEP("liquid7", s); }
