/* [MM7] Mega Man 7's stages without a Robot Master: the flow (mm6_wily7.h; made after mm6_spec10.c and mm6_wily10.c).
 * State: savestate record "mm6.wily7"; the stages cleared in save version 33. */
#include "mm6_wily7.h"
#include "mm6_crossover.h"
#include "mm6_crossover9.h"
#include "mm6_save.h"
#include "mm6_select.h"
#include "cyc_mod.h"
#include "mm6_boss2w.h"
#include "mod_savestate.h"
#include "mod_function_hooks.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define R(a) cyc_mod_peek((uint16_t)(a))
#define W_(a, v) cyc_mod_poke((uint16_t)(a), (uint8_t)(v))
#define SS_VERSION 2
#define SS_LEN1 8                                         /* version 1: up to frames */
static struct {
    uint8_t version, beaten, live, pick;                      /* live: one of them is loaded and playing; 2 cleared */
    uint16_t down, frames;                               /* down: frames left until the clear (0 none) */
    /* Wily 4 (version 2) */
    uint8_t won;                                         /* the refights won: bit = stage slot of the Robot Master */
    uint8_t rm;                                          /* the refight running: his slot + 1 */
    uint8_t floor, moving;                               /* the lift's floor (0 the top one); it goes there */
    uint16_t pos;                                        /* how far it has gone down */
    uint8_t beam;                                        /* a teleport out runs: 1 the teleporter, 2 + slot a door, 10 the last refight is won */
    uint8_t warp;                                        /* a boss's end leads to this page */
    uint8_t land, lx, ly, hp;                            /* the load puts him there, without READY; hp: bit 7, his energy kept */
} S;
_Static_assert(offsetof(__typeof__(S), won) == SS_LEN1, "version 1's length");
static int s_on;
static int cur(void) { return mm6_crossover_current(); }

uint8_t mm6_wily7_beaten(void) { return S.beaten; }
void mm6_wily7_set_beaten(uint8_t mask) { S.beaten = mask; }
enum { COUNT = MM6X_MM7_FIRST + MM6X_MM7_STAGES - MM6X_MM7X_FIRST };
int mm6_wily7_count(void) { return COUNT; }
int mm6_wily7_next(void) { for (int i = 0; i < COUNT; ++i) if (!(S.beaten >> i & 1)) return i; return S.pick < COUNT ? S.pick : 0; }
void mm6_wily7_pick(int i) { S.pick = (uint8_t)(i < 0 || i >= COUNT ? 0 : i); }
int mm6_wily7_stage(void) { const int k = MM6X_MM7X_FIRST + (S.pick < COUNT ? S.pick : 0); return s_on && mm6_crossover_stage_ready(k) ? k : -1; }
int mm6_wily7_open(void) { return mm6_wily7_stage() >= 0; }
const char *mm6_wily7_name(int k)
{
    static const char *const name[COUNT] = {"OPENING", "MUSEUM", "WILY 1", "WILY 2", "WILY 3", "WILY 4"};
    return k >= MM6X_MM7X_FIRST && k < MM6X_MM7X_FIRST + COUNT ? name[k - MM6X_MM7X_FIRST] : "";
}
uint8_t mm6_wily7_won(void) { return S.won; }
void mm6_wily7_set_won(uint8_t mask) { S.won = mask; }
void mm6_wily7_leave(void) { S.live = 0; S.down = S.frames = 0; S.rm = S.beam = S.warp = S.land = S.hp = S.moving = S.floor = 0; S.pos = 0; }
void mm6_wily7_boss_down(int k, int hold)
{
    if (!s_on || k != cur() || !mm6x_is_mm7x(k) || S.down) return;
    S.down = (uint16_t)(hold < 1 ? 1 : hold);
    fprintf(stderr, "[wily7] stage %d: boss down\n", k);
}
static void go(uint16_t addr)                            /* the hook's RTS goes to addr (as mm6_wily10.c) */
{
    CycModRegs r;
    cyc_mod_regs(&r);
    const uint8_t s = (uint8_t)(r.s - 2);
    W_(0x0100 + (uint8_t)(s + 1), addr - 1);
    W_(0x0100 + (uint8_t)(s + 2), (addr - 1) >> 8);
    r.s = s;
    cyc_mod_set_regs(&r);
}
/* ---- Wily 4: the lift with the eight doors ------------------------------------------------------
 * MM7: at the bottom of the first shaft a teleporter leads to a lift between two pipes. It stops at four floors, each with a door to the left and
 * one to the right; in each a Robot Master waits, in a room as his own. The rooms here are his stage's (as mm6_wily5h.c does for Mega Man 5).
 * Who is beaten there leaves a closed door. After the eighth MM7 puts him into the shaft below. A death leads back to the lift. */
