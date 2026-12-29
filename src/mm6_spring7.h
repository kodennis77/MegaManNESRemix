/* [MM7] Spring Man's stage (mm6_enemies7x.c includes it): what lives and moves there. Measured in the running original. */
/* The pads he bounces on, the red boxes: where and which. MM7's list has most of the pads at x 13-14 of the big room; ours goes up its right side alone,
 * so page 20's second, page 22's second are ours (they stand for those of the room beside) and the box over page 20 is left out. */
static const struct { uint8_t page, x, y; } k_pad[] = {
    {19, 151, 87}, {20, 72, 87}, {20, 176, 44}, {21, 120, 184}, {22, 136, 224}, {22, 56, 169}, {22, 40, 108},
};
static const struct { uint8_t page, x, y, how; } k_box[] = {{17, 159, 16, 1}, {18, 64, 176, 1}, {19, 207, 16, 1}, {22, 16, 48, 0}};   /* how: 1 with a head in it */
static int springs_build(int s)
{
    for (unsigned i = 0; i < sizeof k_pad / sizeof k_pad[0]; ++i) if (!place(s, T_PAD, 0, k_pad[i].page, k_pad[i].x, k_pad[i].y)) return 0;
    for (unsigned i = 0; i < sizeof k_box / sizeof k_box[0]; ++i) if (!place(s, T_BOX, 0, k_box[i].page, k_box[i].x, k_box[i].y)) return 0;
    return 1;
}
/* Two frames after he lands it throws him up, as the springs of the floor do */
static void ai_pad(Obj *o)
{
    static const uint8_t k[][2] = {{0, 1}, {1, 3}, {2, 2}, {0, 1}, {3, 1}, {5, 2}, {4, 2}, {3, 2}, {0, 2}, {1, 3}, {2, 4}, {1, 3}, {0, 4}, {3, 5}, {0, 4}, {1, 6}};
    int f = 0;
    if (en_oneway(o)) { if (!o->phase) { o->phase = 1; o->timer = 0; } if (++o->aux == 2) { o->phase = 1; o->timer = 0; mm6_player7_throw(); SOUND(0x25); } }
    else o->aux = 0;
    if (o->phase) {
        int t = o->timer, i = 0;
        while (i < 16 && t >= k[i][1]) t -= k[i++][1];
        if (i < 16) { f = k[i][0]; ++o->timer; } else o->phase = 0;
    }
    en_hold(o, f);
}
/* A box to stand on. Its arrow points past him: up when he is beside it, to a side when he is over or under it. After it has turned a head on a spring
 * jumps out that way, once. phase: 0 not yet, 1 up, 2 to a side; vx: 1 the head is still in it */
