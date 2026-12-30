/* [MM7] Burst Man's stage (mm6_enemies7x.c includes it): what lives and moves there. Measured in the running original; what is ours is said where it is.
 * The liquids: mm6_liquid7.c. stage RAM: 4 he is in the crab machine's room, its shutter stays shut */
enum { BU_IN = 4 };
#include "mm6_liquid7.h"
/* the liquid carries him: at its surface he stands on this, which nobody sees */
static void ai_raft(Obj *o)
{
    enum { UP = 8 };                                     /* its top over its middle */
    int kind;
    const int32_t y0 = o->y;
    const int page = R(0x46F), top = mm6_liquid7_surface(page, &kind) + LQ_FLOAT, feet = R(0x4CB) + PLAYER_FEET, ride = en_rider(o), vy = (int8_t)R(0x5C8), x = R(0x486);
    const int head = top - 34, on = still7() && !R(0x4B4) && kind == LQ_PURPLE && top > LQ_FLOAT && top < 236 &&
        !en_solid(en_tile(o->stage, page * 256 + x - 6, head < 0 ? 0 : head)) && !en_solid(en_tile(o->stage, page * 256 + x + 6, head < 0 ? 0 : head)) &&
        (ride || (feet <= top + 4 && vy < 1));           /* (he falls in with what speed he has) */
    o->hidden = 1;
    o->x = (page * 256 + x) * 256;
    if (!on) { o->cls = 0; o->y = 120 << 8; o->aux = 0; W(O_INBOX + o->slot, 0); return; }
    o->y = (top + UP) << 8;
    en_oneway(o);
    if (ride && o->aux && o->y - y0 < 4 << 8 && y0 - o->y < 4 << 8) en_carry(o, 1, o->x, y0);
    o->aux = 1;
}

/* The countdown: a block to stand on with a valve on top or at a side. Once he has touched that it counts 3, 2, 1, 0 and bursts */
static void ai_count(Obj *o)
{
    static const uint8_t k[][2] = {{1, 4}, {2, 5}, {2, 40}, {3, 40}, {4, 40}, {5, 40}, {6, 30}};   /* (the sixth: the original has another 10 of it) */
    int f = 0, t = o->timer, i = 0;
    if (!o->phase) o->phase = 1 + (o->aux < 3 ? o->aux : 0);
    const int where = o->phase - 1, ride = en_rider(o), dx = dist_x(o), dy = dist_y(o);
    if (!t) {
        if (where ? dy > -26 && dy < 22 && (where == 1 ? dx < 0 && dx > -27 : dx > 0 && dx < 27) : ride) { o->timer = 1; SOUND(0x25); }
    } else {
        while (i < 6 && t >= k[i][1]) t -= k[i++][1];
        f = k[i][0];
        if (i > 1 && !t) SOUND(0x25);
        if (++o->timer > 198) {
            o->cls = (uint8_t)(0xD0 | o->kd->contact); o->hitbox = (uint8_t)en_hitbox(48, 48); o->hidden = 1;
            if (o->timer == 200) SOUND(0x35);
            if (o->timer > 202) o->fate = 3;
            return;
        }
    }
    en_hold(o, where * 7 + f);
    en_oneway(o);
}

/* A mine in a bubble: it bobs, comes nearer slowly and bursts when he touches it, into eight */
static void ai_mine(Obj *o)
{
    if (!o->phase) { o->phase = 1; o->vx = px(o->y); }   /* (where the list has it) */
    const int t = o->timer, dx = dist_x(o), dy = dist_y(o);
    o->timer = (t + 1) % 192;
    en_hold(o, t / 12 % 8);
    en_shield(o); o->cls &= 0xF0; en_take_hits(o);
    o->y = o->vx * 256 + 16 * sine(t % 64, 64);
    if (dx > -80 && dx < 80 && dy > -80 && dy < 80 && t % 4 == 0) o->x += dx > 0 ? 256 : -256;
    if (dx < -19 || dx > 19 || dy < -24 || dy > 24) return;
    static const int8_t way[8][2] = {{0, -8}, {6, -6}, {8, 0}, {6, 6}, {0, 8}, {-6, 6}, {-8, 0}, {-6, -6}};
    for (int i = 0; i < 8; ++i) { const int s = en_spawn(o->stage, T_FLAK, px(o->x), px(o->y), 0); if (s >= 0) en_set_speed(s, way[i][0] * 64, way[i][1] * 64); }
    SOUND(0x35); o->fate = 2;
}
static void ai_flak(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer / 3 % 2);
    if (++o->timer > 13) { o->fate = 2; return; }
    en_move_free(o);
}

