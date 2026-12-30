/* [MM7] Shade Man's stage (mm6_enemies7x.c includes it): what lives and moves there. Measured in the running original; what is ours is said where it is.
 * stage RAM: 4 he is in the pumpkin's room, or in the lift's: its shutter stays shut; 5 how long the candles still burn (in 4 frames);
 * 6 the lift bears him out of the room; 7 zombies at the lift's stop, 8 its clock; 9-15 Shade Man's: 9 he is stone, 10-15 his colours before */
enum { SH_IN = 4, SH_LIT, SH_RIDE, SH_WAVE, SH_CLOCK, SH_STONE, SH_PAL };
enum { SH_FLOOR = 208, SH_STOP = 161 /* the lift's top where it stops */, SH_OPEN = 24 /* the zombie's frame in the open coffin */ };
/* the graveyard's zombies: a controller's in MM7. (Their floor: where the ground is) */
static const struct { uint8_t page, x; } k_grave[] = {{1, 182}, {2, 166}, {2, 208}, {2, 240}};
static int floor7(int stage, int x, int y) { while (y < 236 && !en_solid(en_tile(stage, x, y))) y += 4; while (y > 0 && en_solid(en_tile(stage, x, y - 1))) --y; return y; }
/* The lift goes into the background (mm6x9_bt_*): it is 128 px wide, and MM6 has 8 sprites a line. In the first palette of its rooms, two greys and a
 * light yellow, 0 the black: standing, and with the two pictures of its jet */
static uint8_t s_lift7[3][32][128];
static int lift_build(void)
{
    static uint8_t c[CANVAS][CANVAS];
    static const uint8_t f[3] = {0, 1, 3};
    uint8_t rgb[16 * 3];
    if (!load_block(0x5F) || !mm6x7_colours(0x87, rgb)) return 0;
    for (int i = 0; i < 3; ++i) {
        memset(c, 0, sizeof c);
        if (!draw_set(0x5E, f[i], 0, c)) return 0;
        for (int y = 0; y < 32; ++y) for (int x = 0; x < 128; ++x) {
            const uint8_t *q = rgb + 3 * c[MID - 16 + y][MID - 64 + x];
            const int l = q[0] + 2 * q[1] + q[2], grey = abs(q[0] - q[1]) < 40 && abs(q[2] - q[1]) < 40;
            s_lift7[i][y][x] = (uint8_t)(!c[MID - 16 + y][MID - 64 + x] ? 0 : !grey ? 3 : l < 200 ? 0 : l < 520 ? 1 : 2);
        }
    }
    return 1;
}
static int shade_build(int s)
{
    for (unsigned i = 0; i < sizeof k_grave / sizeof k_grave[0]; ++i) if (!place(s, T_ZOMBIE, 0x40, k_grave[i].page, k_grave[i].x, 180)) return 0;
    return lift_build() && need(s, T_SLAB, SH_SHAFT) && need(s, T_ZOMBIE, SH_SHAFT);
}
#define FRAME(...) do { static const uint8_t k_[][2] = {__VA_ARGS__}; f = frame_at(k_, sizeof k_ / sizeof k_[0], t); } while (0)

/* The crow on its post: it looks about, snaps at him when he is near, turns when he has passed */
static void ai_crow(Obj *o)
{
    const int t = o->timer, dx = dist_x(o), dy = dist_y(o);
    int f = 0;
    if (en_take_hits(o) == 2) return;
    if (!o->phase) { o->phase = 1; o->timer = 0; en_face_player(o); return; }
    if (o->phase == 1) {
        FRAME({2, 39}, {1, 1}, {0, 16}, {9, 3}, {10, 3}, {9, 3}, {0, 14}, {9, 2}, {10, 2}, {9, 2}, {0, 4}, {9, 2}, {10, 2}, {9, 2}, {0, 73}, {1, 4}, {2, 9});
        o->timer = (t + 1) % 181;
        if (dx > 8 ? !o->right : dx < -8 && o->right) { o->phase = 3; o->timer = 0; }
        else if (dx > -64 && dx < 64 && dy > -40 && dy < 40) { o->phase = 2; o->timer = 0; SOUND(0x25); }
    } else if (o->phase == 2) {
        FRAME({3, 4}, {4, 20}, {8, 2}, {4, 3}, {8, 2}, {4, 3}, {2, 26});
        if (t >= 4 && t < 34) o->hitbox = (uint8_t)en_hitbox(54, 24);
        else o->hitbox = (uint8_t)en_hitbox(o->kd->hit_w, o->kd->hit_h);
        if (++o->timer == 60) { o->phase = 1; o->timer = 0; }
    } else {
        FRAME({5, 4}, {6, 4}, {7, 4}, {6, 4}, {5, 4});
        if (t == 10) o->right ^= 1;
        if (++o->timer == 20) { o->phase = 1; o->timer = 0; }
    }
    en_hold(o, f);
}

/* ---- the zombies -------------------------------------------------------- *
 * phase 0 waits in the ground, 1 its coffin comes up and opens, 2 it jumps out, 3 walks, 4 sparks and falls to pieces; 5 stands at a window of the
 * lift shaft. At three quarters of its size, its coffin too */