static void ai_box(Obj *o)
{
    const int dx = dist_x(o), dy = dist_y(o), ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, to = ay > ax ? 2 : 1;
    en_oneway(o);
    if (!o->phase) { o->phase = to; o->right = dx < 0; o->timer = 12; o->vx = 1; for (unsigned i = 0; i < sizeof k_box / sizeof k_box[0]; ++i) if (px(o->x) == k_box[i].page * 256 + k_box[i].x) o->aux = k_box[i].how; }
    if (to != o->phase && ax < 128 && ay < 96 && !(o->timer > 57 && o->timer < 158)) { o->phase = to; o->timer = 0; o->right = dx < 0; o->vx = 1; }
    const int t = o->timer, side = o->phase == 2;
    en_hold(o, t < 6 ? 4 : !o->aux || !o->vx || t < 12 || t > 57 ? (side ? 2 : 0) + (t / 32 & 1) : (side ? 8 : 5) + t / 4 % 3);
    if (t < 200) ++o->timer;
    if (t != 57 || !o->aux || !o->vx) return;
    o->vx = 0;
    const int s = en_spawn(o->stage, T_HEAD, px(o->x), px(o->y), o->right);
    if (s >= 0) W(O_AUX + s, side);
    SOUND(0x25);
}
static void ai_head(Obj *o)
{
    static const uint8_t k[22][2] = {{0, 4}, {1, 2}, {2, 2}, {3, 2}, {4, 4}, {5, 6}, {4, 8}, {7, 6}, {4, 2}, {5, 6}, {6, 4}, {5, 3}, {6, 2}, {5, 3}, {6, 2}, {5, 3}, {6, 4}, {4, 6}, {3, 8},
                                    {2, 8}, {1, 2}, {0, 4}};
    static const uint8_t far[8] = {0, 0, 16, 32, 50, 64, 64, 32};
    int t = o->timer++, i = 0;
    while (i < 22 && t >= k[i][1]) t -= k[i++][1];
    o->cls = 0;
    if (i == 22) { o->fate = 2; return; }
    const int f = k[i][0], dx = dist_x(o) * (o->right ? 1 : -1), dy = -dist_y(o), out = o->aux ? dx : dy, off = o->aux ? dist_y(o) : dist_x(o);   /* (how far out, how far beside) */
    o->up = !o->aux;                                     /* (the pictures hang down) */
    en_hold(o, f + (o->aux ? 0 : 8));
    if (far[f] > 16 && out > 14 && out < far[f] + 8 && off > -20 && off < 20) { o->cls = (uint8_t)(0xD0 | o->kd->contact); o->hitbox = (uint8_t)en_hitbox(o->aux ? 120 : 24, o->aux ? 24 : 120); }
}
/* On its spring to him, 1.5 px a frame, at a wall back; it rests 31 frames between two jumps of 50 or 128 px */
static void ai_eyes(Obj *o)
{
    static const uint8_t rest[8] = {2, 6, 7, 7, 1, 0, 2, 3}, fly[7] = {3, 2, 4, 5, 4, 2, 3};
    static const int8_t feet[2] = {-7, 7};
    if (en_take_hits(o) == 2) return;
    if (!o->phase) {
        en_hold(o, rest[o->timer / 4]);
        o->vx = 0;
        if (!en_solid(en_tile(o->stage, px(o->x), px(o->y) + 20))) { if (en_fall4(o, 18, -18, feet, 2) != 1) { o->timer = 0; return; } }
        if (++o->timer < 31) return;
        o->phase = 1; o->timer = 0; en_face_player(o);
        o->vy = mm6_tanks_random() & 3 ? -0x540 : -0x800;
        return;
    }
    const int t = o->timer++;
    en_hold(o, fly[t / 6 > 6 ? 6 : t / 6]);
    o->vx = o->right ? 0x180 : -0x180;
    if (en_walk4(o, 10, feet, 1)) o->right ^= 1;
    if (en_fall4(o, 18, -18, feet, 2) == 1 && t > 4) { o->phase = 0; o->timer = 0; o->vy = 0; }
    if (t > 200) o->timer = 200;
}
/* It rests 128 frames, blinks for 27 and tosses three balls, 18 frames apart, each a little less far. They fall through everything. */
static void ai_gun(Obj *o)
{
    static const int16_t v[3][2] = {{-0x280, -0x700}, {-0x200, -0x640}, {-0x180, -0x610}};
    if (en_take_hits(o) == 2) return;
    if (!o->phase) { o->phase = 1; o->timer = 110; }
    const int t = o->timer, k = t - 155;
    if (t < 128) en_face_player(o);
    en_hold(o, t < 128 ? 0 : k < 0 ? 3 + (t / 3 & 1) + (t / 12 & 1) : k % 18 < 8 ? 1 + (k / 2 & 1) : 0);
    if (k >= 0 && k % 18 == 1) { SOUND(0x25); fire(o, T_BASEBALL, -16, -11, v[k / 18][0], v[k / 18][1]); }
    o->timer = k == 53 ? 0 : t + 1;
}
static void ai_baseball(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, 0);
    o->x += o->vx; o->y += o->vy; o->vy += 0x49;
    if (o->y > 236 << 8) o->fate = 2;
}
/* A spring that walks end over end, 32 px in 64 frames, on the floor or on the ceiling, one step of 32 px down as well (80 frames). Where there is no
 * more floor, or a wall, it looks over the edge (134 frames) and turns. aux: 1 to the right, vx, vy: where its foot stands, phase: 1 walks, 2 steps down, 3 looks */