/* It swims to the left, waves of 43 px */
static void ai_fish(Obj *o)
{
    static const uint8_t k[8] = {0, 3, 4, 3, 0, 1, 2, 1};
    if (en_take_hits(o) == 2) return;
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); }
    const int t = o->timer;
    o->timer = (t + 1) % 232;
    en_hold(o, k[t / 8 % 8]);
    o->right = 0;
    o->x -= 0xC0;
    o->y = o->aux * 256 + 21 * (256 - sine(t % 116 + 29, 116));
}

/* A Met in the liquid: hidden 60 frames; it comes up, fires, jumps at him (half the gravity), hides again */
static void ai_diver(Obj *o)
{
    static const uint8_t up[][2] = {{4, 3}, {0, 3}, {5, 3}, {6, 3}, {7, 3}, {6, 3}, {0, 99}}, down[][2] = {{7, 3}, {0, 3}, {4, 3}, {3, 3}, {8, 3}, {3, 3}, {8, 3}, {3, 99}};
    static const int8_t feet[2] = {-6, 6};
    const int t = o->timer;
    int f = 3;
    if (!o->phase) { o->phase = 1; o->vy = 0x100; o->timer = px(o->x) % 40; }
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    if (o->phase == 1) en_shield(o);
    if (en_take_hits(o) == 2) return;
    o->timer = t + 1;
    if (o->phase == 1) {                                 /* under its helmet */
        const int dx = dist_x(o);
        f = o->aux ? frame_at(down, 8, t) : 3;
        if (t >= 60 && dx > -150 && dx < 150) { o->phase = 2; o->timer = 0; } else if (t > 100) o->timer = 60;
    } else if (o->phase == 2) {                          /* looks out */
        f = frame_at(up, 7, t);
        if (!t) en_face_player(o);
        if (t == 10) { SOUND(0x25); fire(o, T_PELLET, -8, 2, -0x200, 0); }
        if (t == 19) { const int dx = dist_x(o); o->phase = 3; o->timer = 0; o->vy = -0x400; o->vx = dx > 12 ? 0x140 : dx < -12 ? -0x140 : 0; }
    } else {                                             /* in the liquid */
        f = t < 4 ? 9 : 10;
        if (!en_solid(en_tile(o->stage, px(o->x) + (o->vx > 0 ? 9 : -9), px(o->y)))) o->x += o->vx;
        o->vy -= 0x20;                                   /* (en_fall4 adds .40) */
        if (en_fall4(o, 10, -10, feet, 2) == 1 && t > 4) { o->phase = 1; o->timer = 0; o->aux = 1; o->vy = 0x100; }
        if (t > 240) o->timer = 200;
        en_hold(o, f);
        return;
    }
    en_hold(o, f);
    en_fall4(o, 10, -10, feet, 2);
}

/* ---- the crab machine -------------------------------------------------------- *
 * It walks 13 px nearer, blows three big bubbles that burst into three small ones each, walks another 12, raises its claws and fires three flames, walks back.
 * At three quarters of its size (MM6 has 64 sprites). When it is beaten the purple liquid comes, and the ceiling's spikes are gone */
