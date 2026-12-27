/* [MM7] Mega Man 7's jump and walk, in Mega Man 7's stages only: their gaps and climbs are made for them.
 *
 * Measured in the running original, frame by frame ($0C04 x, $0C07 y): the first frame of a jump moves 5.B4 up, each next one .40 less, 67.9 px
 * in all and 46 frames in the air; letting go of the button stops the rise. MM6's jump (bank $38) is the same but for its start, 4.F4, 51 px.
 * The walk is 1.80 a frame, on the ground and in the air; MM6's is 1.4C. He falls at 6.40 at most; MM6: 7. */
#include "mm6_player7.h"
#include "mm6_crossover.h"
#include "cyc_mod.h"
#include "mod_function_hooks.h"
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
/* 38:86D5, the player's move: his x speed is in $ED:$EB, gravity ($40) comes after this */
static int on_move(uint16_t addr)
{
    (void)addr;
    const int v = R(0xED) << 8 | R(0xEB);
    if ((v == 0x014C || v == 0xFEB4) && mm6_player7_here()) W(0xEB, 0x80);
    if (R(0x5C8) >= 6 && R(0x5C8) < 0x80 && (R(0x5C8) > 6 || R(0x5B1) > 0x0C) && mm6_player7_here()) { W(0x5C8, 6); W(0x5B1, 0x0C); }
    return 0;
}
__attribute__((constructor)) static void player7_register(void)
{
    static const struct { const char *id; uint16_t addr; NESModFunctionEntryCallback cb; } k[] = {
        {"mm6.player7.jump", 0x80EF, on_jump}, {"mm6.player7.move", 0x86D5, on_move}};
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i)
        if (!nes_mod_register_function_entry_plugin(k[i].id, k[i].addr, k[i].cb) || !nes_mod_set_function_hook_enabled(k[i].id, 1))
            fprintf(stderr, "[player7] hook %s not registered\n", k[i].id);
}