static void ai_worm(Obj *o)
{
    static const struct { uint8_t f, t, x; } walk[] = {{0, 4, 2}, {1, 4, 7}, {2, 4, 14}, {3, 4, 16}, {4, 2, 16}, {5, 2, 16}, {6, 4, 16}, {5, 2, 16}, {4, 2, 16}, {3, 4, 16}, {7, 5, 18}, {8, 4, 25}, {9, 3, 30},
                                               {10, 4, 32}, {11, 4, 32}, {12, 4, 32}, {11, 4, 32}, {10, 4, 32}},
        look[] = {{13, 6, 2}, {14, 8, 7}, {15, 8, 7}, {14, 8, 7}, {16, 6, 7}, {17, 4, 7}, {18, 2, 7}, {17, 2, 7}, {14, 2, 7}, {16, 2, 7}, {17, 4, 7}, {18, 2, 7}, {17, 2, 7}, {14, 32, 7}, {19, 4, 7}, {20, 16, 7}, {21, 6, 2}, {22, 20, 0}};
    static const struct { uint8_t f, t, x, y; } step[] = {{13, 4, 2, 0}, {14, 4, 7, 0}, {23, 4, 14, 0}, {24, 4, 16, 0}, {25, 4, 27, 6}, {26, 3, 32, 16}, {27, 3, 32, 16}, {28, 3, 32, 16}, {29, 3, 32, 16}, {30, 3, 32, 16}, {31, 3, 32, 16},
        {32, 3, 32, 16}, {33, 3, 32, 23}, {34, 3, 32, 27}, {35, 3, 32, 32}, {36, 3, 32, 35}, {35, 3, 32, 32}, {34, 3, 32, 27}, {33, 3, 32, 23}, {37, 3, 32, 27}, {38, 3, 32, 32}, {39, 3, 32, 35}, {36, 3, 32, 36}, {36, 3, 32, 35}, {35, 3, 32, 32}};
    if (en_take_hits(o) == 2) return;
    if (!o->phase) {                                     /* where it stands or hangs: by what is nearest */
        for (int d = 8; !o->phase && d < 64; ++d)
            for (int u = 0; u < 2; ++u) if (en_solid(en_tile(o->stage, px(o->x), px(o->y) + (u ? -d : d)))) { o->up = u; o->vy = px(o->y) + (u ? 21 - d : d - 21); o->phase = 1; break; }
        if (!o->phase) { o->fate = 2; return; }
        o->vx = px(o->x); o->aux = dist_x(o) > 0; o->timer = -1;
    }
    const int s = o->up ? -1 : 1, d = o->aux ? 1 : -1;
    int t = o->timer + 1, f = 10, x = 0, y = 0;
    const int len = o->phase == 1 ? 64 : o->phase == 2 ? 81 : 138;
    if (o->timer < 0 || t >= len) {
        if (o->timer >= 0) { if (o->phase < 3) o->vx += 32 * d; else o->aux ^= 1; if (o->phase == 2) o->vy += 32 * s; }
        t = 0;
        const int w = o->aux ? 1 : -1, nx = o->vx + 32 * w, foot = o->vy + 21 * s;
        #define S7(x_, y_) en_solid(en_tile(o->stage, x_, y_))
        const int wall = S7(nx, foot - 8 * s) || S7(o->vx + 18 * w, foot - 8 * s);
        o->phase = wall ? 3 : S7(nx, foot + 6 * s) ? 1 : S7(nx, foot + 38 * s) && !S7(nx, foot + 24 * s) ? 2 : 3;
        #undef S7
    }
    o->timer = t;
    const int dir = o->aux ? 1 : -1;
    if (o->phase == 1) { int i = 0; while (i < 17 && t >= walk[i].t) t -= walk[i++].t; f = walk[i].f; x = walk[i].x; }
    else if (o->phase == 2) { int i = 0; while (i < 24 && t >= step[i].t) t -= step[i++].t; f = step[i].f; x = step[i].x; y = step[i].y; }
    else { int i = 0; while (i < 17 && t >= look[i].t) t -= look[i++].t; f = look[i].f; x = look[i].x; }
    o->right = o->aux;
    o->x = (o->vx + x * dir) * 256; o->y = (o->vy + y * s) * 256;
    en_hold(o, f);
}

