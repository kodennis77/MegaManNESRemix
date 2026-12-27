/* [MM7] Mega Man 7's weapons (69-). Numbers measured in the running game (SNES, USA); their tiles come from the player's own ROM
 * (mm6_en7x_weapon_chr), as MM9's do.
 * 69 Thunder Bolt, Cloud Man's (weapon number 2, sprite set $5C):
 *    - New B press, 1 of 28 units a shot; one shot at a time, its halves included.
 *    - It gathers for 9 frames, 30 px ahead of Mega Man and 6 above his middle, then flies straight on at 5 px a frame, through
 *      terrain, and is gone at the picture's edge. The ball is drawn 10 px ahead of the shot's own point.
 *    - On an enemy it goes 20 px further in, stops for 6 frames, and parts: two balls, 24 px above and below, go straight up and
 *      down at 5.5 px a frame.
 *    - It does 2 to Cloud Man, twice the buster: 2 here for every enemy (other bosses: mm6_weak.c).
 *    Differences: MM7's is teal and white; here it has Mega Man's yellow and blue, as an NES weapon does. MM7's sparks have eight
 *    pictures, here four. The sounds are MM6's. */
#include "mm6_weapons_ai.h"

enum { O_TYPE = 0x03A0, O_CLASS = 0x0583, O_PHASE = 0x060D };
enum { GATHER, FLY, STRUCK, UP, DOWN, OFF };        /* Shot.phase */
#define K_BOLT 69
#define AHEAD 10

static int bolt_fire(int k)
{
    if (!(wpn_buttons_new() & 0x40) || wpn_energy(k) < 0 || !wpn_can_shoot() || wpn_count(k, -1)) return 0;
    int x, y;
    const int right = wpn_player_right();
    wpn_player_pos(&x, &y);
    if (wpn_spawn(k, 0, x + (right ? 30 : -30), y - 6, right, 0xE2, wpn_hitbox(20, 20), 1, 7) < 0) return 0;
    wpn_use(k, 1);
    return 1;
}
static int strike(int t, uint8_t shot)               /* (as mm6_wpn10.c: a deflecting object gets the hit too; 0 = shielded) */
{
    if (t >= 8 && (R(O_CLASS + t) >> 4) == 6) { W(0x056C + t, shot); return 0; }
    return wpn_hit(t, shot);
}
static int killed(int t) { return t >= 8 && (!R(O_TYPE + t) || !R(O_CLASS + t) || R(O_TYPE + t) == 0x17); }
static void half(Shot *o, int phase) { o->phase = phase; o->timer = 0; o->vx = 0; o->vy = phase == UP ? -0x580 : 0x580; }
static void bolt_shot(Shot *o)
{
    const int d = o->right ? 1 : -1;
    int t;
    o->nohit = 1;
    switch (o->phase) {
    case GATHER:
        o->anim = 4;
        if (++o->timer < 9) return;
        o->phase = FLY; o->timer = 0; o->vx = 0x500 * d;
        /* fall through */
    case FLY:
        o->x += o->vx;
        o->anim = o->timer / 2 & 3;
        o->timer = (o->timer + 1) & 7;
        if (!wpn_on_screen_x(wpx(o->x), 0)) { o->fate = 2; return; }
        if ((t = wpn_target_box(wpx(o->x) + AHEAD * d, wpx(o->y), 10, 10, 0x15, 0)) < 0) return;
        if (!strike(t, o->shot)) { o->phase = OFF; o->vx = -o->vx; o->vy = -0x400; o->right = !o->right; return; }
        o->phase = STRUCK; o->timer = 0; o->anim = 5;
        o->x += 20 * 256 * d;
        SOUND(0x25);
        return;
    case STRUCK:
        if (++o->timer < 6) { o->anim = 5 + o->timer / 2; return; }
        if ((t = wpn_spawn(o->k, 0, wpx(o->x), wpx(o->y) + 24, o->right, o->shot, wpn_hitbox(14, 14), 1, 7)) > 0) {
            wpn_set_speed(t, 0, 0x580);
            W(O_PHASE + t, DOWN);
        }
        o->y -= 24 * 256;
        half(o, UP);
        /* fall through */
    case UP:
    case DOWN:
        o->y += o->vy;
        o->anim = (o->phase == UP ? 8 : 10) + (o->timer / 2 & 1);
        o->timer = (o->timer + 1) & 3;
        if (wpx(o->y) < -8 || wpx(o->y) >= 232) { o->fate = 2; return; }
        if ((t = wpn_target(o, 0x15)) >= 0 && strike(t, o->shot) && !killed(t)) o->fate = t < 8 ? 2 : 0;
        return;
    default:                                         /* off a shield */
        o->x += o->vx; o->y += o->vy;
        o->anim = o->timer / 2 & 3;
        o->timer = (o->timer + 1) & 7;
        if (!wpn_on_screen_x(wpx(o->x), 16) || wpx(o->y) < -16) o->fate = 2;
    }
}
/* the halves have the second tile set, all other pictures the first */
static int bolt_set(void)
{
    for (int p = STRUCK; p <= DOWN; ++p) if (wpn_find(K_BOLT, -1, p) > 0) return 1;
    return 0;
}

static const WpnDef k_bolt = {bolt_fire, bolt_shot, 0, 0, 0, bolt_set};
const WpnDef *mm6_wpn7_bolt(void) { return &k_bolt; }