static void crab_beaten(Obj *o) { mm6_crossover_switch_group(o->stage, M7_SW_OUT); }
static void ai_crab(Obj *o)
{
    static const uint8_t k[][2] = {{0, 15}, {4, 3}, {5, 6}, {6, 3}, {7, 5}, {6, 2}, {5, 56}, {4, 6}, {0, 2}}, claws[][2] = {{1, 7}, {2, 16}, {3, 3}, {2, 19}, {3, 5}, {2, 24}, {3, 5}, {2, 8}};
    if (!o->phase) {
        if (mm6x_group_on(o->stage, M7_SW_OUT)) { o->fate = 2; return; }
        o->phase = 1; o->timer = 0; o->y = 164 << 8; o->right = 0;
    }
    const int t = o->timer++ + (o->phase == 2 ? 199 : 0);   /* (the timer is a byte: phase 2 is what comes after the bubbles) */
    int f = 0;
    if (R(0x56) || !still7()) { o->phase = 1; o->timer = 0; en_hold(o, 0); return; }
    if (t == 198) { o->phase = 2; o->timer = 0; }
    if (en_take_hits(o) == 2) { crab_beaten(o); o->fate = 3; SOUND(0x35); return; }
    if (t < 36) f = 0;
    else if (t < 101) { f = 8 + (t - 36) / 6 % 6; if (t % 4 == 0 && t < 84) o->x -= 256; }
    else if (t < 199) {
        f = frame_at(k, 9, t - 101);
        const int n = (t - 131) / 4;
        if (t >= 131 && n < 3 && (t - 131) % 4 == 0) {
            static const int v[3][2] = {{-0x166, -0x166}, {-0x200, -0xE6}, {-0x200, 0}};
            const int s = fire(o, T_FOAM, -26, 8, v[n][0], v[n][1]);
            if (s >= 0) W(O_AUX + s, 104 - 20 * n - (n == 2 ? 16 : 0));
            if (!n) SOUND(0x25);
        }
    } else if (t < 264) { f = 8 + (t - 199) / 6 % 6; if (t % 4 == 0 && t < 247) o->x -= 256; }
    else if (t < 287) f = 0;
    else if (t < 374) {
        f = frame_at(claws, 8, t - 287);
        if (t == 311 || t == 334 || t == 363) { SOUND(0x3B); fire(o, T_EMBER, -34, 10, -0x380, 0); }
    } else if (t < 447) { f = 13 - (t - 374) / 6 % 6; if (t % 4 == 0 && t < 422) o->x += 256; }
    else { o->phase = 1; o->timer = 101; }                                 /* from the bubbles on, over and over */
    en_hold(o, f);
}
/* aux: how long it flies; phase 1: a small one */
static void ai_foam(Obj *o)
{
    static const uint8_t grow[][2] = {{0, 7}, {1, 8}, {2, 4}};
    if (o->phase == 1) {
        o->hitbox = (uint8_t)en_hitbox(12, 12);
        if (en_take_hits(o) == 2) { o->fate = 5; return; }
        en_hold(o, 2 + o->timer / 5 % 2);
        o->vy += 6;
        en_move_free(o);
        if (++o->timer > 130 || px(o->y) < 20 || px(o->y) > 186) o->fate = 5;
        return;
    }
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    const int t = o->timer++;
    en_hold(o, t < 19 ? frame_at(grow, 3, t) : 4 + (t / 8 & 1));
    en_move_free(o);
    const int x = px(o->x) & 255;
    if (t < o->aux && x > 26) return;
    static const int v[3][2] = {{0x180, -0x100}, {0x1C0, 0x60}, {-0x140, 0xC0}};
    SOUND(0x35);
    for (int i = 0; i < 3; ++i) {
        const int s = en_spawn(o->stage, T_FOAM, px(o->x) + (x < 40 ? 6 : 0), px(o->y), 0);
        if (s >= 0) { W(O_PHASE + s, 1); en_set_speed(s, x < 40 && v[i][0] < 0 ? -v[i][0] : v[i][0], v[i][1]); }
    }
    o->fate = 2;
}
static void ai_ember(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer < 4 ? 0 : o->timer < 8 ? 1 : 2);
    if (o->timer < 20) ++o->timer;
    en_move_free(o);
    if ((px(o->x) & 255) < 24 || (px(o->x) & 255) > 250) o->fate = 5;
}

/* ---- Burst Man -------------------------------------------------------------- *
 * As measured, over and over:
 *   three soap bubbles from his antenna, in a column across the room;
 *   four bubbles come up from the floor under the player: they bear him, up to the spikes of the ceiling if he stays;
 *   a jump of 27 px, to and fro;
 *   three mines in bubbles, which drift at the player: one closes round him and takes him up to the spikes, unless he struggles free (any buttons).
 * At three quarters of his size, his bubbles too, but for those from the floor */
