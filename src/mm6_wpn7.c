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
 *    him. He takes his shooting pose; MM7's has one of his own.
 * 72 Wild Coil, Spring Man's (weapon number 8, sprite set $5D):
 *    - New B press, 1 unit: a coil to either side of him, 2 px a frame. They fall, jump off the floor again and again, 35 px high, after two
 *      frames' rest, until they leave the screen or meet a wall or an enemy.
 *    - B held, 60 frames: he glows; letting go throws two that glitter and jump 72 px high, for 2 units.
 *    Differences: 2 to an enemy, charged 3. MM7's Mega Man lifts his arms for 7 frames first.
 * 73 Junk Shield, Junk Man's (weapon number 3, sprite set $43):
 *    - New B press, 3 units: three pieces of scrap, two small ones after each, fly out of him and go round him clockwise, 64 frames a round, 32 px
 *      from him. The next press sends them off, outwards, 4 px a frame.
 *    Differences: 28 px from him (he is smaller). A piece does 2 and is gone with what it hits, or with a small shot it stops.
 * 74 Scorch Wheel, Turbo Man's (weapon number 4, sprite set $3F):
 *    - New B press, 2 of 28 units; one at a time. Four balls of fire go round him clockwise, 27 frames a round, out to 16 px in 16 frames; then
 *      the wheel rolls off at 4 px a frame, along the floor, and falls where there is none.
 *    - What it meets, a wall too, is its end: it closes up in 6 frames. It hits once.
 *    Differences: 14 px out (he is smaller), 2 to an enemy. MM7's Mega Man lifts his arms and stands still until it rolls.
 * 75 Danger Wrap, Burst Man's (weapon number 7, sprite set $42):
 *    - New B press, 2 of 28 units; one at a time. It grows for 13 frames 30 px ahead of him, 6 above his middle: a bubble with a mine in it. It
 *      drifts on, 1.5 px a frame and ever slower (up held: a quarter of that), and rises, ever faster.
 *    - Down held: the mine alone. It falls to the floor and opens; from 160 frames on it blinks, at 180 it goes off.
 *    Differences: MM7's bubble closes round a small enemy and lifts it away; here it bursts and does 3, the mine 4. The bubble is three
 *    quarters of its size, and 24 px ahead (he is smaller).
 * 76 Noise Crush, Shade Man's (weapon number 6, sprite set $41):
 *    - New B press, 1 of 28 units; two at a time. A ring 30 px ahead of him, 6 above his middle, 4 px a frame. A wall throws it back once.
 *    - If he catches it on its way back, his next shot is the big one: as fast, free, twice the damage.
 *    Differences: MM7's Mega Man stands still for half a second as he catches it, and notes rise from him; here he glitters and small rings
 *    rise. 24 px ahead (he is smaller), 2 to an enemy, the big one 4. */
#include "mm6_weapons_ai.h"
#include <math.h>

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