enum { W4 = MM6X_MM7X_FIRST + 5, W4_POD = 2, W4_SHAFT = 3, W4_LIFT = 8, POD_X = 200, POD_Y = 148, LIFT_X = 128, LIFT_Y = 116, DOOR_L = 39, DOOR_R = 216 };
static const uint8_t k_door[4][2] = {{1, 2}, {4, 0}, {5, 3}, {7, 6}};      /* the Robot Masters' stage slots, left and right, from the top floor down */
static const uint16_t k_floor[4] = {0, 112, 256, 368};
static int trace(void) { static int t = -1; if (t < 0) t = getenv("MM6_WILY7_TRACE") != NULL; return t; }
int mm6_wily7_refight(void) { return s_on && S.rm && cur() == MM6X_MM7_FIRST + S.rm - 1 && R(0x51) == 0 ? cur() : -1; }
int mm6_wily7_lift(int *shut)                                /* how far down it is; the doors shut: bit = floor * 2 + side */
{
    *shut = 0;
    for (int i = 0; i < 8; ++i) if (S.won >> k_door[i / 2][i % 2] & 1) *shut |= 1 << i;
    return S.pos;
}
static int player_free(void)
{
    const int hp = R(0x03E5);
    return R(0x03A0) == 0x04 && R(0x0441) == 0x38 && R(0x04B4) == 0 && hp && !(hp & 0x80);
}
static void beam_out(int to)                                 /* MM6's teleport out where he stands (38:923A, as mm6_hub.c) */
{
    S.beam = (uint8_t)to;
    W_(0x060D, 0); W_(0x0624, 0);
    W_(0x05DF, 0); W_(0x05F6, 0); W_(0x05B1, 0); W_(0x05C8, 0);
    W_(0x0413, 0x92); W_(0x042A, 0x3A);
}
static void load(int k, int page, int x, int y)              /* a stage at a page ($F0 = 2: no life lost), after CE58's clears */
{
    W_(0x0642, 0); W_(0xEF, 0); W_(0x06A0, 0); W_(0x069E, 0);
    W_(0x0685, 0); W_(0x0686, 0);
    for (int i = 0x0650; i < 0x0670; ++i) W_(i, 0);
    for (int i = 0x0340; i < 0x0360; ++i) W_(i, 0);
    mm6_crossover_choose(k);
    W_(0x51, 0); W_(0x0684, page); W_(0xF0, 2);
    S.land = 1; S.lx = (uint8_t)x; S.ly = (uint8_t)(y - 9);
    if (trace()) fprintf(stderr, "[wily7] to stage %d page %d, won %02X\n", k, page, S.won);
}
void mm6_wily7_warp(int k, int page, int x, int y)           /* a boss's end: on at another page of the stage, his energy kept */
{
    if (!s_on || k != cur() || k != W4 || S.warp) return;
    S.warp = (uint8_t)page; S.lx = (uint8_t)x; S.ly = (uint8_t)y; S.hp = 0x80 | R(0x03E5);
    W_(0xF0, 1);
}
static int w4_result(int k, int f)                           /* 1: a stage loads */
{
    const int beam = S.beam, warp = S.warp;
    S.beam = S.warp = S.moving = 0;
    if (S.rm && k == MM6X_MM7_FIRST + S.rm - 1) {
        const int rm = S.rm - 1;
        S.rm = S.hp = 0;
        if (f == 3) { mm6_crossover_choose(W4); return 0; }  /* a game over: CONTINUE begins Wily 4 */
        if (f == 1) { S.won |= (uint8_t)(1u << rm); mm6_save_write(); }
        if (S.won == 0xFF && f == 1) load(W4, W4_SHAFT, 128, 116); else load(W4, W4_LIFT, LIFT_X, LIFT_Y);
        if (S.won == 0xFF && f == 1) S.land = 0;
        return 1;
    }
    S.rm = 0;
    if (k != W4 || f != 1) { S.hp = 0; return 0; }
    if (warp) { load(W4, warp, S.lx, S.ly); return 1; }
    if (beam == 1) {
        S.floor = 0; S.pos = 0;
        load(W4, S.won == 0xFF ? W4_SHAFT : W4_LIFT, LIFT_X, LIFT_Y);
        if (S.won == 0xFF) S.land = 0;
        return 1;
    }
    if (beam >= 2 && mm6_crossover_stage_ready(MM6X_MM7_FIRST + beam - 2)) {
        const int to = MM6X_MM7_FIRST + beam - 2;
        load(to, mm6_crossover_boss_corridor(to) + 1, 48, 0);
        S.rm = (uint8_t)(beam - 1);
        return 1;
    }
    return 0;
}
static void w4_land(void)                                    /* READY cut, the beam moved to his place (as mm6_wily5h.c) */
{
    if ((S.hp & 0x80) && R(0x03A0) == 0x04) { W_(0x03E5, S.hp & 0x7F); S.hp = 0; }
    if (S.land && R(0x03A0) == 0x03) {
        const unsigned c = (unsigned)R(0x0413) << 8 | R(0x042A);
        if (S.hp & 0x80) W_(0x03E5, S.hp & 0x7F);
        if (R(0x0486) != S.lx) { W_(0x0486, S.lx); W_(0x9F, S.lx); }
        if (c == 0x8DFD && R(0x05B1) > 1) W_(0x05B1, 1);
        else if (c != 0x8DFD && c != 0x8DE2 && S.ly < 0xF0 && R(0x04CB) <= 0x30 && R(0x04CB) < S.ly) W_(0x04CB, S.ly);
    }
    if (S.land && R(0x03A0) == 0x04) S.land = 0;
    if (S.beam && R(0x03A0) == 0x04 && (R(0x0624) & 0x80) && R(0x04CB) >= 8 && R(0x04CB) < 0xF0) W_(0x04CB, 4);   /* the rise ends at once */
}
static void w4_frame(void)
{
    const int page = R(0x046F), x = R(0x0486), y = R(0x04CB);
    if (S.beam || S.land || R(0x57) != page || R(0x56)) return;
    if (page == W4_POD && player_free() && abs(x - POD_X) <= 4 && abs(y - POD_Y) <= 2) { W_(0x0486, POD_X); beam_out(1); return; }
    if (page != W4_LIFT) return;
    if (S.moving) {
        const int to = k_floor[S.floor & 3];
        S.pos = (uint16_t)(S.pos + (S.pos < to) - (S.pos > to));
        W_(0x0486, LIFT_X);
        b2w_lock_input(1);
        if (S.pos == to) { S.moving = 0; b2w_lock_input(0); W_(0xDC, 0x25); }
        return;
    }
    if (!player_free() || y != LIFT_Y) return;
    if (abs(x - LIFT_X) <= 24) {
        const int d = (R(0x40) & 4 ? 1 : 0) - (R(0x40) & 8 ? 1 : 0), to = S.floor + d;
        if (d && !(R(0x40) & 3) && to >= 0 && to < 4) { S.floor = (uint8_t)to; S.moving = 1; W_(0xDC, 0x27); }
        return;
    }
    const int side = abs(x - DOOR_L) <= 4 ? 0 : abs(x - DOOR_R) <= 4 ? 1 : -1;
    if (side >= 0 && !(S.won >> k_door[S.floor & 3][side] & 1)) beam_out(2 + k_door[S.floor & 3][side]);
}