enum { ZB_WAIT, ZB_COFFIN, ZB_JUMP, ZB_WALK, ZB_END, ZB_WINDOW };
static int slab7(void) { for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) if (en_slot_kind(s) == T_SLAB) return s; return -1; }
/* does it stand? on the ground, or on the lift; it is put right */
static int zombie_floor(Obj *o)
{
    enum { FEET = 16 };
    const int y = px(o->y), x = px(o->x), s = slab7();
    if (o->vy < 0) return 0;
    if (s >= 0) {
        const int top = px(en_get_y(s)) - 8, d = x - px(en_get_x(s));
        if (d > -66 && d < 66 && y + FEET >= top - 2 && y + FEET <= top + 12) { o->y = (top - FEET) << 8; return 1; }
        return 0;
    }
    for (int d = -6; d <= 6; d += 12) if (en_solid(en_tile(o->stage, x + d, y + FEET))) {
        int g = y + FEET;
        while (g > 0 && en_solid(en_tile(o->stage, x + d, g - 1)) && y + FEET - g < 10) --g;
        o->y = (g - FEET) << 8;
        return 1;
    }
    return 0;
}
static void ai_zombie(Obj *o)
{
    const int t = o->timer, dx = dist_x(o);
    int f = 0;
    switch (o->phase) {
    case ZB_WAIT:
        o->hidden = 1; o->cls = 0; o->right = 0;
        if (!o->aux) { o->aux = 1; o->y = (floor7(o->stage, px(o->x), px(o->y) - 24) - 16) << 8; }
        if (dx > -100 && dx < 100 && dist_y(o) > -80 && dist_y(o) < 80 && !R(0xF9)) { o->phase = ZB_COFFIN; o->timer = 0; SOUND(0x35); }
        return;
    case ZB_COFFIN:
        if (t < 60) { f = 16 + t / 12; o->cls = 0; }
        else { t < 79 ? (void)0 : (void)(o->cls = (uint8_t)(0x10 | o->kd->contact)); const int u = t - 60; f = u < 5 ? 21 : u < 9 ? 22 : u < 12 ? 23 : u < 34 ? SH_OPEN : u < 38 ? 25 : u < 41 ? SH_OPEN : 26; }
        if (t < 60 && t % 12 == 0) for (int i = 0; i < 2; ++i) { const int s = en_spawn(o->stage, T_CLOD, px(o->x) + (i ? 10 : -10), px(o->y) + 12, 0); if (s >= 0) en_set_speed(s, i ? 0xC0 : -0xC0, -0x240); }
        if (t >= 79 && en_take_hits(o) == 2) return;
        if (++o->timer == 104) {                         /* out it comes; the empty coffin stays a while */
            en_spawn(o->stage, T_COFFIN, px(o->x), px(o->y), 0);
            en_face_player(o); o->phase = ZB_JUMP; o->timer = 0; o->vy = -0x2C0; o->vx = o->right ? 0xA0 : -0xA0;
        }
        break;
    case ZB_WINDOW:
        o->right = dx > 0;
        f = t < 95 ? 6 : 7;
        if (en_take_hits(o) == 2) return;
        if (++o->timer == 99) { o->phase = ZB_JUMP; o->timer = 0; o->vy = -0x240; o->vx = 0; }
        break;
    case ZB_JUMP:
        f = t < 3 ? 9 : 8;
        if (en_take_hits(o) == 2) return;
        if (t < 200) ++o->timer;
        o->x += o->vx; o->y += o->vy; o->vy += 0x30;
        if (o->vy > 0x600) o->vy = 0x600;
        if (t > 4 && zombie_floor(o)) { o->phase = ZB_WALK; o->timer = 0; o->vy = 0; en_face_player(o); }
        if (o->y > 236 << 8) { o->fate = 2; return; }
        break;
    case ZB_WALK: {
        static const uint8_t k[6] = {9, 18, 27, 36, 47, 56};
        if (en_take_hits(o) == 2) return;
        if (t < 14) { f = t < 3 ? 9 : t < 6 ? 6 : 7; ++o->timer; break; }
        while (f < 5 && (t - 14) % 56 >= k[f]) ++f;
        if (zombie_floor(o)) {
            o->vy = 0;
            o->x += o->right ? 0x120 : -0x120;
            const int edge = px(o->x) + (o->right ? 12 : -12);
            if (en_solid(en_tile(o->stage, edge, px(o->y))) || en_solid(en_tile(o->stage, edge, px(o->y) + 8))) { o->phase = ZB_END; o->timer = 0; break; }
        } else { o->vy += 0x40; if (o->vy > 0x600) o->vy = 0x600; o->y += o->vy; }
        if (o->y > 236 << 8) { o->fate = 2; return; }
        if (++o->timer >= 238) { o->timer = 14; if (++o->aux > 3) { o->phase = ZB_END; o->timer = 0; } }
        break;
    }
    default:
        if (t < 60) { f = t / 4 % 2 ? 11 : 12; if (en_take_hits(o) == 2) return; if (t % 20 == 0) SOUND(0x25); }
        else { f = t < 62 ? 13 : t < 64 ? 14 : 15; o->cls = 0; }
        if (++o->timer > 124) o->fate = 2;
    }
    en_hold(o, f);
}
static void ai_coffin(Obj *o)                            /* open; it shuts and sinks (ours) */
{
    const int t = o->timer++;
    o->cls = 0; o->right = 0;
    en_hold(o, t < 60 ? 0 : t < 66 ? 1 : t < 80 ? 2 : 7 - (t - 80) / 8);
    if (t > 118) o->fate = 2;
}
static void ai_clod(Obj *o)
{
    o->cls = 0; en_hold(o, 0);
    en_gravity4(o); en_move_free(o);
    if (++o->timer > 30) o->fate = 2;
}

