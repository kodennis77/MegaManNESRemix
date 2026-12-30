/* [MM7] Wily's castle, stage 1 (mm6_enemies7x.c includes it). Measured in the running original; what is ours is said where it is. */
/* ---- the platforms on rails ----------------------------------------------- *
 * They go round their rails at 1 px a frame, clockwise. On the pipes they are level and bear him; where a chain takes the pipe's place they turn over
 * and over, an eighth in 2 frames, and he falls. Places are MM7's own, x and y of the whole map; a rail of pages 19 and 20 runs through both. */
enum { RL_MAX = 8, RL_LIFTS = 14, RL_CLOCK = 2 };        /* stage RAM 2-4: the rails' clock (the stage's own starts over too soon) */
static const struct { uint8_t n; uint16_t at[RL_MAX][2]; uint8_t turns; uint16_t turn[6][4]; } k_rail[] = {
    {4, {{1928, 806}, {2008, 806}, {2008, 934}, {1928, 934}}, 2, {{1969, 806, 1983, 806}, {2008, 911, 1928, 911}}},
    {4, {{2072, 822}, {2200, 822}, {2200, 886}, {2072, 886}}, 3, {{2161, 822, 2175, 822}, {2175, 886, 2161, 886}, {2119, 886, 2072, 855}}},
    {8, {{3368, 1078}, {3432, 1078}, {3432, 1126}, {3512, 1126}, {3512, 1158}, {3464, 1158}, {3464, 1206}, {3368, 1206}}, 2, {{3489, 1126, 3512, 1149}, {3423, 1206, 3393, 1206}}},
    {4, {{3496, 1174}, {3672, 1174}, {3672, 1206}, {3496, 1206}}, 3, {{3601, 1174, 3615, 1174}, {3615, 1206, 3601, 1206}, {3551, 1206, 3537, 1206}}},
    {6, {{3592, 1158}, {3592, 1094}, {3688, 1094}, {3688, 1062}, {3800, 1062}, {3800, 1158}}, 3, {{3633, 1094, 3647, 1094}, {3688, 1085, 3688, 1071}, {3800, 1135, 3681, 1158}}},
    {4, {{3896, 1062}, {3960, 1062}, {3960, 1190}, {3896, 1190}}, 2, {{3921, 1062, 3935, 1062}, {3935, 1190, 3921, 1190}}},
    {4, {{4056, 1062}, {4120, 1062}, {4120, 1190}, {4056, 1190}}, 4, {{4081, 1062, 4095, 1062}, {4120, 1103, 4120, 1117}, {4095, 1190, 4081, 1190}, {4056, 1149, 4056, 1135}}},
    {8, {{4152, 902}, {4152, 822}, {4248, 822}, {4248, 758}, {4168, 758}, {4168, 646}, {4296, 646}, {4296, 902}}, 6,
        {{4152, 861, 4152, 847}, {4241, 822, 4177, 758}, {4168, 733, 4168, 703}, {4185, 646, 4215, 646}, {4296, 703, 4296, 733}, {4296, 799, 4296, 829}}},
    {4, {{4232, 582}, {4264, 582}, {4264, 726}, {4232, 726}}, 2, {{4264, 591, 4264, 621}, {4232, 701, 4232, 647}}},
};
/* (the long rail's seventh chain, round its corner below; there is room for six above) */
static const uint16_t k_turn7[4] = {4296, 863, 4257, 902};
/* the platforms: their rail and where they are at clock 0 */
static const struct { uint8_t rail; uint16_t x, y; } k_ridge[RL_LIFTS] = {
    {0, 1928, 840}, {1, 2170, 886}, {1, 2102, 822},
    {2, 3368, 1104}, {2, 3506, 1158}, {3, 3554, 1206}, {4, 3800, 1116}, {4, 3592, 1104}, {5, 3922, 1190}, {6, 4094, 1062},
    {7, 4296, 751}, {7, 4152, 869}, {7, 4168, 733}, {8, 4263, 726},
};
/* the ledges that he can jump up through (MM6 has no such tile): unseen platforms in front of their pictures */
enum { RL_LEDGE = 200, LEDGES = 3 };
static const struct { uint8_t page, col, n, row; } k_ledge[LEDGES] = {{15, 9, 3, 4}, {19, 5, 3, 1}, {20, 2, 4, 4}};
static int rail_len(int r)
{
    int n = 0;
    for (int i = 0; i < k_rail[r].n; ++i) { const uint16_t *a = k_rail[r].at[i], *b = k_rail[r].at[(i + 1) % k_rail[r].n]; n += abs(b[0] - a[0]) + abs(b[1] - a[1]); }
    return n;
}
static int rail_way(int r, int x, int y)                 /* how far along the rail this place is; -1: not on it */
{
    int n = 0;
    for (int i = 0; i < k_rail[r].n; ++i) {
        const uint16_t *a = k_rail[r].at[i], *b = k_rail[r].at[(i + 1) % k_rail[r].n];
        const int d = abs(b[0] - a[0]) + abs(b[1] - a[1]), e = abs(x - a[0]) + abs(y - a[1]);
        if (e < d && e + abs(b[0] - x) + abs(b[1] - y) == d) return n + e;
        n += d;
    }
    return -1;
}
static void rail_at(int r, int way, int *x, int *y)
{
    for (int i = 0; i < k_rail[r].n; ++i) {
        const uint16_t *a = k_rail[r].at[i], *b = k_rail[r].at[(i + 1) % k_rail[r].n];
        const int d = abs(b[0] - a[0]) + abs(b[1] - a[1]);
        if (way < d) { *x = a[0] + (b[0] - a[0]) * way / d; *y = a[1] + (b[1] - a[1]) * way / d; return; }
        way -= d;
    }
}
static int rail_turn(int r, int way)                     /* -1: level; else 0-7, eighths of a turn */
{
    const int len = rail_len(r);
    for (int i = 0; i < k_rail[r].turns + (r == 7); ++i) {
        const uint16_t *t = i < k_rail[r].turns ? k_rail[r].turn[i] : k_turn7;
        const int from = rail_way(r, t[0], t[1]), n = (rail_way(r, t[2], t[3]) - from + len) % len, d = (way - from + len) % len;
        if (d < n) return (d / 2 + 1) % 8;
    }
    return -1;
}
static int guts_build(int s);
static void wily71_rooms(int k);
static int wily71_build(int s)
{
    if (!guts_build(s)) return 0;
    for (int i = 0; i < RL_LIFTS; ++i) {
        const int r = k_ridge[i].rail;
        int x0 = 0xFFFF, x1 = 0, y0 = 0xFFFF, y1 = 0;
        for (int j = 0; j < k_rail[r].n; ++j) {
            const int x = k_rail[r].at[j][0], y = k_rail[r].at[j][1];
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
        }
        for (int y = y0 >> 8; y <= y1 >> 8; ++y)         /* in the list at both its ends: it is there from wherever he comes (ai_ridge) */
            for (int j = 0; j < (x1 >> 8 > x0 >> 8 ? 2 : 1); ++j) {
                const int x = j ? x1 : x0;
                if (!place(s, T_RAIL, i, mm6x9_page_of(MM6X_X9_MM7 + s, x >> 8, y), x & 255, 40 + 8 * i))   /* (its height there says which it is) */ return 0;
            }
    }
    for (int i = 0; i < LEDGES; ++i) if (!place(s, T_RAIL, 0, k_ledge[i].page, k_ledge[i].col * 16 + k_ledge[i].n * 8, RL_LEDGE + 8 * i)) return 0;
    return 1;
}
static void ai_ledge(Obj *o)
{
    const int i = o->phase - 2;
    o->hitbox = (uint8_t)en_hitbox(k_ledge[i].n * 16, 16);
    o->y = (k_ledge[i].row * 16 + 8) << 8; o->right = 0; o->hidden = 1;
    en_hold(o, 0);
    en_oneway(o);
}
static void ai_ridge(Obj *o)
{
    const uint8_t *m = en_stage_ram();
    const int32_t x0 = o->x, y0 = o->y;
    int x = 0, y = 0;
    if (!o->phase && px(o->y) >= RL_LEDGE) o->phase = 2 + (px(o->y) - RL_LEDGE) / 8;
    if (o->phase > 1) { ai_ledge(o); return; }
    if (!o->phase) {
        o->phase = 1; o->aux = (px(o->y) - 40) / 8;
        for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) if (s != o->slot && en_slot_kind(s) == T_RAIL && R(O_PHASE + s) && R(O_AUX + s) == o->aux) { o->fate = 2; return; }
    }
    const int i = o->aux, r = k_ridge[i].rail, ride = en_rider(o), clock = m[RL_CLOCK] | m[RL_CLOCK + 1] << 8 | m[RL_CLOCK + 2] << 16, len = rail_len(r);
    const int way = (rail_way(r, k_ridge[i].x, k_ridge[i].y) + clock) % len, turn = rail_turn(r, way);
    rail_at(r, way, &x, &y);
    const int p = mm6x9_page_of(MM6X_X9_MM7 + idx(o->stage), x >> 8, y >> 8), here = p == R(O_XPAGE) || p < 19 || p > 20;
    o->right = 0;
    o->hidden = !here;
    if (!here) { o->cls = 0; return; }
    o->x = (p * 256 + (x & 255)) << 8; o->y = (y & 255) << 8;
    en_hold(o, turn > 0 ? 3 + turn : clock / 6 % 4);
    if (turn > 0) { o->cls = 0; return; }
    en_oneway(o);
    en_carry(o, ride, x0, y0);
}
static void wily71_tick(int k)
{
    uint8_t *m = en_stage_ram();
    wily71_rooms(k);
    if (!++m[RL_CLOCK] && !++m[RL_CLOCK + 1]) ++m[RL_CLOCK + 2];
}