int mm6_wily7_result(void)
{
    const int k = cur();
    if (s_on && k >= 0 && R(0x51) == 0 && w4_result(k, R(0xF0))) { S.live = 0; S.down = 0; return 2; }
    if (!s_on || k < 0 || R(0x51) != 0 || !mm6x_is_mm7x(k)) return 0;
    const int down = S.live == 2;
    S.live = 0; S.down = 0;
    if (R(0xF0) != 1 || !down) return 0;                 /* a death: MM6 reloads at $0684 */
    S.beaten |= (uint8_t)(1u << (k - MM6X_MM7X_FIRST));
    mm6_save_write();
    mm6_select_show_game(7);
    W_(0xF0, 0); W_(0x48, 0x50);                         /* CA3D's faded-out level */
    go(0xCD41);
    return 1;
}
void mm6_wily7_stage_begin(void)
{
    const int k = cur();
    S.live = (uint8_t)(s_on && k >= 0 && mm6x_is_mm7x(k) && R(0x51) == 0);
    S.down = S.frames = 0;
    S.beam = S.warp = S.moving = 0;
    S.pos = k_floor[S.floor & 3];
    if (mm6_wily7_refight() < 0) S.rm = 0;
    if (k != W4 && !S.rm) S.land = S.hp = S.floor = 0;
    static int qa = 0;                                   /* QA: MM6_WILY7_WON=hex, once */
    if (!qa && k == W4) { const char *e = getenv("MM6_WILY7_WON"); qa = 1; if (e) S.won = (uint8_t)strtoul(e, NULL, 16); }
    if (S.live) W_(0x0642, 0);                           /* he died in the boss fight: no boss door to draw (as mm6_wily10.c) */
}
void mm6_wily7_frame(void)
{
    if (!s_on || cyc_mod_isolated()) return;
    const int k = cur();
    if (R(0x51) == 0 && R(0xF0) == 0 && (mm6_wily7_refight() >= 0 || (S.live == 1 && k == W4))) { w4_land(); if (k == W4) w4_frame(); }
    if (S.live != 1) return;
    if (k < 0 || !mm6x_is_mm7x(k) || R(0x51) != 0 || R(0xF0) != 0) return;
    if (S.frames < 0xFFFF) ++S.frames;
    const int page = R(0x046F), third = mm6x9_third(mm6x_t9_stage(k));
    if (third && page >= third && R(0x0684) < third) W_(0x0684, third);   /* Wily 2's third restart (MM6 has two) */
    static int clear_at = -1;
    if (clear_at < 0) { const char *e = getenv("MM6_WILY7_CLEAR"); clear_at = e ? atoi(e) : 0; }
    if ((S.down && !--S.down) || (clear_at > 0 && S.frames == clear_at)) { W_(0xF0, 1); S.live = 2; }
}