/* ---- Wild Coil. W_CHARGE: frames B is held, from the throw on (0: not) */
#define K_COIL 72
static const uint8_t k_coil_colour[2] = {0x2A, 0x14};   /* (gen_weapon_data.py's) */
enum { COIL_FULL = 60, COIL_FOOT = 12 };
static int coils(int k, int charged)
{
    int x, y, n = 0;
    wpn_player_pos(&x, &y);
    for (int d = -1; d <= 1; d += 2) {
        const int s = wpn_spawn(k, 0, x + 19 * d, y - 2, d > 0, charged ? 0xE3 : 0xE2, wpn_hitbox(14, 20), 1, 7);
        if (s < 0) continue;
        wpn_set_speed(s, 0x200 * d, 0);
        W(O_PHASE + s, charged);
        ++n;
    }
    if (n) wpn_use(k, charged ? 2 : 1);
    return n;
}
static void glow(int on)
{
    const uint8_t l = on ? 0x30 : k_coil_colour[0], d = on ? 0x2A : k_coil_colour[1];
    if (wpn_foe() || (R(0x0372) == l && R(0x0373) == d)) return;
    W(0x0372, l); W(0x0373, d); W(0x46, 1);
}
static int coil_fire(int k)
{
    const int c = R(W_CHARGE);
    if (wpn_buttons_new() & 0x40) {
        if (wpn_energy(k) < 0) return 0;
        W(W_CHARGE, 1);
        return wpn_can_shoot() && wpn_count(k, -1) < 2 && coils(k, 0);
    }
    if (!c) return 0;
    if (wpn_buttons_held() & 0x40) {
        if (c < COIL_FULL + 8) W(W_CHARGE, c + 1); else W(W_CHARGE, COIL_FULL + 1);
        if (c == 24 || c == COIL_FULL) WSOUND(2, c == 24 ? 0x35 : 0x37, 0);
        glow(c >= COIL_FULL ? c & 2 : c >= 24 && !(c & 6));
        return 0;
    }
    if (c >= COIL_FULL && !wpn_can_shoot()) return 0;    /* (kept until he can) */
    W(W_CHARGE, 0); glow(0);
    return c >= COIL_FULL && wpn_energy(k) >= 2 && coils(k, 1);
}
static void coil_shot(Shot *o)
{
    const int charged = o->phase, d = o->right ? 1 : -1;
    int t;
    o->nohit = 1;
    if (o->aux) { if (--o->aux == 0) o->vy = charged ? -0x5F0 : -0x420; }
    else {
        o->vy += 0x40;
        if (o->vy > 0x700) o->vy = 0x700;
        o->x += o->vx; o->y += o->vy;
    }
    const int x = wpx(o->x), y = wpx(o->y);
    if (o->timer < 255) ++o->timer;
    o->anim = (o->timer < 14 ? 0 : o->timer < 19 ? 1 : 2) + (charged && o->timer & 2 ? 3 : 0);
    if (!wpn_on_screen_x(x, 8) || y >= 240) { o->fate = 2; return; }
    if ((t = wpn_target_box(x, y, 8, 11, 0x15, 0)) >= 0) { (void)strike(t, o->shot); o->fate = 2; return; }
    if (y < 8) return;
    if (wpn_solid(x + 7 * d, y - 4) || wpn_solid(x + 7 * d, y + 4)) { SOUND(0x25); o->fate = 2; return; }
    if (o->vy < 0 && wpn_solid(x, y - 10)) o->vy = 0;
    if (!o->aux && o->vy > 0 && wpn_solid(x, y + COIL_FOOT)) {
        int up = 0;
        while (up < 12 && wpn_solid(x, y + COIL_FOOT - 1 - up)) ++up;
        o->y = (y - up) * 256; o->vy = 0; o->aux = 2;
        if (o->timer < 14) o->timer = 14;
    }
}
static const WpnDef k_coil = {coil_fire, coil_shot, 0, 0, 0, 0};
const WpnDef *mm6_wpn7_coil(void) { return &k_coil; }