/* ---- the suit of armour that throws its helmet's crest ------------------- *
 * phase 0 it hangs as a helmet till he is past, 1 falls, 2 legs, 3 throws, 4 jumps at him. */
static void ai_armour(Obj *o)
{
    static const int8_t feet[2] = {-8, 8};
    const int t = o->timer;
    int f = 0;
    if (!o->phase) {
        en_shield(o); en_take_hits(o);
        en_hold(o, 0);
        if (dist_x(o) > 10 && dist_x(o) < 90) { o->phase = 1; o->timer = 0; o->vy = 0; }
        return;
    }
    if (o->phase == 1) { en_shield(o); en_take_hits(o); } else { o->cls = (uint8_t)(0x10 | o->kd->contact); if (en_take_hits(o) == 2) return; }
    if (t < 250) ++o->timer;
    switch (o->phase) {
    case 1:
        f = t / 4 % 8;
        if (en_fall4(o, 12, -10, feet, 2) == 1) { o->phase = 2; o->timer = 0; en_face_player(o); }
        break;
    case 2:
        FRAME({8, 16}, {9, 3}, {10, 3}, {11, 3}, {12, 4}, {13, 13}, {12, 6}, {14, 5}, {15, 20});
        en_fall4(o, 13, -10, feet, 2);
        if (t == 72) { o->phase = 3; o->timer = 0; }
        break;
    case 3:
        if (!t) en_face_player(o);
        FRAME({15, 16}, {16, 2}, {17, 5}, {18, 3}, {19, 3}, {20, 9}, {21, 88}, {18, 30}, {15, 9});
        if (t == 29) { SOUND(0x25); const int s = fire(o, T_BLADE, -14, -8, 0, 0); if (s >= 0) W(O_AUX + s, o->slot); }
        en_fall4(o, 13, -10, feet, 2);
        if (t == 164) { o->phase = 4; o->timer = 0; o->vy = -0x480; en_face_player(o); o->vx = o->right ? 0x180 : -0x180; }
        break;
    default:
        f = t < 21 ? 12 : 14;
        en_walk4(o, 12, feet, 1);
        if (en_fall4(o, 13, -10, feet, 2) == 1 && t > 4) { o->phase = 3; o->timer = 0; o->vy = 0x100; }
    }
    en_hold(o, f);
}
/* out 123 px and back in 97 frames, in a flat curve */
static void ai_blade(Obj *o)
{
    if (!o->phase) { o->phase = 1; o->vx = px(o->x) & 255; o->vy = px(o->y); o->timer = 0; }
    const int t = ++o->timer, page = px(o->x) & ~255;
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, t % 8);
    int x = o->vx + (o->right ? 1 : -1) * (123 * sine(t, 194) >> 8);
    if (x < 0 || x > 255) o->hidden = 1;
    x = x < 0 ? 0 : x > 255 ? 255 : x;
    o->x = (page + x) << 8;
    o->y = o->vy * 256 - 12 * sine(t, 97);
    if (t >= 97) o->fate = 2;
}

/* ---- the bats: a lamp's ball under the ceiling, then --------------------- */
static void ai_batlamp(Obj *o)
{
    static const uint8_t wings[4] = {13, 12, 11, 12};
    const int t = o->timer, dx = dist_x(o), dy = dist_y(o);
    int f = 0;
    if (en_take_hits(o) == 2) return;
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); }
    switch (o->phase) {
    case 1:
        if (dx > -72 && dx < 72 && dy > 0) { o->phase = 2; o->timer = 0; }
        break;
    case 2:
        FRAME({1, 2}, {2, 3}, {3, 3}, {4, 5}, {5, 5}, {6, 4}, {7, 5}, {8, 7}, {9, 8}, {13, 3});
        if (t > 5) o->y += t < 27 ? 0x180 : 0x80;
        if (++o->timer == 45) { o->phase = 3; o->timer = 0; o->vx = o->vy = 0; SOUND(0x25); }
        break;
    case 3:
        f = wings[t / 5 % 4];
        o->vx += dx > 0 ? 8 : -8; o->vy += dy > 0 ? 6 : -6;
        if (o->vx > 0x100) o->vx = 0x100;
        if (o->vx < -0x100) o->vx = -0x100;
        if (o->vy > 0x90) o->vy = 0x90;
        if (o->vy < -0x90) o->vy = -0x90;
        en_move_free(o);
        if (++o->timer > 200) { o->phase = 4; o->timer = 0; }
        break;
    case 4:                                              /* up again */
        f = wings[t / 4 % 4];
        o->timer = (t + 1) & 127;
        o->y -= 0x180;
        if (px(o->y) <= o->aux || en_solid(en_tile(o->stage, px(o->x), px(o->y) - 12))) { o->phase = 5; o->timer = 0; }
        break;
    default:
        if (++o->timer > 131) { o->phase = 1; o->timer = 0; }
    }
    en_hold(o, f);
}