enum { BM_SOAP, BM_CALL, BM_CROUCH, BM_JUMP, BM_THROW };
enum { BM_FLOOR = 176, BM_FREE = 10 /* how often he has to press something */ };
#define FRAME(...) do { static const uint8_t k[][2] = {__VA_ARGS__}; f = frame_at(k, sizeof k / sizeof k[0], t); } while (0)
static void ai_burst(Obj *o)
{
    if (en_boss_hits(o) == 2) return;
    const int t = o->timer, page = px(o->x) & ~255, x = px(o->x) & 255;
    int f = 0, next = -1;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    if (o->phase != BM_JUMP) en_face_player(o);
    switch (o->phase) {
    case BM_SOAP:
        FRAME({0, 27}, {22, 8}, {23, 4}, {24, 2}, {25, 2}, {26, 20}, {25, 2}, {26, 18}, {25, 1}, {0, 43});
        if (t == 62) {
            SOUND(0x25);
            for (int i = 0; i < 3; ++i) { const int s = fire(o, T_SOAP, -16, -24, -0xC0, 0); if (s >= 0) W(O_AUX + s, i); }
        }
        if (t == 126) next = BM_CALL;
        break;
    case BM_CALL:
        FRAME({4, 6}, {5, 8}, {6, 16}, {8, 4}, {7, 2}, {18, 6}, {20, 6});
        if (t >= 48) f = t / 6 % 2 ? 19 : 20;
        if (t >= 33 && (t - 33) % 60 == 0) {
            static const int8_t at[4] = {30, 0, -6, 18};
            int px7, py7;
            en_player_pos(&px7, &py7);
            px7 = (px7 & 255) + at[(t - 33) / 60];
            en_spawn(o->stage, T_LIFTER, page + (px7 < 34 ? 34 : px7 > 222 ? 222 : px7), 200, 0);
            SOUND(0x25);
        }
        if (t == 213) next = BM_CROUCH;
        break;
    case BM_CROUCH:
        FRAME({0, 34}, {1, 3}, {2, 8}, {1, 8});
        if (t == 52) { next = BM_JUMP; o->vy = -0x700; o->vx = x > 189 ? -0x80 : 0x80; }
        break;
    case BM_JUMP:
        f = 3;
        o->x += o->vx; o->y += o->vy; o->vy += 0x42;
        if (o->y >= BM_FLOOR << 8) { o->y = BM_FLOOR << 8; next = BM_THROW; SOUND(0x35); }
        break;
    default:
        FRAME({2, 1}, {1, 2}, {2, 22}, {1, 2}, {0, 26}, {9, 200});
        if (t >= 53) f = t >= 53 + 222 ? 9 : (t - 53) % 74 < 62 ? 9 : (t - 53) % 74 < 68 ? 10 : 11;
        if (t >= 53 + 73 && t < 53 + 222 && (t - 53 - 73) % 74 == 0) { SOUND(0x3B); fire(o, T_DANGER, -21, 4, 0, 0); }
        if (t == 252) next = -2;
        if (t >= 252 && t < 255) next = -1;
    }
    en_hold(o, f);
    if (next == -2) next = -1;
    if (o->phase == BM_THROW && t >= 254) next = BM_SOAP;
    if (next >= 0) { o->phase = next; o->timer = 0; } else o->timer = t + 1;
}
#undef FRAME
static void ai_soap(Obj *o)
{
    static const int8_t to[3] = {-24, -2, 20};
    const int t = o->timer;
    if (en_slot_kind(FIRST_SLOT) != T_BURST) { o->fate = 5; return; }
    if (en_take_hits(o) == 2) { o->fate = 5; return; }
    if (!o->phase) { o->phase = 1; o->vy = 0; }
    en_hold(o, t < 6 ? 0 : t / 6 % 4);
    o->x += o->right ? (t < 24 ? 0xC0 : 0x80) : (t < 24 ? -0xC0 : -0x80);
    o->y = (BM_FLOOR - 24) * 256 + (to[o->aux % 3] + 24) * 256 * (t < 24 ? t : 24) / 24 + 4 * sine(t % 72, 72);
    if (++o->timer > 200) o->timer -= 72;
    const int x = px(o->x) & 255;
    if (x < 26 || x > 230) o->fate = 5;
}
static void ai_spiked(Obj *o)                             /* he is in the spikes: MM6 looks for them only where he goes himself */
{
    int x, y;
    en_player_pos(&x, &y);
    o->hidden = 1; o->x = x * 256; o->y = y * 256; o->cls = (uint8_t)(0xD0 | o->kd->contact);
    W(0xA2, R(0xA2) & 0x40);                             /* (no blinking saves him; bit 6: the QA's) */
    if (++o->timer > 3) o->fate = 2;
}
static void ai_lifter(Obj *o)
{
    const int t = o->timer, ride = en_rider(o);
    const int32_t y0 = o->y;
    if (en_slot_kind(FIRST_SLOT) != T_BURST) { o->fate = 5; return; }
    if (t < 40) { o->cls = 0; en_hold(o, t < 6 ? 0 : t < 12 ? 1 : 2); if (t == 39) o->y = 192 << 8; ++o->timer; return; }
    if (t < 90) ++o->timer;
    if (t >= 66) { o->vy = o->vy > -0x21C ? o->vy - 0x20 : -0x21C; o->y += o->vy; }
    en_hold(o, ride ? 5 : 3 + (t / 6 & 1));
    en_oneway(o);
    if (ride) en_carry(o, 1, o->x, y0);
    if (ride && px(o->y) < 58) { en_spawn(o->stage, T_SPIKED, px(o->x), 30, 0); o->fate = 5; return; }
    if (px(o->y) < 30) { o->fate = 5; SOUND(0x35); }
}
/* phase 0: grows in his hand, 1 flies, 2 it has him, 3 the mine alone falls. aux: how often he pressed something | the buttons of the frame before << 8 */
static void ai_danger(Obj *o)
{
    const int t = o->timer;
    if (en_slot_kind(FIRST_SLOT) != T_BURST) { o->fate = 5; return; }
    o->cls = 0;
    o->timer = t < 250 ? t + 1 : 200;
    if (!o->phase) {
        en_hold(o, t < 15 ? 3 : 4);
        if (t < 30) return;
        o->phase = 1; o->timer = 0; o->vx = o->right ? 0xC0 : -0xC0; o->vy = -0x80;
        return;
    }
    const int dx = dist_x(o), dy = dist_y(o);
    if (o->phase == 1) {
        en_hold(o, t / 10 % 3);
        o->vy += dy > 0 ? 8 : -8;
        if (o->vy > 0x100) o->vy = 0x100;
        if (o->vy < -0x200) o->vy = -0x200;
        const int x = px(o->x) & 255;
        if (o->vx > 0 ? x < 218 : x > 37) o->x += o->vx;
        o->y += o->vy;
        if (o->y > 191 << 8) o->y = 191 << 8;
        if (o->y < 32 << 8) { o->fate = 5; return; }
        if (dx > -16 && dx < 16 && dy > -20 && dy < 20 && R(0x94) != 6 && !(R(0xA2) & 0x3F) && !en_offscreen(o)) {
            for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) if (s != o->slot && en_slot_kind(s) == T_DANGER && R(O_PHASE + s) == 2) return;   /* (one at a time) */
            o->phase = 2; o->timer = 0; o->aux = 0; o->vy = 0; SOUND(0x3B);
        }
        return;
    }
    if (o->phase == 2) {
        const int pad = R(0x40), was = o->aux >> 4 & 15, now = (pad & 0xC0) >> 4 | (pad & 3);
        int n = o->aux & 15;
        if (pad && now != was && now && n < 15) ++n;
        o->aux = n | now << 4;
        en_hold(o, t < 5 ? 5 : t < 10 ? 6 : 7 + t / 8 % 3);
        if (o->vy > -0x200) o->vy -= 0xA;
        o->y += o->vy;
        const int x = px(o->x) & 255;
        if (x < 38) o->x += 256;
        if (x > 217) o->x -= 256;
        mm6_player7_hold(px(o->x), px(o->y), R(0x3B7) >> 6 & 1);
        if (px(o->y) < 40) { en_spawn(o->stage, T_SPIKED, px(o->x), 30, 0); o->fate = 5; return; }
        if (n < BM_FREE) return;
        o->phase = 3; o->timer = 0; o->vy = 0; SOUND(0x35);
        return;
    }
    en_hold(o, 10 + (t / 6 & 1));                        /* it lies there and bursts */
    if (o->y < 201 << 8) { o->y += o->vy; o->vy += 0x40; if (o->y > 201 << 8) o->y = 201 << 8; }
    if (t < 60) return;
    o->cls = (uint8_t)(0xD0 | o->kd->contact); o->hitbox = (uint8_t)en_hitbox(24, 24);
    if (t > 63) { o->fate = 3; SOUND(0x35); }
}

