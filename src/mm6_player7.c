/* [MM7] Mega Man 7's jump and walk, in Mega Man 7's stages only: their gaps and climbs are made for them.
 *
 * Measured in the running original, frame by frame ($0C04 x, $0C07 y): the first frame of a jump moves 5.B4 up, each next one .40 less, 67.9 px
 * in all and 46 frames in the air; letting go of the button stops the rise. MM6's jump (bank $38) is the same but for its start, 4.F4, 51 px.
 * The walk is 1.80 a frame, on the ground and in the air; MM6's is 1.4C. He falls at 6.40 at most; MM6: 7.
 * On ice (Freeze Man's stage, indoors and out) he gains or loses .0D a frame, to turn round as well; in the air he has his full speed at once, and
 * keeps it when he lands. MM6 lets him start at full speed and loses .06.
 * Springs (Spring Man's stage): one in the floor holds him 3 frames and throws him up, 68 px, or 113 with the jump button held; one in the ceiling
 * throws him down at full speed; one in a wall throws him off it at 5.00, less .1E each frame, and what y speed he had is gone. */
#include "mm6_player7.h"
#include "mm6_crossover.h"
#include "mm6_crossover7.h"
#include "mm6_crossover9.h"
#include "mm6_liquid7.h"
#include "cyc_mod.h"
#include "mod_function_hooks.h"
#include "mod_savestate.h"
#include "mm6_keep.h"
#include "mm6_coop.h"
#include <stdio.h>
#include <stdlib.h>

#define R(a) cyc_mod_peek((uint16_t)(a))
#define W(a, v) cyc_mod_poke((uint16_t)(a), (uint8_t)(v))

static uint8_t s_thrown;                                /* a spring threw him this frame: his y speed's fraction */
int mm6_player7_here(void) { return !cyc_mod_isolated() && mm6x_is_mm7(mm6_crossover_current()); }
/* 38:80EF, $05C8:$05B1 = $FA.CC just set. (From the air, $94 = 7, MM6 comes by here too, to set the fraction only.) The fraction's low
 * half stays $C: MM6 knows a jump by it when the button is let go (38:8135) */