/* ---- the lancer on his wheel; the wolf ----------------------------------- */
static void ai_lancer(Obj *o)
{
    static const uint8_t ride[4] = {1, 3, 1, 2};
    static const int8_t feet[2] = {-6, 6};
    if (!o->phase) { o->phase = 1; o->timer = 0; o->vx = 0; o->vy = 0x100; o->right = dist_x(o) > 0; }
    if (en_take_hits(o) == 2) return;
    const int t = o->timer, dx = dist_x(o), dy = dist_y(o);
    int f = ride[t / 3 % 4], v = 0x100;
    o->timer = (t + 1) % 240;
    if (o->phase == 1 && dy > -32 && dy < 32 && (o->right ? dx > 0 && dx < 120 : dx < 0 && dx > -120)) { o->phase = 2; o->timer = 0; }
    else if (o->phase == 2) {                            /* he has seen him */
        FRAME({4, 3}, {6, 2}, {7, 13});
        v = 0;
        if (t >= 18) { o->phase = 3; o->timer = 0; SOUND(0x25); }
    } else if (o->phase == 3) { v = 0x180 + 4 * t; if (v > 0x280) v = 0x280; if (t > 70) { o->phase = 1; o->timer = 0; } }
    else if (o->phase == 4) { f = t > 3 && t < 8 ? 0 : 5; v = 0; if (t == 6) o->right ^= 1; if (t > 12) { o->phase = 1; o->timer = 0; } }
    if (v) {
        const int x = px(o->x) + (o->right ? 13 : -13), y = px(o->y);
        if (en_solid(en_tile(o->stage, x, y)) || en_solid(en_tile(o->stage, x, y + 12)) || (!en_solid(en_tile(o->stage, x, y + 24)) && !en_solid(en_tile(o->stage, x, y + 40))) || (x & 255) < 4 || (x & 255) > 251) { o->phase = 4; o->timer = 0; }
        else o->x += o->right ? v : -v;
    }
    en_fall4(o, 20, -16, feet, 2);
    en_hold(o, f);
}
static void ai_wolf(Obj *o)
{
    static const int8_t feet[2] = {-10, 10};
    const int t = o->timer;
    int f = 1;
    if (!o->phase) {                                     /* it comes with a leap from the left, behind him */
        o->hidden = 1; o->cls = 0;
        if (o->timer == 0) { o->y = (floor7(o->stage, px(o->x), px(o->y)) - 10) << 8; o->timer = 1; }
        if (dist_x(o) < -40 || R(0xF9) || R(0x46F) != px(o->x) >> 8) return;
        o->x = (px(o->x) & ~255) << 8; o->x += 10 << 8; o->y -= 40 << 8;
        o->hidden = 0; o->phase = 2; o->timer = 0; o->right = 1; o->vx = 0x1E0; o->vy = -0x300; SOUND(0x25);
    }
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    if (en_take_hits(o) == 2) return;
    if (t < 250) ++o->timer;
    if (o->phase == 1) {
        FRAME({2, 8}, {1, 8}, {0, 8}, {3, 8}, {4, 8}, {5, 8}, {1, 8});
        if (t < 8) en_face_player(o);
        if (en_fall4(o, 10, -8, feet, 2) != 1 && o->vy > 0x200) f = 8;
        if (t >= 52) { o->phase = 2; o->timer = 0; en_face_player(o); o->vx = o->right ? 0x1E0 : -0x1E0; o->vy = (px(o->x) >> 4 & 1) ? -0x700 : -0x5C0; SOUND(0x25); }
    } else {
        f = t < 6 ? 6 : t < 14 ? 7 : o->vy > 0x380 ? 7 : 8;
        en_walk4(o, 16, feet, 1);
        if (en_fall4(o, 10, -8, feet, 2) == 1 && t > 4) { o->phase = 1; o->timer = 0; o->vy = 0x100; }
    }
    en_hold(o, f);
}

/* ---- the dark hall -------------------------------------------------------- *
 * The candles are out and nothing but outlines is to be seen. In MM7 only fire lights them; here any shot does, for 600 frames. */
static void ai_candle(Obj *o)
{
    static const uint8_t k[4] = {0, 1, 2, 3};
    uint8_t *m = en_stage_ram();
    o->cls = 0x10;
    if (en_take_hits(o)) { o->fate = 0; o->flash = 0; m[SH_LIT] = 150; o->phase = 1; o->timer = 0; SOUND(0x3B); }
    o->hp = 9;
    if (!m[SH_LIT]) o->phase = 0;
    o->timer = (o->timer + 1) & 63;
    en_hold(o, !o->phase ? 4 : m[SH_LIT] < 20 ? 5 : k[o->timer / 6 % 4]);
}
int mm6_en7x_dark(int k, int page)                       /* the colours' steps down on that page */
{
    if (!mm6_en7x_ready(k) || idx(k) != 7 || page < SH_DARK || page >= SH_SHAFT) return 0;
    const int lit = en_stage_ram()[SH_LIT];
    return lit > 4 ? 0 : lit ? 1 : 2;
}

/* ---- the pumpkin ---------------------------------------------------------- *
 * At three fifths of its size (MM6 has 64 sprites). It hops at him twice, sits down, opens, spits ten seeds as it floats up and down, sits open for a while
 * and shuts. Only open can it be hurt. Where it dies the way on is decided: over the left of the floor that breaks (down), else the wall to the right */