/* ---- Bass ----------------------------------------------------------------- *
 * On page 22, behind shutters: he hops about the room, high towards the player and low away from him, turns back at the walls, and fires as he lands;
 * after every fifth hop he glows, hops once more and fires a big shot. As measured, but which landings he fires at (ours), and his talk is left out.
 * phase as named; aux: the hops; vy, vx as ever */
enum { W7_BASS = 22, W7_GUTS = 27, W7_IN = 5, W7_CEIL = 6, W7_AT = 7 };   /* stage RAM: he is in Bass's room; how far Guts Man's ceiling is down; its cell of this frame */
enum { BW_WAIT, BW_BEAM, BW_LAND, BW_BAR, BW_STAND, BW_FIRE, BW_BIG, BW_HOP, BW_BEATEN, BW_GO };
static int bass_floor(const Obj *o)                      /* where he stands at this x: the highest floor under him */
{
    const int x = px(o->x);
    for (int y = px(o->y); y < 240; ++y) if (en_solid(en_tile(o->stage, x - 8, y)) || en_solid(en_tile(o->stage, x + 8, y))) return y - 24;
    return 184;
}
static void ai_bass71(Obj *o)
{
    if (b4w_moved_now(o)) { o->cls = 0; return; }
    const int t = o->timer, x = px(o->x) & 255, dx = dist_x(o), left = o->aux % 6;
    int f = BF_STAND, next = -1;
    if (o->phase == BW_WAIT) {
        o->cls = 0; o->hidden = 1; o->right = 0;
        if (mm6x_group_on(o->stage, M7_SW_OUT)) { o->fate = 2; return; }
        if (R(0x56) || R(0x57) != W7_BASS || R(0x46F) != W7_BASS || !still7() || !en_stage_ram()[W7_IN]) { o->timer = 0; return; }
        b2w_lock_input(1);
        if (++o->timer < 40) return;
        SOUND(0x0C);
        o->phase = BW_BEAM; o->timer = 0; o->aux = 0; o->vx = 0; o->vy = 0; o->hidden = 0;
        o->x = (W7_BASS * 256 + 216) << 8; o->y = 24 << 8;
        o->slot = b4w_to_slot8(o->slot);
        return;
    }
    if (o->hp > 0x7F) o->hp -= 0x100;                    /* (the bar's byte: $FF empty) */
    if (o->phase <= BW_BAR) b2w_lock_input(1);
    if (o->phase >= BW_STAND && o->phase <= BW_HOP) {
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        const int hit = en_boss_hits(o);
        if (hit) W(0x0640, 60);
        if (hit == 2) { o->fate = 0; o->hp = -1; o->flash = 0; o->phase = BW_BEATEN; o->timer = 0; if (o->vy < 0) o->vy = 0; return; }
        if (o->phase < BW_HOP) en_face_player(o);
    } else { o->cls = 0; W(O_INBOX + o->slot, 0); }
    switch (o->phase) {
    case BW_BEAM:
        f = BF_BEAM; o->y += 8 << 8;
        if (o->y >= bass_floor(o) << 8) { o->y = bass_floor(o) << 8; next = BW_LAND; }
        break;
    case BW_LAND:
        f = t < 2 ? BF_BEAM + 1 : t < 4 ? BF_BEAM + 2 : BF_STAND + (t / 20 & 1);
        if (t == 30) b4w_start_bar(o);
        if (t >= 32) next = BW_BAR;
        break;
    case BW_BAR:
        f = BF_ARMS + t / 6 % 4;
        if (b4w_fill_bar(o, t) && t >= 60) { next = BW_FIRE; b2w_lock_input(0); }
        break;
    case BW_STAND: f = t < 5 ? BF_STAND + 1 : BF_STAND; if (t >= 12) next = BW_HOP; break;
    case BW_FIRE:
        f = BF_FIRE + (t >= 4 && t < 7);
        if (t == 4) { SOUND(0x25); fire(o, T_BASSHOT, -22, -5, -0x400, 0); }
        if (t >= 14) next = BW_HOP;
        break;
    case BW_BIG:
        f = BF_FIRE + (t >= 4 && t < 9);
        if (t == 4) { SOUND(0x3B); fire(o, T_BIGSHOT, -26, -4, -0x500, 0); }
        if (t >= 30) next = BW_HOP;
        break;
    case BW_HOP: {
        f = o->vy < -0x300 ? BF_JUMP : o->vy < -0x180 ? BF_JUMP + 1 : o->vy < -0x80 ? BF_JUMP + 2 : o->vy < 0x180 ? BF_JUMP + 3 : o->vy < 0x300 ? BF_JUMP + 1 : BF_JUMP;
        o->x += o->vx; o->y += o->vy; o->vy += 0x45;
        if ((x < 28 && o->vx < 0) || (x > 228 && o->vx > 0)) o->vx = -o->vx;
        o->right = o->vx > 0;
        if (o->y < 24 << 8) { o->y = 24 << 8; if (o->vy < 0) o->vy = 0; }
        /* the barrel's sides are in his way until his feet are above it */
        const int side = px(o->x) + (o->vx > 0 ? 10 : -10);
        if (en_solid(en_tile(o->stage, side, px(o->y) + 16)) && en_solid(en_tile(o->stage, side, px(o->y) + 6))) o->x -= o->vx;
        if (left == 5) o->flash = t & 4;                 /* he glows */
        if (o->vy > 0) {
            const int foot = px(o->y) + 24, a = px(o->x);
            if (en_solid(en_tile(o->stage, a - 8, foot)) || en_solid(en_tile(o->stage, a + 8, foot))) {
                o->y = ((foot & ~15) - 24) << 8; o->vy = 0; o->flash = 0;
                next = left == 5 ? BW_BIG : left == 1 || left == 3 ? BW_FIRE : BW_STAND;
                ++o->aux;
            }
        }
        break;
    }
    case BW_BEATEN:
        b2w_lock_input(0);
        if (o->y < bass_floor(o) << 8) { o->y += o->vy; o->vy += 0x45; f = BF_JUMP; o->timer = 0; if (o->y >= bass_floor(o) << 8) o->y = bass_floor(o) << 8; en_hold(o, f); return; }
        f = BF_ARMS; o->flash = t & 2;
        if (t >= 65) { o->flash = 0; next = BW_GO; SOUND(0x01); /* (the stage's song again: mm6_music.c) */ W(0x0642, 0); mm6_crossover_switch_group(o->stage, M7_SW_OUT); }
        break;
    default:
        f = t < 3 ? BF_BEAM + 2 : t < 6 ? BF_BEAM + 1 : BF_BEAM;
        if (t >= 6) o->y -= 8 << 8;
        if (o->y < 12 << 8) { o->fate = 2; return; }
    }
    en_hold(o, f);
    if (next >= 0) {
        o->phase = next; o->timer = 0;
        if (next == BW_HOP) {
            if (!o->vx || o->aux % 2 == 0) o->vx = dx < 0 ? -0x166 : 0x166;
            o->vy = (o->vx > 0) == (dx > 0) ? -0x712 : -0x5B9;
            SOUND(0x27);
        }
    } else o->timer = t >= 239 ? 200 : t + 1;
}