/* ---- Junk Shield: one unseen shot, its middle; timer: the angle, 256 a round; phase 1: sent off */
#define K_JUNK 73
enum { WJ_GONE = W_MISC, WJ_RADIUS, WJ_AGE, JUNK_R = 28 };     /* pieces gone (bits) */
static int junk_fire(int k)
{
    if (!(wpn_buttons_new() & 0x40) || wpn_foe() || !wpn_can_shoot()) return 0;
    int s = wpn_find(k, 0, -1), x, y;
    if (s > 0) {
        if (R(O_PHASE + s) || R(WJ_AGE) < 12) return 0;
        W(O_PHASE + s, 1);
        SOUND(0x25);
        return 1;
    }
    if (wpn_energy(k) < 0) return 0;
    wpn_player_pos(&x, &y);
    if (wpn_spawn(k, 0, x, y, wpn_player_right(), 0xE2, wpn_hitbox(8, 8), 1, 7) < 0) return 0;
    W(WJ_GONE, 0); W(WJ_RADIUS, 2); W(WJ_AGE, 0);
    wpn_use(k, 3);
    return 1;
}
static void junk_at(int i, int angle, int cx, int cy, int *x, int *y)
{
    const double a = angle * 6.283185307179586 / 256 + i * 2.0943951023931953;
    *x = cx + (int)lround(cos(a) * R(WJ_RADIUS)); *y = cy + (int)lround(sin(a) * R(WJ_RADIUS));
}
static int stops(int x, int y)                       /* (as mm6_wpn10b.c's swallow: small enemy shots; not in a boss's room) */
{
    if (R(0x0642)) return 0;
    for (int t = wpn_target_box(x, y, 7, 7, 0x15, 1); t >= 8; t = wpn_target_box(x, y, 7, 7, t - 1, 1)) {
        if ((R(O_CLASS + t) >> 4) != 0xD || wpn_hb_w(R(0x059A + t)) > 8 || wpn_hb_h(R(0x059A + t)) > 8) continue;
        W(O_TYPE + t, 0); W(0x03FC + t, 0xFF); W(0x03E5 + t, 0xFF);
        return 1;
    }
    return 0;
}
static void junk_shot(Shot *o)
{
    o->nohit = 1; o->hidden = 1; o->shot = 0;
    if (!wpn_foe() && wpn_sel_k() != K_JUNK) { o->fate = 2; return; }
    int gone = R(WJ_GONE), r = R(WJ_RADIUS), x, y;
    if (R(WJ_AGE) < 12) W(WJ_AGE, R(WJ_AGE) + 1);
    if (o->phase) { r += 4; if (r > 250) { o->fate = 2; return; } }
    else {
        wpn_player_pos(&x, &y);
        o->x = x * 256; o->y = y * 256;
        o->timer = (o->timer + 4) & 0xFF;
        r = r + 4 > JUNK_R ? JUNK_R : r + 4;
    }
    W(WJ_RADIUS, r);
    for (int i = 0; i < 3; ++i) {
        if (gone >> i & 1) continue;
        junk_at(i, o->timer, wpx(o->x), wpx(o->y), &x, &y);
        if (o->phase && (!wpn_on_screen_x(x, 8) || y < -8 || y >= 248)) { gone |= 1 << i; continue; }
        const int t = wpn_target_box(x, y, 7, 7, 0x15, 0);
        if (t >= 0) (void)strike(t, 0xE2); else if (!stops(x, y)) continue;
        gone |= 1 << i;
    }
    W(WJ_GONE, gone);
    if (gone == 7) o->fate = 2;
}
static void junk_draw(void)
{
    const int s = wpn_find(K_JUNK, 0, -1);
    if (s < 0) return;
    for (int j = 0; j < 3; ++j)                          /* the small ones 24 and 40 of 256 behind */
        for (int i = 0; i < 3; ++i) {
            int x, y;
            if (R(WJ_GONE) >> i & 1) continue;
            junk_at(i, R(0x0624 + s) - (j ? 8 + 16 * j : 0), R(0x046F + s) << 8 | R(0x0486 + s), R(0x04CB + s), &x, &y);
            wpn_draw_frame(K_JUNK, 0, j, x, y, 0);
        }
}
static const WpnDef k_junk_shield = {junk_fire, junk_shot, 0, 0, junk_draw, 0};
const WpnDef *mm6_wpn7_junk(void) { return &k_junk_shield; }