enum { PK_WAIT, PK_HOP, PK_SIT, PK_OPEN, PK_SPIT, PK_REST, PK_SHUT };
enum { PK_FLOOR = SH_FLOOR - 22 };
static int gate7(int k) { return mm6x_group_on(k, M7_SW_OUT) || mm6x_group_on(k, M7_SW_HOLE); }
static void ai_pumpkin(Obj *o)
{
    const int t = o->timer, x = px(o->x) & 255;
    int f = 0, next = -1;
    if (o->phase == PK_WAIT) {
        if (gate7(o->stage)) { o->fate = 2; return; }
        o->y = PK_FLOOR << 8; o->right = 0;
        if (R(0x56) || R(0x57) != SH_PUMPKIN || !still7()) { o->timer = 0; en_hold(o, 0); en_shield(o); return; }
        if (++o->timer < 40) { en_hold(o, t < 20 ? 0 : 1); en_shield(o); return; }
        o->phase = PK_HOP; o->timer = 0; o->aux = 0; o->vx = dist_x(o) > 0 ? 0x80 : -0x80;
        return;
    }
    const int open = o->phase >= PK_OPEN && o->phase <= PK_REST;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    if (!open) en_shield(o);
    if (en_take_hits(o) == 2) {
        const int left = x < 88;
        SOUND(0x35);
        mm6_crossover_switch_group(o->stage, left ? M7_SW_HOLE : M7_SW_OUT);
        o->fate = 3;
        return;
    }
    ++o->timer;
    switch (o->phase) {
    case PK_HOP: {
        const int n = 100;
        if (!t) { const int d = dist_x(o); if (d > 24) o->vx = 0x80; else if (d < -24) o->vx = -0x80; }
        if ((o->vx > 0 ? x < 212 : x > 44)) o->x += o->vx;
        o->y = (PK_FLOOR << 8) - 42 * sine(t, 2 * n);
        if (t >= n) { o->y = PK_FLOOR << 8; o->timer = 0; SOUND(0x35); if (++o->aux == 2) { o->aux = 0; next = PK_SIT; } }
        break;
    }
    case PK_SIT:  if (t >= 32) next = PK_OPEN; f = t > 12 && t < 20 ? 1 : 0; break;
    case PK_OPEN: FRAME({3, 6}, {4, 6}, {5, 7}, {6, 200}); if (t >= 60) next = PK_SPIT; break;
    case PK_SPIT: {
        f = 7 + t / 7 % 5;
        o->y = (PK_FLOOR << 8) - 22 * (t < 180 ? sine(t, 360) : 0);
        const int u = t - 24, n = u / 16;
        if (u >= 0 && n < 10 && u % 16 == 0) {
            static const int16_t v[10][2] = {{0x200, -0x500}, {0x200, -0x540}, {-0x100, -0x400}, {-0x300, -0x300}, {0x200, -0x500}, {0x180, -0x600}, {-0x300, -0x300}, {-0x200, -0x580}, {0x100, -0x440}, {-0x180, -0x480}};
            const int s = en_spawn(o->stage, T_SEED, px(o->x), px(o->y) - 8, 0);
            if (s >= 0) en_set_speed(s, v[n][0], v[n][1]);
            SOUND(0x25);
        }
        if (t >= 190) next = PK_REST;
        break;
    }
    case PK_REST: f = 6; o->y = PK_FLOOR << 8; if (t >= 86) next = PK_SHUT; break;
    default:      FRAME({5, 14}, {4, 14}, {3, 14}, {0, 200}); if (t >= 76) next = PK_HOP;
    }
    o->hitbox = (uint8_t)en_hitbox(open ? 36 : 44, open ? 60 : 44);
    en_hold(o, f);
    if (next >= 0) { o->phase = next; o->timer = 0; }
}
static void ai_seed(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, 0);
    en_gravity4(o); en_move_free(o);
    if (o->y > (SH_FLOOR - 4) << 8 || (px(o->x) & 255) < 18 || (px(o->x) & 255) > 238) o->fate = 5;
}

/* ---- the lift ------------------------------------------------------------- *
 * It waits until he has stood on it for 40 frames, then rises $F0 a frame, from room to room; MM7 scrolls instead. In the rooms with windows it stops until so many
 * zombies are gone, beaten or fallen off, no matter. Its picture: lift_draw.
 * phase 0 waits, 1 rises, 2 stands at a stop, 3 at the end */