/* ---- Guts Man, built again ------------------------------------------------- *
 * As measured: he waits, bobs, hops, and where he comes down the ceiling comes down too, by a row, three times in all. His claw opens and shuts until a
 * boulder falls before him; he rams it with a drill and it flies at the player and breaks at the wall. If it has hit something before, he waits for the
 * next one. After three boulders he runs at the player with the open claw, lifts him up, hits him against the ceiling and lets him fall.
 * Drawn at three fifths, his boulder at a half (the 64 sprites). vx, vy: his; aux: boulders since the claw */
enum { GM_WAIT, GM_FALL, GM_LAND0, GM_ROAR, GM_REST, GM_BOB, GM_HOP, GM_QUAKE, GM_CLAW, GM_RAM, GM_REST2, GM_BACK, GM_OPEN, GM_RUN, GM_MISS, GM_HOLD, GM_UP, GM_SLAM, GM_DOWN, GM_DYING };
enum { GM_FLOOR = 208, GM_Y = GM_FLOOR - 25, GM_X = 208, GM_ROCK = 144 };
enum { GF_BODY = 0, GF_ROAR = 3, GF_CLAW = 4, GF_DRILL = 10, GF_OPEN = 16, GF_HOLD = 19, GF_LIFT = 20, GF_TOP = 23, GF_ARM = 25, GF_N = 27 };
static const uint8_t k_gutsg[GF_N][2] = {                /* the body's frame, the arm's */
    {1, 0}, {0, 0}, {2, 0}, {3, 0},   {1, 20}, {1, 21}, {1, 22}, {1, 31}, {1, 23}, {1, 24},   {0, 27}, {1, 28}, {2, 29}, {0, 17}, {1, 18}, {2, 19},
    {1, 25}, {1, 26}, {1, 32},   {1, 1},   {3, 2}, {3, 3}, {3, 4},   {3, 6}, {3, 9},   {1, 7}, {1, 8}};