static int on_jump(uint16_t addr)
{
    (void)addr;
    if (R(0x94) == 7 && s_thrown) W(0x5B1, s_thrown);
    if (R(0x94) != 7 && R(0x5C8) == 0xFA && R(0x5B1) == 0xCC && mm6_player7_here()) { W(0x5C8, -MM6_JUMP7 >> 8); W(0x5B1, -MM6_JUMP7); }
    return 0;
}
enum { SP_STILL = 3, SP_LOW = 0x5E8, SP_HIGH = 0x7A8, SP_DOWN = 0x60C, SP_SIDE = 0x500, SP_LESS = 0x1E };   /* (the fractions: not $C at the end, or letting go of the button would stop him) */
static struct { int16_t push; uint8_t still, far, held, pad; } s_spring;    /* (far: thrown by Spring Man, it does not get less) */
static void set_vy(int v) { W(0x5C8, v >> 8); W(0x5B1, v); W(0x94, 7); W(0xAD, 0); }
void mm6_player7_throw(void) { set_vy(R(0x40) & 0x80 ? -SP_HIGH : -SP_LOW); s_thrown = R(0x5B1); }
static void no_pad(void) { W(0x40, 0); W(0x41, 0); W(0x42, 0); W(0x43, 0); W(0x99, 0); W(0x9A, 0); W(0x9E, 0); }
void mm6_player7_hold(int x, int y, int right)
{
    mm6_coop_mute();
    no_pad();
    W(0x46F, x >> 8); W(0x486, x); W(0x4B4, 0); W(0x4CB, y);
    set_vy(0);
    W(0x3B7, right ? R(0x3B7) | 0x40 : R(0x3B7) & ~0x40);
    s_spring.push = 0; s_spring.far = 0; s_spring.held = 2;
}
void mm6_player7_fling(int vx, int vy) { set_vy(vy); s_thrown = R(0x5B1); s_spring.push = (int16_t)vx; s_spring.far = 1; s_spring.held = 0; }
int mm6_player7_room_above(void)
{
    const int s = mm6x_t9_stage(mm6_crossover_current()), page = R(0x46F) + 1, x = R(0x486);
    #define FREE(d) (x + (d) >= 8 && x + (d) < 248 && mm6x9_cell(s, page, (x + (d) - 7) >> 4, 14, NULL, NULL) != 1 && mm6x9_cell(s, page, (x + (d) + 7) >> 4, 14, NULL, NULL) != 1)
    for (int d = 0; d <= 10; ++d)
        for (int g = -1; g <= 1; g += 2)
            if (FREE(d * g)) { if (d) W(0x486, x + d * g); return 1; }
    #undef FREE
    set_vy(mm6x7_spring(page, x >> 4, 14) == 1 ? SP_DOWN : 0x100);
    return 0;
}
/* once a frame in Spring Man's stage */
void mm6_player7_springs(void)
{
    s_thrown = 0;
    if (s_spring.held) { --s_spring.held; return; }
    if (R(0x94) != 7 && s_spring.far) { s_spring.far = 0; s_spring.push = 0; }
    const int page = R(0x46F), x = R(0x486), y = R(0x4CB), st = R(0x94), vy = (int8_t)R(0x5C8);
    /* a ladder that ends under a floor (the big room): MM6 climbs on into it */
    if (st == 4 && !R(0x4B4) && y > 32) {
        const int t = mm6x_t9_stage(mm6_crossover_current());
        if (mm6x9_cell(t, page, x >> 4, (y - 16) >> 4, NULL, NULL) == 1 && mm6x9_cell(t, page, x >> 4, y >> 4, NULL, NULL) != 1) {
            if ((y & 15) < 8) W(0x4CB, (y & 0xF0) + 8);
        }
    }
    if (R(0x4B4) || (st > 3 && st != 7)) { s_spring.still = 0; s_spring.push = 0; return; }   /* he climbs, is hit, ... */
    #define AT(dx, dy) (x + (dx) < 0 || x + (dx) > 255 || y + (dy) < 0 ? 0 : mm6x7_spring(page, (x + (dx)) >> 4, (y + (dy)) >> 4))
    if (st != 7) {
        const int on = AT(0, 13) == 1 || ((AT(-6, 13) == 1 || AT(6, 13) == 1) && mm6x9_cell(mm6x_t9_stage(mm6_crossover_current()), page, x >> 4, (y + 13) >> 4, NULL, NULL) == 0);
        if (!on) s_spring.still = 0;
        else if (++s_spring.still >= SP_STILL) { s_spring.still = 0; mm6_player7_throw(); }
    } else {
        s_spring.still = 0;
        if (vy <= 0 && (AT(-5, -14) == 1 || AT(5, -14) == 1)) { set_vy(SP_DOWN); }
    }
    for (int d = -1; d <= 1; d += 2)
        if ((AT(d * 9, -6) == 2 || AT(d * 9, 8) == 2) && s_spring.push * d >= 0) { s_spring.far = 0; s_spring.push = (int16_t)(-d * SP_SIDE); W(0x5C8, 0); W(0x5B1, 0); W(0x94, 7); W(0xAD, 0); }
    #undef AT
}
enum { WALK = 0x180, ICE = 0x0D, ON_ICE = 5 };           /* ($64B, the floor) */
static int16_t s_vx;                                    /* his speed on ice */
/* 38:86D5, the player's move: his x speed is in $ED:$EB, gravity ($40) comes after this */
static int on_move(uint16_t addr)
{
    (void)addr;
    if (!mm6_player7_here()) return 0;
    int v = (int16_t)(R(0xED) << 8 | R(0xEB));
    if (v == 0x014C || v == -0x014C) v = v < 0 ? -WALK : WALK;
    if (R(0x64B) == ON_ICE && R(0x94) <= 2) {            /* he stands, starts, walks */
        const int pad = R(0x40) & 3, to = R(0x94) != 2 || !pad ? 0 : pad & 1 ? WALK : -WALK;
        if (R(0x94) != 1 || s_vx) v = s_vx < to ? (s_vx + ICE < to ? s_vx + ICE : to) : s_vx - ICE > to ? s_vx - ICE : to;
        s_vx = (int16_t)(R(0x94) != 1 || s_vx ? v : 0);
    } else s_vx = (int16_t)(v > WALK ? WALK : v < -WALK ? -WALK : v);
    if (s_spring.push) {
        v = s_spring.push;
        if (!s_spring.far) s_spring.push = (int16_t)(v < 0 ? v + SP_LESS : v - SP_LESS);
        if (abs(s_spring.push) < WALK) s_spring.push = 0;
    }
    if (s_spring.held) v = 0;
    W(0xED, v >> 8); W(0xEB, v);
    if (R(0x94) == 7 && R(0x40) & 8 && !R(0x4B4)) {      /* a ladder's lower end: MM7's middle is 4 px higher than MM6's, and some are only just in reach (4 px more: he catches them) */
        const int s = mm6_crossover_current(), x = R(0x46F) << 8 | R(0x486), y = R(0x4CB);
        if (y >= 8 && mm6_crossover_mm2_tile(s, x, y) == 0 && mm6_crossover_mm2_tile(s, x, y - 8) == 4) W(0x4CB, (y & 0xF0) - 1);
    }
    if (R(0x94) <= 3 || R(0x94) == 7) {                  /* Burst Man's liquids */
        int lift;
        const int was = (int16_t)(R(0x5C8) << 8 | R(0x5B1)), vy = mm6_liquid7_move(was, R(0x94) != 7, &lift);
        if (lift) { set_vy(vy); s_thrown = R(0x5B1); }
        else if (mm6_crossover_current() != MM6X_MM7_FIRST + 3 && mm6_crossover_current() != MM6X_MM7_FIRST + 11) s_thrown = 0;
        if (!lift && vy != was) { W(0x5C8, vy >> 8); W(0x5B1, vy); }
    }
    if (R(0x5C8) >= 6 && R(0x5C8) < 0x80 && (R(0x5C8) > 6 || R(0x5B1) > 0x0C)) { W(0x5C8, 6); W(0x5B1, 0x0C); }
    return 0;
}
/* (in every save state: mm6_keep.h) */
NES_MOD_CONSTRUCTOR(keep_mm6_player7) { MM6_KEEP("player7.ice", s_vx); MM6_KEEP("player7.spring", s_spring); MM6_KEEP("player7.thrown", s_thrown);  }
__attribute__((constructor)) static void player7_register(void)
{
    static const struct { const char *id; uint16_t addr; NESModFunctionEntryCallback cb; } k[] = {
        {"mm6.player7.jump", 0x80EF, on_jump}, {"mm6.player7.move", 0x86D5, on_move}};
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i)
        if (!nes_mod_register_function_entry_plugin(k[i].id, k[i].addr, k[i].cb) || !nes_mod_set_function_hook_enabled(k[i].id, 1))
            fprintf(stderr, "[player7] hook %s not registered\n", k[i].id);
}