/* ---- Spring Man ------------------------------------------------------------ *
 * 28 energy, on the floor at 32 px above it. As measured in the original, over and over:
 *   he jumps to the middle of the room, from there straight up, stays in the air and spins twice; each time a fist on a spring flies at the player,
 *     9 px a frame for 21 frames, stays for 17 and comes back;
 *   two coils jump out of him to the left and the right, 70 px high, and go on from wall to wall until they are shot;
 *   he jumps at the player. Near enough he grabs him, jumps with him, jumps with him against the ceiling (8 damage), and throws him behind himself.
 *   Without a grip he jumps again. While coils are about he leaves out the second of these.
 * phase: what he does, timer: its frames, aux: which of the three is next. Speeds: gravity $40, jumps $5E8; his legs are long at first (4 frames'
 * pictures), then he draws them in, which moves his middle 39 and 10 px up. */
enum { SM_STAND, SM_JUMP, SM_LAND, SM_UP, SM_SPIN, SM_FIST, SM_FALL, SM_COILS, SM_GRIP, SM_THROW };
enum { SM_FLOOR = 208 - 32, M_TURN = 5, M_TRIES = 6 };
static int frame_at(const uint8_t (*k)[2], int n, int t) { int i = 0; while (i < n - 1 && t >= k[i][1]) t -= k[i++][1]; return k[i][0]; }
#define FRAME(...) do { static const uint8_t k[][2] = {__VA_ARGS__}; f = frame_at(k, sizeof k / sizeof k[0], t); } while (0)
/* t frames after he left the floor: which picture, and what it moves him */
static int rises(Obj *o, int t, int legs, int body, int air)
{
    if (t == legs) o->y -= 39 << 8;
    if (t == body) o->y -= 10 << 8;
    o->x += o->vx; o->y += o->vy; o->vy += 0x40;
    return t < legs ? air - 2 : t < body ? air - 1 : air;
}
static int lands(Obj *o) { if (o->vy <= 0 || o->y < SM_FLOOR << 8) return 0; o->y = SM_FLOOR << 8; o->vx = o->vy = 0; SOUND(0x35); return 1; }
/* the player in his hands; not in a wall */
static void held_at(const Obj *o, int y, int right)
{
    const int page = px(o->x) & ~255, x = px(o->x) + (o->right ? 24 : -24);
    mm6_player7_hold(x < page + 26 ? page + 26 : x > page + 230 ? page + 230 : x, y, right);
}
static void s_let_go(void) { en_stage_ram()[M_HELD] = 0; }
static void ai_spring(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (en_boss_hits(o) == 2) { s_let_go(); return; }
    const int t = o->timer, page = px(o->x) & ~255;
    int f = 0, next = -1;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    switch (o->phase) {
    case SM_STAND:
        if (!t) en_face_player(o);
        FRAME({0, 9}, {1, 8}, {2, 10}, {1, 9});
        if (t < 31) break;
        if (m[M_TURN] == 1 && en_count(o->stage, T_COIL)) m[M_TURN] = 2;
        next = m[M_TURN] == 1 ? SM_COILS : SM_JUMP;
        m[M_TRIES] = 0;
        break;
    case SM_JUMP:
        if (!t) en_face_player(o);
        f = t < 3 ? 1 : 6;
        if (t == 18) {
            const int d = m[M_TURN] ? dist_x(o) : 128 - (px(o->x) & 255), a = d < 0 ? -d : d;
            o->vx = m[M_TURN] ? (a < 8 ? 0 : (d < 0 ? 7 - a : a - 7) * 4) : d * 4;
            o->vy = -0x5E8;
            SOUND(0x25);
        }
        if (t > 18) f = rises(o, t - 19, 8, 12, 9);
        if (m[M_TURN]) o->cls = 0x10;                    /* (he grabs, he does not bump) */
        if (m[M_TURN] && t > 6) {
            const int dx = dist_x(o), dy = dist_y(o);
            if (dx > -26 && dx < 26 && dy > -30 && dy < 30 && !m[M_HELD] && !R(0xA2) && R(O_TYPE) && en_player_placed() && R(O_HP) && R(0x94) < 8 && R(0x94) != 4) {
                en_face_player(o);
                m[M_HELD] = 1; o->y = SM_FLOOR << 8; o->vx = o->vy = 0; next = SM_GRIP;
                SOUND(0x3B);
                f = 10;
                break;
            }
        }
        if (t > 18 && lands(o)) next = m[M_TURN] ? SM_LAND : SM_UP;
        break;
    case SM_LAND:
        FRAME({3, 2}, {4, 3}, {5, 3}, {6, 4}, {5, 5}, {4, 6}, {1, 16});
        if (t < 38) break;
        if (m[M_TURN] == 2 && ++m[M_TRIES] < 3) next = SM_JUMP; else { next = SM_STAND; m[M_TURN] = (uint8_t)((m[M_TURN] + 1) % 3); }
        break;
    case SM_UP:                                           /* (he lands, and up again) */
        FRAME({3, 2}, {4, 3}, {5, 3}, {6, 20});
        if (t == 26) { o->vy = -0x5E8; en_face_player(o); SOUND(0x25); }
        if (t > 26) f = rises(o, t - 27, 8, 12, 9);
        if (t > 40 && o->vy >= 0) { next = SM_SPIN; o->aux = 0; }
        break;
    case SM_SPIN: FRAME({9, 7}, {14, 2}, {15, 2}, {16, 2}, {17, 2}, {18, 2}, {19, 2}); if (t == 7) SOUND(0x3B); if (t == 18) next = SM_FIST; break;
    case SM_FIST:
        f = 19;
        if (!t) {
            const int x = px(o->x), y = px(o->y);
            int dx = dist_x(o), dy = dist_y(o), n = 1;
            while (81 * n * n < dx * dx + dy * dy) ++n;
            for (int i = 0; i < 4; ++i) {
                const int s = en_spawn(o->stage, T_FIST, x, y, dx > 0);
                if (s < 0) continue;
                const int part = i ? i : 6;              /* the rings: at one, two, three sixths of the way */
                W(O_AUX + s, i); en_set_speed(s, dx * 256 / n * part / 6, dy * 256 / n * part / 6);
            }
            SOUND(0x25);
        }
        if (t == 59) { next = o->aux++ ? SM_FALL : SM_SPIN; en_face_player(o); }
        break;
    case SM_FALL:
        f = 9;
        if (!t) o->vy = 0;
        o->y += o->vy; o->vy += 0x40;
        if (lands(o)) next = SM_LAND;
        break;
    case SM_COILS:
        FRAME({1, 13}, {20, 10}, {21, 6}, {22, 6}, {21, 10}, {0, 9}, {1, 8});
        if (t == 34) {
            for (int i = 0; i < 3; ++i) { const int s = en_spawn(o->stage, T_COIL, px(o->x), SM_FLOOR + 20, i); if (s >= 0) { W(O_AUX + s, i); en_set_speed(s, i > 1 ? 0 : i ? 0x1E0 : -0x1E0, 0); } }
            SOUND(0x25);
        }
        if (t == 60) { next = SM_STAND; m[M_TURN] = 2; }
        break;
    case SM_GRIP: {
        static const uint8_t at[4] = {17, 256 - 37, 256 - 7, 2};   /* the player's middle under his, by picture */
        const int up = t >= 62;
        o->cls = 0x0D << 4;
        if (t < 16 || (t >= 57 && t < 62)) f = 10;
        else {
            const int a = up ? t - 62 : t - 16;
            if (!a) { o->vy = up ? -0x700 : -0x400; SOUND(0x25); }
            f = rises(o, a, 7, 11, 13);
            if (up && t == 79) {                        /* against the ceiling */
                o->vy = 0x140;
                const int hp = R(O_HP) & 0x7F;
                W(O_HP, (R(O_HP) & 0x80) | (hp > 8 ? hp - 8 : 1)); SOUND(0x35);
                if (hp <= 8) { s_let_go(); o->phase = SM_FALL; o->timer = 1; break; }   /* (he touches the player: that is the end of him) */
            }
            if (o->y >= SM_FLOOR << 8 && o->vy > 0) { o->y = SM_FLOOR << 8; o->vy = 0; }
        }
        if (t == 110) { next = SM_THROW; o->y = SM_FLOOR << 8; o->vy = 0; }
        held_at(o, px(o->y) + (int8_t)at[f - 10], !o->right);
        break; }
    case SM_THROW:
        o->cls = 0x0D << 4;
        FRAME({10, 2}, {12, 4}, {23, 49}, {24, 3}, {25, 60});
        if (t < 58) { held_at(o, px(o->y) + (int8_t)(f == 10 ? 17 : f == 12 ? -7 : 2), !o->right); break; }
        if (t == 58) { mm6_player7_fling(o->right ? -0x380 : 0x380, -0x4E8); s_let_go(); SOUND(0x3B); break; }
        if (t == 106) { next = SM_STAND; m[M_TURN] = 0; }
        break;
    }
    if (m[M_HELD] && ((R(O_HP) & 0x80) || !R(O_HP) || R(0x94) >= 8)) { s_let_go(); if (next < 0 && o->phase == SM_GRIP) { next = SM_FALL; } }
    if (px(o->x) < page + 40) o->x = (page + 40) * 256;
    if (px(o->x) > page + 216) o->x = (page + 216) * 256;
    en_hold(o, f);
    if (next < 0) { if (o->timer == t) o->timer = t + 1; } else { o->phase = (uint8_t)next; o->timer = 0; }
}
#undef FRAME
/* the fist (aux 0) and three rings of its spring: 21 frames there, 17 still, 21 back */
static void ai_fist(Obj *o)
{
    if (o->timer == 59 || en_slot_kind(FIRST_SLOT) != T_SPRING) { o->fate = 2; return; }
    const int t = o->timer++;
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    if (o->aux) o->hitbox = (uint8_t)en_hitbox(8, 8);
    if (t < 21) { o->x += o->vx; o->y += o->vy; } else if (t >= 38) { o->x -= o->vx; o->y -= o->vy; }
    en_hold(o, o->aux ? 1 : 0);
}
/* aux 0, 1: a coil; 2: the flash where they come out */
static void ai_coil(Obj *o)
{
    const int t = o->timer;
    if (en_slot_kind(FIRST_SLOT) != T_SPRING) { o->fate = 2; return; }
    if (o->aux == 2) { o->cls = 0; en_hold(o, t < 2 ? 3 : t < 8 ? 4 : 5); if (++o->timer == 11) o->fate = 2; return; }
    if (en_take_hits(o) == 2) return;
    if (en_stage_ram()[M_HELD]) o->cls = 0;
    const int x = px(o->x) & 255;
    if (x > 234) o->vx = -0x1E0; else if (x < 22) o->vx = 0x1E0;
    o->x += o->vx; o->y += o->vy; o->vy += 0x40;
    ++o->timer;
    if (o->y >= (SM_FLOOR + 20) << 8 && o->vy > 0) { o->y = (SM_FLOOR + 20) << 8; o->vy = -0x5E8; o->timer = 0; }
    en_hold(o, o->timer < 3 ? 0 : o->timer < 6 || o->timer > 44 ? 1 : 2);
}