/* ---- savestate -------------------------------------------------------------------------------- */
static int ss_get(uint8_t *out, int cap)
{
    if (cap < (int)sizeof S) return -1;
    S.version = SS_VERSION;
    memcpy(out, &S, sizeof S);
    return (int)sizeof S;
}
static int ss_valid(const uint8_t *in, int len) { return !len || (in && ((len == (int)sizeof S && in[0] == SS_VERSION) || (len == SS_LEN1 && in[0] == 1))); }
static int ss_set(const uint8_t *in, int len)
{
    if (!ss_valid(in, len)) return 0;
    memset(&S, 0, sizeof S);
    if (len) memcpy(&S, in, (size_t)len);
    return 1;
}
/* no Robot Master's screen before the stage (3C:80C5, as mm6_hub.c) */
static int on_boss_show(uint16_t addr)
{
    (void)addr;
    return s_on && !cyc_mod_isolated() && cur() >= 0 && (mm6x_is_mm7x(cur()) || mm6_wily7_refight() >= 0) && R(0x51) == 0;   /* RTS */
}
void mm6_wily7_enable(int on) { s_on = on; mm6_wily7_leave(); nes_mod_set_function_hook_enabled("mm6.wily7.boss-show", on); }
void mm6_wily7_register(void)
{
    nes_mod_register_function_entry_plugin("mm6.wily7.boss-show", 0x80C5, on_boss_show);
    nes_mod_register_savestate_hook("mm6.wily7", ss_get, ss_set);
    nes_mod_register_savestate_validator("mm6.wily7", ss_valid);
}
