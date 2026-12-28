/* [MM7] Mega Man 7's jump and walk, in Mega Man 7's stages only: their gaps and climbs are made for them.
 *
 * Measured in the running original, frame by frame ($0C04 x, $0C07 y): the first frame of a jump moves 5.B4 up, each next one .40 less, 67.9 px
 * in all and 46 frames in the air; letting go of the button stops the rise. MM6's jump (bank $38) is the same but for its start, 4.F4, 51 px.
 * The walk is 1.80 a frame, on the ground and in the air; MM6's is 1.4C. He falls at 6.40 at most; MM6: 7.
 * On ice (Freeze Man's stage, indoors and out) he gains or loses .0D a frame, to turn round as well; in the air he has his full speed at once, and
 * keeps it when he lands. MM6 lets him start at full speed and loses .06. */
#include "mm6_player7.h"
#include "mm6_crossover.h"
#include "cyc_mod.h"
#include "mod_function_hooks.h"
#include "mod_savestate.h"
#include "mm6_keep.h"
#include <stdio.h>

#define R(a) cyc_mod_peek((uint16_t)(a))
#define W(a, v) cyc_mod_poke((uint16_t)(a), (uint8_t)(v))

int mm6_player7_here(void) { return !cyc_mod_isolated() && mm6x_is_mm7(mm6_crossover_current()); }
/* 38:80EF, $05C8:$05B1 = $FA.CC just set. (From the air, $94 = 7, MM6 comes by here too, to set the fraction only.) The fraction's low
 * half stays $C: MM6 knows a jump by it when the button is let go (38:8135) */
static int on_jump(uint16_t addr)
{
    (void)addr;
    if (R(0x94) != 7 && R(0x5C8) == 0xFA && R(0x5B1) == 0xCC && mm6_player7_here()) { W(0x5C8, -MM6_JUMP7 >> 8); W(0x5B1, -MM6_JUMP7); }
    return 0;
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
    W(0xED, v >> 8); W(0xEB, v);
    if (R(0x5C8) >= 6 && R(0x5C8) < 0x80 && (R(0x5C8) > 6 || R(0x5B1) > 0x0C)) { W(0x5C8, 6); W(0x5B1, 0x0C); }
    return 0;
}
/* (in every save state: mm6_keep.h) */
NES_MOD_CONSTRUCTOR(keep_mm6_player7) { MM6_KEEP("player7.ice", s_vx); }
__attribute__((constructor)) static void player7_register(void)
{
    static const struct { const char *id; uint16_t addr; NESModFunctionEntryCallback cb; } k[] = {
        {"mm6.player7.jump", 0x80EF, on_jump}, {"mm6.player7.move", 0x86D5, on_move}};
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i)
        if (!nes_mod_register_function_entry_plugin(k[i].id, k[i].addr, k[i].cb) || !nes_mod_set_function_hook_enabled(k[i].id, 1))
            fprintf(stderr, "[player7] hook %s not registered\n", k[i].id);
}