static const struct { uint8_t page, zombies; } k_stop[2] = {{SH_SHAFT + 1, 8}, {SH_SHAFT + 2, 10}};
static int slab_end(int k)                               /* the ledge of the last room */
{
    const int x = (SH_SHAFT + 3) * 256 + 236;
    int y = 72;
    while (y < 232 && !(en_solid(en_tile(k, x, y)) && !en_solid(en_tile(k, x, y - 8)))) y += 8;
    return y & ~7;
}
static void ai_slab(Obj *o)
{
    uint8_t *m = en_stage_ram();
    const int32_t x0 = o->x, y0 = o->y;
    const int page = px(o->x) >> 8, ride = en_rider(o), top = px(o->y) - 8;
    o->hitbox = (uint8_t)en_hitbox(254, 16);
    o->right = 0; o->hidden = 1;
    o->timer = (o->timer + 1) & 127;
    m[SH_RIDE] = 0;
    if (!o->phase) { o->timer = ride ? o->aux + 1 : 0; o->aux = o->timer; if (o->aux == 40) { o->phase = 1; o->aux = 0; SOUND(0x25); } }
    else if (o->phase == 1) {
        const int stop = page == k_stop[0].page || page == k_stop[1].page, at = page == SH_SHAFT + 3 ? slab_end(o->stage) : SH_STOP;
        m[SH_RIDE] = (uint8_t)(ride || (abs(dist_x(o)) < 72 && dist_y(o) < 0));
        if ((page == SH_SHAFT + 3 || (stop && !o->aux)) && top <= at) { o->y = (at + 8) << 8; o->phase = page == SH_SHAFT + 3 ? 3 : 2; o->aux = 1; m[SH_WAVE] = 0; m[SH_CLOCK] = 0; }
        else if (top > 14 || ride) o->y -= 0xF0;
    } else if (o->phase == 2) {
        const int i = page == k_stop[1].page, n = en_count(o->stage, T_ZOMBIE);
        if (!n) ++m[SH_CLOCK]; else m[SH_CLOCK] = 0;
        if (m[SH_WAVE] < k_stop[i].zombies) {            /* two at a time */
            if (m[SH_CLOCK] >= 24) {
                static const uint8_t at[4][2] = {{64, 192}, {192, 128}, {64, 128}, {64, 192}};
                const int w = m[SH_WAVE] / 2 % 4;
                for (int j = 0; j < 2; ++j) {
                    const int s = en_spawn(o->stage, T_ZOMBIE, page * 256 + (i ? at[w][j] : at[0][j]), 98, 0);
                    if (s >= 0) W(O_PHASE + s, ZB_WINDOW);
                }
                m[SH_WAVE] += 2; m[SH_CLOCK] = 0;
            }
        } else if (m[SH_CLOCK] >= 60) { o->phase = 1; o->timer = 0; SOUND(0x25); }
    }
    en_hold(o, 0);
    en_oneway(o);
    if (o->y != y0) en_carry(o, ride, x0, y0);
}
int mm6_en7x_lift_up(void)                               /* it bears him out of the room: mm6_gimmicks9x.h, on_up9 */
{
    const int k = mm6_crossover_current(), p = R(O_XPAGE);
    return mm6_en7x_ready(k) && idx(k) == 7 && p >= SH_SHAFT && p < SH_SHAFT + 3 && en_stage_ram()[SH_RIDE];
}

/* ---- Shade Man ------------------------------------------------------------ *
 * As measured, over and over: he rises to the ceiling, glides over to the other side, hangs there for a moment and swoops down at the player: whom he
 * gets he takes up with him and bites, then lets him fall. After three swoops he comes down, and
 *   his eyes send two rays, in waves, that turn the player to stone for 110 frames;
 *   he fires his Noise Crush from the ground and from the air. It comes back from the wall; when it gets to him he glows and fires one twice as big.
 * At three quarters of his size. */