/* ---- Scorch Wheel: one unseen shot, its middle; timer: the angle, 256 a round; aux: how far out the four are */
#define K_WHEEL 74
enum { ROUND_HIM, ROLL, CLOSE };
enum { WHEEL_R = 14, WHEEL_FOOT = 12 };
static int wheel_fire(int k)
{
    int x, y;
    if (!(wpn_buttons_new() & 0x40) || wpn_energy(k) < 0 || !wpn_can_shoot() || wpn_count(k, -1)) return 0;
    wpn_player_pos(&x, &y);
    if (wpn_spawn(k, 0, x, y, wpn_player_right(), 0xE2, wpn_hitbox(20, 20), 1, 7) < 0) return 0;
    wpn_use(k, 2);
    return 1;
}
static void wheel_shot(Shot *o)
{
    o->nohit = 1; o->hidden = 1;
    o->timer = (o->timer + 10) & 0xFF;
    if (o->phase == CLOSE) {
        if (o->aux < 3) o->fate = 2; else o->aux -= 3;
        return;
    }
    if (o->phase == ROUND_HIM) {
        int px, py;
        wpn_player_pos(&px, &py);
        o->x = px * 256; o->y = py * 256;
        if (o->aux < WHEEL_R) ++o->aux;
        else { o->phase = ROLL; o->right = wpn_player_right(); o->vy = 0; SOUND(0x25); }
    } else {
        o->x += o->right ? 0x400 : -0x400;
        o->vy += 0x40;
        if (o->vy > 0x700) o->vy = 0x700;
        o->y += o->vy;
    }
    const int x = wpx(o->x), y = wpx(o->y), t = wpn_target_box(x, y, o->aux + 4, o->aux + 4, 0x15, 0);
    if (t >= 0) { (void)strike(t, o->shot); o->phase = CLOSE; return; }
    if (o->phase == ROUND_HIM) return;
    if (!wpn_on_screen_x(x, 24) || y >= 256) { o->fate = 2; return; }
    if (y < 8) return;
    if (wpn_solid(x, y + WHEEL_FOOT)) {
        int up = 0;
        while (up < 12 && wpn_solid(x, y + WHEEL_FOOT - 1 - up)) ++up;
        o->y = (y - up) * 256; o->vy = 0;
    }
    if (wpn_solid(x + (o->right ? 10 : -10), wpx(o->y) - 4)) o->phase = CLOSE;
}
static void wheel_draw(void)
{
    const int s = wpn_find(K_WHEEL, 0, -1);
    if (s < 0) return;
    const int cx = R(0x046F + s) << 8 | R(0x0486 + s), cy = R(0x04CB + s), r = R(0x03E5 + s);
    for (int i = 0; i < 4; ++i) {
        const double a = (R(0x0624 + s) + 64 * i) * 6.283185307179586 / 256;
        wpn_draw_frame(K_WHEEL, 0, R(0x0624 + s) >> 5 & 3, cx + (int)lround(cos(a) * r), cy + (int)lround(sin(a) * r), 0);
    }
}
static const WpnDef k_scorch_wheel = {wheel_fire, wheel_shot, 0, 0, wheel_draw, 0};
const WpnDef *mm6_wpn7_wheel(void) { return &k_scorch_wheel; }