static int gutsg_draw(int type, int i, uint8_t c[CANVAS][CANVAS])
{
    enum { UP = 40 };
    const int t = kind_of(type);
    if (type != T_GUTSG) {
        if (!draw(t, k_kind[t].f[i], c)) return 0;
        uint8_t own[48];
        if (!mm6x7_colours(k_kind[t].pal, own)) return 0;
        for (int v = 1; v < 16; ++v) {                   /* (rock: dark red, black in its cracks, light only at its brightest) */
            const int l = own[3 * v] + own[3 * v + 1] + own[3 * v + 2];
            s_far[v][l > 560 ? 0x27 : l > 190 ? 0x16 : 0x0F] = 0;
        }
        if (type == T_BOULDER) half(c); else three_quarters(c, 0);
        return 1;
    }
    static uint8_t d[CANVAS][CANVAS];
    uint8_t rgb[48 * 3];
    memset(d, 0, sizeof d);
    if (!mm6x7_colours(155, rgb) || !mm6x7_colours(160, rgb + 48)) return 0;
    mm6x7_far(rgb, 32, s_far);
    if (!load_block(0x66) || !draw_set(0x66, k_gutsg[i][0], i >= GF_LIFT ? UP : 0, c)) return 0;
    if (!load_block(0) || !draw_set(0x6C, k_gutsg[i][1], i >= GF_LIFT ? UP : 0, d)) return 0;
    for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) if (d[y][x]) c[y][x] = (uint8_t)(16 + d[y][x]);
    three_fifths(c);
    if (i >= GF_LIFT) { memmove(c[0], c[UP * 3 / 5], CANVAS * (CANVAS - UP * 3 / 5)); memset(c[CANVAS - UP * 3 / 5], 0, CANVAS * (UP * 3 / 5)); }
    return 1;
}
static int guts_build(int s)
{
    int ok = place(s, T_BASS, 0, W7_BASS, 216, 144) && need(s, T_BIGSHOT, W7_BASS);
    s_last = 1;
    ok = ok && place(s, T_GUTSG, 0, W7_GUTS, GM_X, 40);
    s_last = 0;
    return ok;
}
static int guts_boulder(void) { for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) if (en_slot_kind(s) == T_BOULDER) return s; return -1; }
static int ceiling7(void) { return 16 + 16 * en_stage_ram()[W7_CEIL]; }
enum { BO_FALL, BO_LIES, BO_FLIES };
static void ai_gutsg(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (b4w_moved_now(o)) { o->cls = 0; return; }
    if (o->phase == GM_WAIT) {
        o->cls = 0; o->hidden = 1; o->right = 0;
        if (en_player_placed() && R(0x57) != W7_GUTS) { m[W7_CEIL] = 0; return; }
        if (R(0x56) || R(0x57) != W7_GUTS || R(0x46F) != W7_GUTS || !still7()) return;
        b2w_lock_input(1);
        if (++o->timer < 60) return;
        SOUND(0x0C);
        o->phase = GM_FALL; o->timer = 0; o->vx = 0; o->vy = 0; o->aux = 0; o->hidden = 0;
        o->x = (W7_GUTS * 256 + GM_X) << 8; o->y = 24 << 8;
        o->slot = b4w_to_slot8(o->slot);
        return;
    }
    if (o->hp > 0x7F) o->hp -= 0x100;
    int px7, py7;
    en_player_pos(&px7, &py7);
    px7 &= 255;
    const int t = ++o->timer, x = px(o->x) & 255, bo = guts_boulder();
    int f = GF_BODY, next = -1;
    if (o->phase <= GM_ROAR) b2w_lock_input(1);
    if (o->phase > GM_ROAR && o->phase < GM_DYING) {
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        const int hit = en_boss_hits(o);
        if (hit) W(0x0640, 60);
        if (hit == 2) { o->fate = 0; o->hp = -1; o->flash = 0; o->phase = GM_DYING; o->timer = 0; return; }
        if (o->phase >= GM_HOLD && o->phase <= GM_SLAM) o->cls = 0x10;   /* (he has him in the claw) */
    } else { o->cls = 0; W(O_INBOX + o->slot, 0); }
    o->hitbox = (uint8_t)en_hitbox(o->kd->hit_w, o->kd->hit_h);
    static const uint8_t bob[4] = {0, 1, 0, 3}, open[8] = {GF_OPEN, GF_OPEN + 1, GF_CLAW, GF_OPEN + 2, GF_CLAW, GF_OPEN + 1, GF_OPEN, GF_OPEN + 1};
    const int hold_x = (px(o->x) & 255) - 32;
    switch (o->phase) {
    case GM_FALL:
        o->y += o->vy; o->vy += 0x30;
        if (o->y >= GM_Y << 8) { o->y = GM_Y << 8; o->vy = 0; next = GM_LAND0; SOUND(0x35); b4w_start_bar(o); }
        break;
    case GM_LAND0: f = t < 6 ? 2 : t < 12 ? 1 : 0; if (t >= 30) next = GM_ROAR; break;
    case GM_ROAR:
        f = t < 20 ? GF_ROAR : t < 24 ? GF_LIFT : t < 28 ? GF_LIFT + 1 : t < 60 ? GF_LIFT + 2 : t < 64 ? GF_ARM : t < 68 ? GF_ARM + 1 : t < 90 ? GF_ROAR : 0;
        if (b4w_fill_bar(o, t) && t >= 100) { next = GM_REST; b2w_lock_input(0); }
        if (o->timer > 239) o->timer = 200;
        break;
    case GM_REST: if (t >= 33) next = o->aux >= 3 ? GM_OPEN : GM_BOB; break;
    case GM_BOB: f = bob[t / 4 & 3]; if (t >= 15) { next = GM_HOP; o->vy = -0x400; SOUND(0x25); } break;
    case GM_HOP:
        f = t < 17 ? GF_ROAR : 0;
        o->y += o->vy; o->vy += 0x40;
        if (o->y >= GM_Y << 8) {
            o->y = GM_Y << 8; o->vy = 0; next = GM_QUAKE; SOUND(0x35);
            if (m[W7_CEIL] < 3) ++m[W7_CEIL];
        }
        break;
    case GM_QUAKE: f = t < 4 ? 2 : t < 8 ? 0 : t < 12 ? 1 : 0; if (t >= 15) { next = GM_CLAW; o->vx = 0; } break;
    case GM_CLAW:
        f = GF_CLAW + t / 4 % 6;
        if (t == 81) { en_spawn(o->stage, T_BOULDER, W7_GUTS * 256 + GM_ROCK, 20, 0); ++o->aux; }
        if (t > 82 && bo < 0) { next = GM_REST; break; }         /* it has hit him: the next one */
        if (t >= 145) { next = GM_RAM; o->vx = -0x240; SOUND(0x3B); }
        break;
    case GM_RAM:
        f = GF_DRILL + t / 2 % 6;
        o->x += o->vx; if (o->vx < -0x100) o->vx += 0x0C;
        if (bo >= 0 && R(O_PHASE + bo) == BO_LIES && x - 32 < GM_ROCK + 16) { W(O_PHASE + bo, BO_FLIES); SOUND(0x35); }
        if (x <= 164) next = GM_REST2;
        break;
    case GM_REST2: f = t < 4 ? GF_DRILL + t / 2 : 0; if (t >= 33) next = GM_BACK; break;
    case GM_BACK: f = t / 4 % 3; o->x += 0x180; if (x >= GM_X) { o->x = (W7_GUTS * 256 + GM_X) << 8; next = GM_REST; } break;
    case GM_OPEN: f = open[t / 4 % 8]; o->aux = 0; if (t >= 60) { next = GM_RUN; o->vx = -0x280; SOUND(0x3B); } break;
    case GM_RUN:
        f = GF_OPEN + 1;
        o->x += o->vx; if (o->vx < -0x380 + 0x20) o->vx = -0x380; else o->vx -= 0x10;
        if (px7 < x && px7 > hold_x - 12 && py7 > GM_Y - 24 && !(R(0xA2) & 0x3F) && R(0x94) != 6 && R(O_HP) && !(R(O_HP) & 0x80)) { next = GM_HOLD; SOUND(0x27); break; }
        if (x <= 54) next = GM_REST2;
        break;
    case GM_HOLD:
        f = GF_HOLD;
        mm6_player7_hold(W7_GUTS * 256 + hold_x, GM_Y + 2, 1);
        if (t >= 60) { next = GM_UP; SOUND(0x25); }
        break;
    case GM_UP: {                                        /* thrown up: 18 px a frame, against the ceiling */
        int y = GM_Y + 2 - 18 * t;
        f = GF_LIFT + (t < 3 ? 0 : t < 6 ? 1 : 2);
        if (y <= ceiling7() + 12) { y = ceiling7() + 12; next = GM_SLAM; SOUND(0x35); }
        mm6_player7_hold(W7_GUTS * 256 + hold_x, y, 1);
        break;
    }
    case GM_SLAM:
        f = t < 56 ? GF_TOP + t / 2 % 2 : t < 60 ? GF_ARM : t < 64 ? GF_ARM + 1 : 0;
        if (t % 10 == 5 && t < 60 && R(O_HP) > 1 && !(R(O_HP) & 0x80)) { W(O_HP, R(O_HP) - 1); SOUND(0x35); }
        if (t < 66) mm6_player7_hold(W7_GUTS * 256 + hold_x, ceiling7() + 12, 1); else { mm6_player7_fling(0, 0x100); next = GM_DOWN; }
        break;
    case GM_DOWN: if (t >= 33) next = GM_BACK; break;
    default:                                             /* beaten */
        o->cls = 0; b2w_lock_input(0);
        f = GF_ROAR;
        if (o->y < GM_Y << 8) { o->y += 4 << 8; if (o->y > GM_Y << 8) o->y = GM_Y << 8; }
        o->flash = t & 2;
        if (t >= 65) { W(0x0642, 0); o->fate = 4; mm6_wily7_boss_down(o->stage, 180); }
    }
    en_hold(o, f);
    if (next >= 0) { o->phase = next; o->timer = 0; }
}
static void ai_boulder(Obj *o)
{
    const int x = px(o->x) & 255, y = px(o->y), gone = en_slot_kind(8) != T_GUTSG || R(O_PHASE + 8) == GM_DYING;
    int px7, py7;
    en_player_pos(&px7, &py7); px7 = (px7 & 255) - x; py7 -= y;
    o->cls = (uint8_t)(0xD0 | (o->kd->contact)); o->right = 0;
    en_hold(o, 0);
    if (!o->phase && !o->vy) o->y = (ceiling7() + 10) << 8;
    if (o->phase == BO_FALL) {
        o->y += o->vy; if (o->vy < 0x600) o->vy += 0x1D;
        if (o->y >= (GM_FLOOR - 16) << 8) { o->y = (GM_FLOOR - 16) << 8; o->vy = 0; o->phase = BO_LIES; SOUND(0x35); }
    } else if (o->phase == BO_LIES) o->cls = (uint8_t)(0xD0 | o->kd->contact);
    else { if (!o->vx) o->vx = -0x280; o->x += o->vx; o->vx -= 0x74; }
    if (gone || x < 34 || (abs(px7) < 22 && abs(py7) < 26)) {
        for (int i = 0; i < 3; ++i) {                    /* it breaks */
            const int s = en_spawn(o->stage, T_RUBBLE, px(o->x), y + 10 * (i - 1), 0);
            if (s >= 0) { en_set_speed(s, (i - 1) * 0xC0 + (x < 128 ? 0x60 : -0x60), -0x280 - 0x60 * i); W(O_AUX + s, i); }
        }
        SOUND(0x35); o->fate = 2;
    }
}
static void ai_rubble(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact); o->right = 0;
    en_hold(o, o->aux % 2);
    o->x += o->vx; o->y += o->vy; o->vy += 0x28;
    if (o->y > 236 << 8 || (px(o->x) & 255) < 8 || (px(o->x) & 255) > 248) o->fate = 2;
}
/* the shutters of Bass's room, and the ceiling of Guts Man's: a cell a frame (a menu may draw the room anew) */
static void wily71_rooms(int k)
{
    uint8_t *m = en_stage_ram();
    const int page = R(0x46F), x = R(0x486), in = page == W7_BASS - 1 || (page == W7_BASS && x < 30 && !m[W7_IN]), on = mm6x_group_on(k, M7_SW_IN);
    if (page < W7_BASS) m[W7_IN] = 0; else if (!in) m[W7_IN] = 1;
    if (!(R(0x3E5) & 0x7F) || (R(0x3E5) & 0x7F) > 0x40) m[W7_CEIL] = 0;           /* he died: the ceiling is up again */
    if (page <= W7_BASS && in && !on) mm6_crossover_switch_group(k, M7_SW_IN);
    if (page >= W7_BASS && !in && on) { SOUND(0x35); mm6_crossover_unswitch_group(k, M7_SW_IN); }
    if (page < W7_BASS && mm6x_group_on(k, M7_SW_OUT)) mm6_crossover_unswitch_group(k, M7_SW_OUT);
    if (page > W7_BASS && !mm6x_group_on(k, M7_SW_OUT)) mm6_crossover_switch_group(k, M7_SW_OUT);
    if (page != W7_GUTS || R(0x57) != W7_GUTS || R(0x56) || !still7() || !m[W7_CEIL]) return;
    uint8_t t[4], own;
    for (int j = 0; j < 4; ++j) {
        const int c = m[W7_AT] = (uint8_t)((m[W7_AT] + 1) % 42), col = 1 + c % 14, row = c / 14;
        if (row > m[W7_CEIL] || mm6x9_cell(MM6X_X9_MM7 + idx(k), W7_GUTS, col, 0, t, &own) < 0) continue;
        en_put_cell(W7_GUTS * 256 + col * 16, row * 16, t, own);
    }
}