/* once a frame: the liquid, what bears him on it, the shutter of the crab machine's room */
static void burst_tick(int k)
{
    uint8_t *m = en_stage_ram();
    const int crab = mm6_liquid7_crab(), page = R(0x46F), x = R(0x486), in = page == crab - 1 || (page == crab && x < 30 && !m[BU_IN]), on = mm6x_group_on(k, M7_SW_IN);
    int kind;
    if (page < crab) m[BU_IN] = 0; else if (!in) m[BU_IN] = 1;
    mm6_liquid7_tick(1);
    if (page <= crab && in && !on) mm6_crossover_switch_group(k, M7_SW_IN);
    if (page >= crab && !in && on) { SOUND(0x35); mm6_crossover_unswitch_group(k, M7_SW_IN); }
    if (page < crab && mm6x_group_on(k, M7_SW_OUT)) mm6_crossover_unswitch_group(k, M7_SW_OUT);
    mm6_liquid7_surface(page, &kind);
    if (still7() && kind == LQ_PURPLE && !en_count(k, T_RAFT)) en_spawn(k, T_RAFT, page * 256 + x, 120, 0);
}
static int burst_build(int s) { return place(s, T_CRAB, 0, LQ_CRAB, 192, 164) && need(s, T_RAFT, LQ_CRAB); }