enum { SD_RISE, SD_GLIDE, SD_HANG, SD_SWOOP, SD_LIFT, SD_DOWN, SD_STARE, SD_NOISE, SD_LEAP, SD_WAIT, SD_CHARGE };
enum { SD_TOP = 64, SD_STAND = 176 };
static int wings7(int t) { static const uint8_t k[6][2] = {{11, 5}, {12, 4}, {13, 4}, {14, 5}, {13, 6}, {12, 6}}; return frame_at(k, 6, t % 30); }
static void ai_shade(Obj *o)
{
    if (en_boss_hits(o) == 2) return;
    uint8_t *m = en_stage_ram();
    const int t = o->timer, page = px(o->x) & ~255, x = px(o->x) & 255, dx = dist_x(o), dy = dist_y(o);
    int f = 0, next = -1;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    switch (o->phase) {                                  /* aux: swoops; bit 4: the noise came back to him, bit 5: he has fired from the air */
    case SD_RISE:
        f = wings7(t);
        o->y -= 0x100;
        if (o->y <= SD_TOP << 8) { o->y = SD_TOP << 8; next = SD_GLIDE; o->vx = x > 128 ? -1 : 1; }
        break;
    case SD_GLIDE:
        f = wings7(t);
        o->right = o->vx > 0;
        if (o->vx > 0 ? x < 212 : x > 44) { o->x += o->vx > 0 ? 0x15A : -0x15A; if (t >= 239) o->timer = 180; break; }
        if ((o->aux & 15) >= 3) { o->aux = 0; next = SD_DOWN; } else next = SD_HANG;
        en_face_player(o);
        break;
    case SD_HANG:
        f = 24;
        if (t == 14) { en_face_player(o); next = SD_SWOOP; o->vx = o->right ? 0x360 : -0x360; o->vy = 0x700; ++o->aux; SOUND(0x25); }
        break;
    case SD_SWOOP:
        f = 25 + t / 3 % 2;
        if (o->vx > 0 ? x < 218 : x > 38) o->x += o->vx;
        o->y += o->vy;
        if (o->vy > 0x100) o->vy -= 0x30;
        if (o->y > SD_STAND << 8) o->y = SD_STAND << 8;
        o->cls = 0x10;                                   /* he does not hurt him, he takes him */
        if (dx > -18 && dx < 18 && dy > -26 && dy < 30 && R(0x94) != 6 && !(R(0xA2) & 0x3F) && !m[SH_STONE]) { next = SD_LIFT; SOUND(0x3B); }
        else if (t >= 28) { f = 27; next = SD_RISE; }
        break;
    case SD_LIFT: {
        static const uint8_t k[6][2] = {{15, 5}, {16, 4}, {17, 4}, {18, 5}, {17, 6}, {16, 6}};
        f = frame_at(k, 6, t % 30);
        o->cls = 0x10;
        if (o->y > SD_TOP << 8) o->y -= 0x100;
        const int alive = R(O_HP) && !(R(O_HP) & 0x80);
        if (alive) mm6_player7_hold(px(o->x) + (o->right ? 8 : -8), px(o->y) + 20, !o->right);
        if (t % 30 == 29 && R(O_HP) > 1 && alive) { W(O_HP, R(O_HP) - 1); SOUND(0x35); }
        if (t < 150 || !alive) { if (t > 200) next = SD_RISE; break; }
        mm6_player7_fling(0, 0x100);
        next = SD_RISE;
        break;
    }
    case SD_DOWN:
        f = wings7(t);
        o->y += 0x200;
        if (o->y >= SD_STAND << 8) { o->y = SD_STAND << 8; next = SD_STARE; SOUND(0x35); }
        break;
    case SD_STARE: {
        FRAME({0, 65}, {19, 5}, {28, 17}, {29, 60}, {19, 14}, {28, 17}, {29, 42}, {19, 5});
        if (f == 29) f = 28 + (t / 2 & 1);
        const int u = t < 140 ? t - 90 : t - 180;
        if (u >= 0 && u < 24 && u % 8 == 0) {
            const int s = fire(o, T_STONE, -12, 0, 0, 0);
            if (s >= 0) W(O_AUX + s, u / 8 + (t < 140 ? 0 : 4));
            if (!u) SOUND(0x3B);
        }
        if (t == 224) next = SD_NOISE;
        break;
    }
    case SD_NOISE:
    case SD_CHARGE:
        if (o->phase == SD_NOISE) FRAME({0, 33}, {9, 4}, {10, 2}, {9, 8}, {0, 58}); else { FRAME({30, 29}, {9, 8}, {10, 5}, {9, 8}, {0, 200}); if (f == 30 && t & 2) f = 9; }
        if (t == 37) { SOUND(0x25); fire(o, o->phase == SD_NOISE ? T_NOISE : T_CRUSH, -22, -4, o->phase == SD_NOISE ? -0x180 : -0x300, 0); }
        if (o->phase == SD_NOISE ? t == 104 : t == 70) next = o->phase == SD_NOISE ? SD_LEAP : SD_WAIT;
        break;
    case SD_LEAP:
        FRAME({19, 6}, {20, 5}, {21, 4}, {22, 2}, {23, 9}, {22, 11}, {21, 7}, {19, 5}, {0, 10});
        o->y = (SD_STAND << 8) - 7 * (t < 48 ? sine(t, 96) : 0);
        if (t == 17) { SOUND(0x25); fire(o, T_NOISE, -22, -10, -0x180, 0); }
        if (t == 56) next = SD_WAIT;
        break;
    default:                                             /* until the noise is back, or gone */
        if (t > 200) o->timer = 190;
        if (o->aux & 16) { o->aux &= ~16; next = SD_CHARGE; }
        else if (t > 30 && !en_count(o->stage, T_NOISE)) next = SD_RISE;
    }
    en_hold(o, f);
    if (next == SD_RISE || next == SD_STARE) o->aux &= 15;
    if (next >= 0) { o->phase = next; o->timer = 0; } else if (o->timer == t) o->timer = t + 1;
    (void)page;
}
/* what his eyes send. aux: which of three, the biggest first; 4: the second time, the wave the other way up. vy: where it began */
static void ai_stone(Obj *o)
{
    const int t = o->timer, i = o->aux & 3;
    if (en_slot_kind(FIRST_SLOT) != T_SHADE) { o->fate = 5; return; }
    if (!o->phase) { o->phase = 1; o->vy = px(o->y); }
    o->cls = 0;
    en_hold(o, t < 6 ? 0 : t < 14 ? 1 : 2 + 4 * i + (t / 3 & 3));
    if (t < 250) ++o->timer;
    if (t < 14) return;
    o->x += o->right ? 0x180 : -0x180;
    o->y = o->vy * 256 + (o->aux & 4 ? -12 : 12) * sine((t - 14) % 88, 88);
    const int x = px(o->x) & 255, dx = dist_x(o), dy = dist_y(o);
    if (x < 20 || x > 236) { o->fate = 2; return; }
    if (dx > -12 && dx < 12 && dy > -16 && dy < 16 && !en_stage_ram()[SH_STONE] && !R(0xA2) && R(0x94) != 6 && en_player_placed()) {
        const int s = en_spawn(o->stage, T_STATUE, px(o->x), px(o->y), 0);
        if (s >= 0) { en_stage_ram()[SH_STONE] = 110; for (int j = 0; j < 6; ++j) en_stage_ram()[SH_PAL + j] = R(0x371 + j + (j > 2)); }
        SOUND(0x3B);
    }
}
/* Mega Man in stone, grey, no input. It ends with the time, when something hurts him, and with either of the two */
static void ai_statue(Obj *o)
{
    static const uint8_t grey[6] = {0x0F, 0x00, 0x10, 0x0F, 0x10, 0x00};
    uint8_t *m = en_stage_ram();
    o->cls = 0; o->hidden = 1;
    o->x = en_get_x(0); o->y = en_get_y(0);
    const int alive = R(O_TYPE) && R(O_HP) && !(R(O_HP) & 0x80), last = !alive || m[SH_STONE] <= 1 || R(0xA2) || en_slot_kind(FIRST_SLOT) != T_SHADE;
    if (!last) mm6_coop_mute();
    W(0x42, 0); W(0x43, 0); W(0x9A, 0);
    for (int j = 0; j < 6; ++j) W(0x371 + j + (j > 2), last ? m[SH_PAL + j] : grey[j]);
    W(0x46, 1);
    if (last) { m[SH_STONE] = 0; o->fate = 2; SOUND(0x35); return; }
    W(0x40, 0); W(0x41, 0); W(0x99, 0); W(0x9E, 0);
    --m[SH_STONE];
}
/* Noise Crush: rings; the wall sends them back, and he catches them */
static void ai_noise(Obj *o)
{
    const int big = o->kd->type == T_CRUSH, x = px(o->x) & 255;
    if (en_slot_kind(FIRST_SLOT) != T_SHADE) { o->fate = 5; return; }
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer / 4 % 3);
    o->timer = (o->timer + 1) % 240;
    o->x += o->vx;
    if (x > 24 && x < 232) return;
    if (big || o->phase) {
        if (!big && x > 8 && x < 248) return;
        o->fate = 2;
        return;
    }
    if (o->vx < 0 ? x > 24 : x < 232) return;
    o->phase = 1; o->vx = -o->vx; o->right ^= 1; SOUND(0x35);
}
static void noise_back(int k)                            /* one has come back to him */
{
    if (en_slot_kind(FIRST_SLOT) != T_SHADE || en_slot_kind(FIRST_SLOT) < 0) return;
    for (int s = FIRST_SLOT + 1; s <= LAST_SLOT; ++s) {
        if (en_slot_kind(s) != T_NOISE || !R(O_PHASE + s) || R(O_PHASE + FIRST_SLOT) != SD_WAIT) continue;
        if (abs(px(en_get_x(s)) - px(en_get_x(FIRST_SLOT))) > 14) continue;
        W(O_PHASE + s, 0); W(O_TYPE + s, 0); W(0x3FC + s, 0xFF);
        W(O_AUX + FIRST_SLOT, R(O_AUX + FIRST_SLOT) | 16);
        return;
    }
    (void)k;
}

