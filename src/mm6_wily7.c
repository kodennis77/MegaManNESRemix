/* [MM7] Mega Man 7's stages without a Robot Master: the flow (mm6_wily7.h; made after mm6_spec10.c and mm6_wily10.c).
 * State: savestate record "mm6.wily7"; the stages cleared in save version 33. */
#include "mm6_wily7.h"
#include "mm6_crossover.h"
#include "mm6_save.h"
#include "mm6_select.h"
#include "cyc_mod.h"
#include "mod_savestate.h"
#include "mod_function_hooks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define R(a) cyc_mod_peek((uint16_t)(a))
#define W_(a, v) cyc_mod_poke((uint16_t)(a), (uint8_t)(v))
#define SS_VERSION 1
static struct {
    uint8_t version, beaten, live;                       /* live: one of them is loaded and playing; 2 cleared */
    uint16_t down, frames;                               /* down: frames left until the clear (0 none) */
} S;
static int s_on;
static int cur(void) { return mm6_crossover_current(); }

uint8_t mm6_wily7_beaten(void) { return S.beaten; }
void mm6_wily7_set_beaten(uint8_t mask) { S.beaten = mask; }
int mm6_wily7_stage(void) { return s_on && mm6_crossover_stage_ready(MM6X_MM7X_FIRST) ? MM6X_MM7X_FIRST : -1; }
int mm6_wily7_open(void) { return mm6_wily7_stage() >= 0; }
const char *mm6_wily7_text(int line) { return !line ? "OPENING" : S.beaten & 1 ? "CLEAR" : "STAGE"; }
void mm6_wily7_leave(void) { S.live = 0; S.down = S.frames = 0; }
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
int mm6_wily7_result(void)
{
    const int k = cur();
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
    if (S.live) W_(0x0642, 0);                           /* he died in the boss fight: no boss door to draw (as mm6_wily10.c) */
}
void mm6_wily7_frame(void)
{
    if (!s_on || cyc_mod_isolated() || S.live != 1) return;
    const int k = cur();
    if (k < 0 || !mm6x_is_mm7x(k) || R(0x51) != 0 || R(0xF0) != 0) return;
    if (S.frames < 0xFFFF) ++S.frames;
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
static int ss_valid(const uint8_t *in, int len) { return !len || (in && len == (int)sizeof S && in[0] == SS_VERSION); }
static int ss_set(const uint8_t *in, int len)
{
    if (!ss_valid(in, len)) return 0;
    memset(&S, 0, sizeof S);
    if (len) memcpy(&S, in, sizeof S);
    return 1;
}
/* no Robot Master's screen before the stage (3C:80C5, as mm6_hub.c) */
static int on_boss_show(uint16_t addr)
{
    (void)addr;
    return s_on && !cyc_mod_isolated() && cur() >= 0 && mm6x_is_mm7x(cur()) && R(0x51) == 0;   /* RTS */
}
void mm6_wily7_enable(int on) { s_on = on; mm6_wily7_leave(); nes_mod_set_function_hook_enabled("mm6.wily7.boss-show", on); }
void mm6_wily7_register(void)
{
    nes_mod_register_function_entry_plugin("mm6.wily7.boss-show", 0x80C5, on_boss_show);
    nes_mod_register_savestate_hook("mm6.wily7", ss_get, ss_set);
    nes_mod_register_savestate_validator("mm6.wily7", ss_valid);
}
