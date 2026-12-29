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
 *    pictures, here four. The sounds are MM6's.
 * 70 Freeze Cracker, Freeze Man's (weapon number 1, sprite set $40):
 *    - New B press, 1 of 28 units a shot; one shot at a time, its pieces included. Up or down held: 45 degrees up or down.
 *    - It gathers for 8 frames, 30 px ahead of Mega Man and 6 above his middle, then flies at 5 px a frame.
 *    - Where its middle meets a wall it parts into six, which fly through terrain at 4 px a frame: up, down and four at 37 degrees.
 *    - On an enemy it only breaks up (8 frames).
 *    Differences: 2 to an enemy, a piece 1 (MM7: 1 to the one measured). What it leaves behind it does not fall.
 * 71 Slash Claw, Slash Man's (weapon number 5, sprite set $64):
 *    - New B press, 1 of 28 units a stroke; the next one 20 frames after it.
 *    - From frame 3 on a wave of claws 47 px long before him, for 10 frames, 2.2 px further out each frame. Everything in it is hit once; it goes
 *      on through enemies and walls.
 *    Differences: 2 to an enemy (MM7: 1, the buster's). It is three quarters of its size, as MM6's Mega Man is of MM7's, and goes along with
 *    him. He takes his shooting pose; MM7's has one of his own. */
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


/* ---- Freeze Cracker */
enum { ICE_GATHER, ICE_FLY, ICE_PIECE, ICE_BREAK, ICE_OFF };    /* Shot.phase; aux: 0 level, 1 up, 2 down */
#define K_CRACKER 70
static const int16_t k_piece[6][2] = {{0, -0x400}, {0x333, -0x266}, {0x333, 0x266}, {0, 0x400}, {-0x333, 0x266}, {-0x333, -0x266}};

static int cracker_fire(int k)
{
    if (!(wpn_buttons_new() & 0x40) || wpn_energy(k) < 0 || !wpn_can_shoot() || wpn_count(k, -1)) return 0;
    int x, y;
    const int right = wpn_player_right();
    wpn_player_pos(&x, &y);
    if (wpn_spawn(k, 0, x + (right ? 30 : -30), y - 6, right, 0xE2, wpn_hitbox(20, 20), 1, 7) < 0) return 0;
    wpn_use(k, 1);
    return 1;
}
static void gathering(Shot *o) { o->anim = !o->timer ? 13 : o->timer < 4 ? 14 : 15; }
static void cracker_shot(Shot *o)
{
    const int d = o->right ? 1 : -1;
    int t, pad;
    o->nohit = 1;
    switch (o->phase) {
    case ICE_GATHER:
        if (!o->timer) { pad = wpn_buttons_held(); o->aux = pad & 8 ? 1 : pad & 4 ? 2 : 0; }
        gathering(o);
        if (++o->timer < 8) return;
        o->phase = ICE_FLY; o->timer = 0;
        o->vx = (o->aux ? 0x389 : 0x500) * d;
        o->vy = o->aux == 1 ? -0x389 : o->aux ? 0x389 : 0;
        /* fall through */
    case ICE_FLY:
        o->x += o->vx; o->y += o->vy;
        o->anim = 4 * o->aux + o->timer / 3;
        o->timer = (o->timer + 1) % 12;
        if (!wpn_on_screen_x(wpx(o->x), 12) || wpx(o->y) < -12 || wpx(o->y) >= 244) { o->fate = 2; return; }
        if ((t = wpn_target_box(wpx(o->x), wpx(o->y), 10, 10, 0x15, 0)) >= 0) {
            if (!strike(t, o->shot)) { o->phase = ICE_OFF; o->vx = -o->vx; o->vy = -0x400; return; }
            o->phase = ICE_BREAK; o->timer = 0; o->vx = o->vy = 0;
            return;
        }
        if (!wpn_solid(wpx(o->x), wpx(o->y))) return;
        SOUND(0x25);
        for (int i = 1; i < 6; ++i)
            if ((t = wpn_spawn(o->k, 0, wpx(o->x), wpx(o->y), o->right, 0xE1, wpn_hitbox(12, 12), 1, 7)) > 0) {
                wpn_set_speed(t, k_piece[i][0], k_piece[i][1]);
                W(O_PHASE + t, ICE_PIECE);
            }
        o->phase = ICE_PIECE; o->shot = 0xE1; o->hitbox = wpn_hitbox(12, 12); o->vx = k_piece[0][0]; o->vy = k_piece[0][1];
        /* fall through */
    case ICE_PIECE:
        o->x += o->vx; o->y += o->vy;
        o->anim = 12;
        if (!wpn_on_screen_x(wpx(o->x), 8) || wpx(o->y) < -8 || wpx(o->y) >= 240) { o->fate = 2; return; }
        if ((t = wpn_target(o, 0x15)) >= 0) { (void)strike(t, o->shot); o->fate = 2; }
        return;
    case ICE_BREAK:
        gathering(o);
        if (++o->timer >= 8) o->fate = 2;
        return;
    default:                                         /* off a shield */
        o->x += o->vx; o->y += o->vy;
        o->anim = o->timer / 3 % 2;
        o->timer = (o->timer + 1) % 12;
        if (!wpn_on_screen_x(wpx(o->x), 16) || wpx(o->y) < -16) o->fate = 2;
    }
}
static int cracker_set(void) { return wpn_find(K_CRACKER, -1, ICE_GATHER) > 0 || wpn_find(K_CRACKER, -1, ICE_BREAK) > 0; }

static const WpnDef k_cracker = {cracker_fire, cracker_shot, 0, 0, 0, cracker_set};
const WpnDef *mm6_wpn7_cracker(void) { return &k_cracker; }
/* ---- Slash Claw */
#define K_CLAW 71
static int claw_fire(int k)
{
    if (!(wpn_buttons_new() & 0x40) || wpn_energy(k) < 0 || !wpn_can_shoot() || wpn_count(k, -1)) return 0;
    int x, y;
    const int right = wpn_player_right();
    wpn_player_pos(&x, &y);
    if (wpn_spawn(k, 0, x, y, right, 0xE2, wpn_hitbox(20, 20), 1, 7) < 0) return 0;
    wpn_mask_clear(W_MISC);
    wpn_use(k, 1);
    return 1;
}
static void claw_shot(Shot *o)
{
    /* the wave's box in each picture: its middle ahead of him and above, half sizes (at three quarters) */
    static const uint8_t box[5][4] = {{0, 2, 10, 4}, {14, 5, 23, 6}, {14, 8, 23, 8}, {24, 8, 13, 8}, {28, 8, 9, 8}};
    int x, y;
    o->nohit = 1;
    if (o->timer >= 18) { o->fate = 2; return; }
    wpn_player_pos(&x, &y);
    const int t = o->timer++ - 2, i = t < 0 ? 0 : t / 2;
    o->hidden = t < 0 || t >= 10;
    if (o->hidden) { o->anim = 0; return; }
    const int d = o->right ? 1 : -1, ahead = 2 + t * 5 / 3;
    o->x = (x + d * ahead) * 256; o->y = (y + 1) * 256;
    o->anim = i;
    int m = R(W_MISC) | R(W_MISC + 1) << 8;
    const int bx = x + d * (ahead + box[i][0]), by = y + 1 - box[i][1];
    for (int s = wpn_target_box(bx, by, box[i][2], box[i][3], 0x15, 0); s >= 0; s = wpn_target_box(bx, by, box[i][2], box[i][3], s - 1, 0)) {
        const int b = s >= 8 ? s - 8 : 15;
        if (m >> b & 1) continue;
        m |= 1 << b;
        (void)strike(s, o->shot);
    }
    W(W_MISC, m); W(W_MISC + 1, m >> 8);
}
static int claw_set(void) { const int s = wpn_find(K_CLAW, -1, -1); return s > 0 && R(0x0624 + s) >= 7 && R(0x0624 + s) <= 10; }
static const WpnDef k_claw = {claw_fire, claw_shot, 0, 0, 0, claw_set};
const WpnDef *mm6_wpn7_claw(void) { return &k_claw; }

static const WpnDef k_bolt = {bolt_fire, bolt_shot, 0, 0, 0, bolt_set};
const WpnDef *mm6_wpn7_bolt(void) { return &k_bolt; }