/* once a frame: shutters, candles, the lift */
static void lift_draw(int k)
{
    const int s = MM6X_X9_MM7 + idx(k), page = R(0x57), o = slab7();
    if (page < SH_SHAFT || page > SH_SHAFT + 3 || R(0x56) || !still7()) return;
    mm6x7_page_tiles(s, page);
    if (o < 0 || !mm6x9_bt_begin(s, page * 256 + 1)) return;   /* (nor may the next room's tiles be taken: it rolls in with these) */
    const int top = px(en_get_y(o)) - 8, f = R(O_PHASE + o) == 1 ? 1 + R(O_TIMER + o) / 3 % 2 : 0;
    for (int row = (top >> 4) - 2; row <= (top >> 4) + 3; ++row) {
        if (row < 0 || row > 14) continue;
        for (int c = 4; c < 12; ++c) {
            uint8_t v[256], t[4], own;
            int any = 0;
            for (int j = 0; j < 256; ++j) { const int y = row * 16 + (j >> 4) - top; any |= v[j] = y < 0 || y > 31 ? 0 : s_lift7[f][y][(c - 4) * 16 + (j & 15)]; }
            if (mm6x9_cell(s, page, c, row, t, &own) < 0) continue;
            if (any) { mm6x9_bt_cell(v, t); own = 0; }
            en_put_cell(page * 256 + c * 16, row * 16, t, own);
        }
    }
    mm6x9_bt_end("the lift");
}
static void shade_tick(int k)
{
    uint8_t *m = en_stage_ram();
    const int page = R(0x46F), x = R(0x486), y = R(0x4CB), on = mm6x_group_on(k, M7_SW_IN);
    const int gate = page == SH_PUMPKIN || page == SH_PUMPKIN - 1 ? SH_PUMPKIN : page == SH_SHAFT || page == SH_SHAFT - 1 ? SH_SHAFT : 0;
    if (gate) {
        const int in = page == gate - 1 || (x < 30 && !m[SH_IN]);
        if (page < gate) m[SH_IN] = 0; else if (!in) m[SH_IN] = 1;
        if (in && !on) mm6_crossover_switch_group(k, M7_SW_IN);
        if (!in && on) { SOUND(0x35); mm6_crossover_unswitch_group(k, M7_SW_IN); }
    }
    if (page < SH_PUMPKIN) {
        if (mm6x_group_on(k, M7_SW_OUT)) mm6_crossover_unswitch_group(k, M7_SW_OUT);
        if (mm6x_group_on(k, M7_SW_HOLE)) mm6_crossover_unswitch_group(k, M7_SW_HOLE);
    }
    if (page < SH_DARK || page >= SH_SHAFT) m[SH_LIT] = 0; else if (m[SH_LIT] && R(0xF3) % 4 == 0) --m[SH_LIT];
    if (page >= SH_SHAFT && page <= SH_SHAFT + 3 && still7() && !R(0x56) && R(0x57) == page && !R(0x4B4) && slab7() < 0) {
        if (page == SH_SHAFT) en_spawn(k, T_SLAB, page * 256 + 128, 198, 0);
        else { const int s = en_spawn(k, T_SLAB, page * 256 + 128, y > 190 ? y + 20 > 239 ? 239 : y + 20 : 200, 0); if (s >= 0) W(O_PHASE + s, 1); }
    }
    lift_draw(k);
    if (R(0x57) == SH_SHAFT + 4 && !cyc_mod_isolated() && R(0x56) < 8) mm6x7_page_tiles(MM6X_X9_MM7 + idx(k), SH_SHAFT + 4);   /* (the lift's tiles go) */
    if (page >= SH_SHAFT + 8) noise_back(k);
}
#undef FRAME
