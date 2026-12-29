/* [MM7] Spring Man's stage (mm6_enemies7x.c includes it): what lives and moves there. Measured in the running original. */
/* The pads he bounces on, the red boxes: where and which. MM7's list has most of the pads at x 13-14 of the big room; ours goes up its right side alone,
 * so page 20's second, page 22's second are ours (they stand for those of the room beside) and the box over page 20 is left out. */
static const struct { uint8_t page, x, y; } k_pad[] = {
    {19, 151, 87}, {20, 72, 87}, {20, 176, 44}, {21, 120, 184}, {22, 56, 169}, {22, 40, 108},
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