/* ---- Danger Wrap. aux: 0 level, 1 up, 2 a mine */
#define K_WRAP 75
enum { WRAP_GROW, WRAP_FLOAT, WRAP_POP, WRAP_FALL, WRAP_LIE, WRAP_BLAST };
static int wrap_fire(int k)
{
    int x, y;
    if (!(wpn_buttons_new() & 0x40) || wpn_energy(k) < 0 || !wpn_can_shoot() || wpn_count(k, -1)) return 0;
    const int right = wpn_player_right(), pad = wpn_buttons_held();
    wpn_player_pos(&x, &y);
    const int s = wpn_spawn(k, 0, x + (right ? 24 : -24), y - 4, right, 0xE3, wpn_hitbox(20, 20), 1, 7);
    if (s < 0) return 0;
    W(0x03E5 + s, pad & 8 ? 1 : pad & 4 ? 2 : 0);
    wpn_mask_clear(W_MISC);
    wpn_use(k, 2);
    return 1;
}
static void wrap_blast(Shot *o)
{
    const int x = wpx(o->x), y = wpx(o->y) - 4;
    o->phase = WRAP_BLAST; o->timer = 0; o->vx = o->vy = 0; o->shot = 0xE4; o->hitbox = wpn_hitbox(32, 32);
    wpn_explode(o);
    for (int i = 0; i < 4; ++i) wpn_explosion_at(o->k, x + (i & 1 ? 9 : -9), y + (i & 2 ? 9 : -9));
    SOUND(0x27);
}
static void wrap_shot(Shot *o)
{
    const int d = o->right ? 1 : -1;
    int t;
    o->nohit = 1;
    ++o->timer;
    if (o->phase >= WRAP_FALL) {
        if (o->phase == WRAP_BLAST) {
            (void)wpn_hit_once(o, o->shot, W_MISC);
            if (o->timer >= wpn_expl_frames()) o->fate = 2;
            return;
        }
        o->vy += 0x30;
        if (o->vy > 0x600) o->vy = 0x600;
        o->y += o->vy;
        const int x = wpx(o->x), y = wpx(o->y);
        if (y >= 248 || !wpn_on_screen_x(x, 16)) { o->fate = 2; return; }
        if (y >= 8 && wpn_solid(x, y + 9)) {
            int up = 0;
            while (up < 12 && wpn_solid(x, y + 8 - up)) ++up;
            o->y = (y - up) * 256; o->vy = 0; o->phase = WRAP_LIE;
        } else if (o->vy > 0x100) o->phase = WRAP_FALL;
        o->anim = o->phase == WRAP_FALL ? 6 : o->timer >= 147 && o->timer & 4 ? 8 : 7;
        if (o->timer >= 167 || wpn_target_box(x, y, 9, 8, 0x15, 0) >= 0) wrap_blast(o);
        return;
    }
    if (o->phase == WRAP_GROW) {
        o->anim = o->timer < 2 ? 3 : o->timer < 6 ? 4 : 5;
        if (o->timer < 13) return;
        o->timer = 0;
        if (o->aux == 2) { o->phase = WRAP_FALL; o->anim = 6; o->vy = 0; return; }
        o->phase = WRAP_FLOAT; o->vx = o->aux ? 0x54 * d : 0x180 * d; o->vy = 0;
    }
    if (o->phase == WRAP_POP) { o->anim = o->timer < 4 ? 5 : 4; if (o->timer >= 7) o->fate = 2; return; }
    const int least = o->aux ? 0x1F : 0xB3;
    if (o->vx * d > least) o->vx -= (o->aux ? 1 : 4) * d;
    o->vy = o->vy > -0x20D ? o->vy - 11 : -0x20D;
    o->x += o->vx; o->y += o->vy;
    o->timer %= 40;
    o->anim = o->timer < 12 ? 1 : o->timer < 20 ? 0 : o->timer < 32 ? 1 : 2;
    const int x = wpx(o->x), y = wpx(o->y);
    if (!wpn_on_screen_x(x, 12) || y < -12) { o->fate = 2; return; }
    if ((t = wpn_target_box(x, y, 11, 11, 0x15, 0)) >= 0) {
        if (strike(t, o->shot)) wpn_explosion_at(o->k, x, y);
        o->phase = WRAP_POP; o->timer = 0;
        return;
    }
    if (y >= 16 && wpn_solid(x, y - 6)) { o->phase = WRAP_POP; o->timer = 0; SOUND(0x25); }
}
static int wrap_set(void)                            /* the bubble's tiles, or the others */
{
    const int s = wpn_find(K_WRAP, -1, -1);
    return s > 0 && R(O_PHASE + s) != WRAP_FLOAT;
}
static const WpnDef k_danger_wrap = {wrap_fire, wrap_shot, 0, 0, 0, wrap_set};
const WpnDef *mm6_wpn7_wrap(void) { return &k_danger_wrap; }

static const WpnDef k_bolt = {bolt_fire, bolt_shot, 0, 0, 0, bolt_set};
const WpnDef *mm6_wpn7_bolt(void) { return &k_bolt; }

/* ---- Noise Crush. W_CHARGE: 0, or 1-32 he has caught one (it counts the glitter). phase: 0 out, 1 on its way back, 2 the big one */
#define K_NOISE 76
static const uint8_t k_noise_colour[2] = {0x3C, 0x1C};   /* (gen_weapon_data.py's) */
static void noise_glow(int on)
{
    const uint8_t l = on ? 0x30 : k_noise_colour[0], d = on ? 0x2C : k_noise_colour[1];
    if (wpn_foe() || (R(0x0372) == l && R(0x0373) == d)) return;
    W(0x0372, l); W(0x0373, d); W(0x46, 1);
}
static int noise_fire(int k)
{
    int x, y;
    const int c = R(W_CHARGE), right = wpn_player_right();
    if (c) { W(W_CHARGE, c < 32 ? c + 1 : 1); noise_glow(c & 4); }
    if (!(wpn_buttons_new() & 0x40) || (!c && wpn_energy(k) < 0) || !wpn_can_shoot() || wpn_count(k, -1) >= 2) return 0;
    if (wpn_find(k, -1, 2) > 0 || wpn_find(k, -1, 3) > 0 || (c && wpn_count(k, -1))) return 0;     /* (the big one and the small ones have other tiles) */
    wpn_player_pos(&x, &y);
    const int s = wpn_spawn(k, 0, x + (right ? 24 : -24), y - 4, right, c ? 0xE4 : 0xE2, c ? wpn_hitbox(14, 30) : wpn_hitbox(10, 16), 1, 7);
    if (s < 0) return 0;
    wpn_set_speed(s, right ? 0x400 : -0x400, 0);
    if (c) { W(O_PHASE + s, 2); W(W_CHARGE, 0); noise_glow(0); } else wpn_use(k, 1);
    return 1;
}
static void noise_shot(Shot *o)
{
    const int big = o->phase == 2, d = o->vx > 0 ? 1 : -1;
    int t;
    o->nohit = 1;
    if (o->phase == 3) { o->fate = 2; return; }          /* (its tiles stay a frame longer than it) */
    o->x += o->vx;
    if (o->timer < 254) ++o->timer; else o->timer -= 80;
    o->anim = big ? (o->timer < 7 ? 4 : 5 + (o->timer / 2 & 1)) : o->timer < 2 ? 0 : o->timer < 5 ? 1 : 2 + (o->timer / 2 & 1);
    const int x = wpx(o->x), y = wpx(o->y);
    if (!wpn_on_screen_x(x, 8)) { if (big) { o->phase = 3; o->hidden = 1; } else o->fate = 2; return; }
    if ((t = wpn_target_box(x, y, big ? 8 : 5, big ? 15 : 8, 0x15, 0)) >= 0) { (void)strike(t, o->shot); if (big) { o->phase = 3; o->hidden = 1; } else o->fate = 2; return; }
    if (o->phase == 1) {
        int px, py;
        wpn_player_pos(&px, &py);
        if (x - px < 12 && px - x < 12 && y - py < 20 && py - y < 20) { if (!R(W_CHARGE)) W(W_CHARGE, 1); SOUND(0x37); o->fate = 2; return; }
    }
    if (y >= 8 && y < 240 && wpn_solid(x + 5 * d, y)) {
        if (o->phase) { if (big) { o->phase = 3; o->hidden = 1; } else o->fate = 2; return; }
        o->phase = 1; o->vx = -o->vx; o->right = o->vx > 0; SOUND(0x25);
    }
}
static void noise_draw(void)
{
    const int c = R(W_CHARGE);
    int x, y;
    if (!c || wpn_find(K_NOISE, -1, 2) > 0) return;
    wpn_player_pos(&x, &y);
    for (int i = 0; i < 2; ++i) wpn_draw_frame(K_NOISE, 0, 0, x + (i ? 9 : -8), y - 6 - ((c + 16 * i) & 31) * 3 / 4, 0);
}
static int noise_set(void) { return wpn_find(K_NOISE, -1, 2) > 0 || wpn_find(K_NOISE, -1, 3) > 0; }
static const WpnDef k_noise = {noise_fire, noise_shot, 0, 0, noise_draw, noise_set};
const WpnDef *mm6_wpn7_noise(void) { return &k_noise; }
