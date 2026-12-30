/* [MM7] Turbo Man's stage (mm6_enemies7x.c includes it): what lives and moves there. Measured in the running original; what is ours is said where it is.
 * stage RAM: 5-6 the flames' clock, 7-8 the tyres', 4 the shaft's page, 9 a tyre has hit him: frames left, bit 7 to the right.
 * In the last room 4-13 are his wheel's (see there) */
enum { TB_PAGE = 4, TB_CLOCK, TB_TYRE = 7, TB_KNOCK = 9 };
enum { TB_VENTS = 14, TB_SHAFT = 18, TB_FACE = 27, TB_STILL = 30 /* the pictures of the flames that the tick draws */ };
static int word7(int i) { const uint8_t *m = en_stage_ram(); return m[i] | m[i + 1] << 8; }
static void put7(int i, int v) { uint8_t *m = en_stage_ram(); m[i] = (uint8_t)v; m[i + 1] = (uint8_t)(v >> 8); }
static int still7(void) { return !R(0x51) && !R(0x0698) && !R(0xF9) && !cyc_mod_isolated(); }

/* ---- pictures ---- */
/* The truck: its body is on the original's second layer, a room of the back map; wheels and driver are sprites. All of it one picture here, three fifths of
 * its size. Colours 16-31: the wheels', from 32 on: the body's. It looks to the left, as sprites do */
static int truck_draw(int i, uint8_t c[CANVAS][CANVAS])
{
    static const uint8_t driver[7] = {3, 4, 3, 5, 6, 7, 12};
    enum { AX = 144, AY = 150 };                         /* its place in that room */
    uint8_t rgb[48 * 3] = {0}, px_[256];
    uint16_t block[16][16];
    int n = 0;
    uint8_t of[256];
    static uint8_t w[CANVAS][CANVAS], d[CANVAS][CANVAS];
    memset(w, 0, sizeof w); memset(d, 0, sizeof d); memset(of, 0, sizeof of);
    if (!draw_set(0x67, (unsigned)(i % 3), -2, w) || !draw_set(0x67, driver[i], 0, d)) return 0;
    if (!mm6x7_colours(0x9C, rgb) || !mm6x7_colours(0x19C, rgb + 48) || !mm6x7_open(4) || !mm6x7_back(2, 7, block)) return 0;
    const uint8_t *pal = mm6x7_rgb(0);
    for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) c[y][x] = w[y][x] ? (uint8_t)(w[y][x] + 16) : d[y][x];
    for (int b = 0; b < 256; ++b) {
        if (!mm6x7_block(block[b / 16][b % 16], px_)) continue;
        for (int j = 0; j < 256; ++j) {
            const int x = MID - 1 - (b % 16 * 16 + j % 16 - AX), y = MID + b / 16 * 16 + j / 16 - AY, v = px_[j];
            if (!v || x < 0 || x >= CANVAS || y < 0 || y >= CANVAS || b % 16 * 16 + j % 16 < 90) continue;
            if (!of[v]) { if (n == 15) continue; of[v] = (uint8_t)(33 + n); memcpy(rgb + 3 * (33 + n++), pal + 3 * v, 3); }
            c[y][x] = of[v];
        }
    }
    mm6x7_far(rgb, 48, s_far);
    /* three fifths: MM6 has 64 sprites in all */
    memcpy(w, c, sizeof w); memset(c, 0, sizeof w);
    for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) {
        const int fy = MID + 42 + ((y - MID - 42) * 5 + 2 + 3 * 200) / 3 - 200, fx = MID + ((x - MID) * 5 + 2 + 3 * 200) / 3 - 200;
        if (x - MID > 21) continue;                      /* (without the hind axle) */
        if (fy >= 0 && fy < CANVAS && fx >= 0 && fx < CANVAS) c[y][x] = w[fy][fx];
    }
    return 1;
}
/* a tyre at two thirds, its chain as long as before */
static void tyre_draw(uint8_t c[CANVAS][CANVAS])
{
    two_thirds(c, 16);
    for (int y = MID + 16 - 32; y >= MID - 32; --y) memcpy(c[y], c[y + 10], CANVAS);
}
/* The flames of the vents and those in the shaft go into the background (mm6x9_bt_*): 3 yellow, 2 orange. The pages have few tiles to spare, so a
 * vent's flame is its tip (16 rows) and a middle of 8 rows over and over */
static uint8_t s_tip7[3][16][32], s_mid7[3][8][32], s_beam7[32][16];
static int flames_build(void)
{
    static uint8_t c[CANVAS][CANVAS];
    uint8_t rgb[16 * 3];
    if (!load_block(0x3E) || !mm6x7_colours(0x48, rgb)) return 0;
    #define F7(y_, x_) (c[y_][x_] ? rgb[3 * c[y_][x_] + 1] > 150 ? 3 : 2 : 0)
    for (int f = 0; f < 4; ++f) {
        memset(c, 0, sizeof c);
        if (!draw_set(0x30, f < 3 ? 6u + (unsigned)f : 20, 0, c)) return 0;
        int top = MID - 50, any = 0;
        while (!any) { ++top; for (int x = 0; x < 32; ++x) any |= c[top][MID - 16 + x]; }
        for (int y = 0; f < 3 && y < 24; ++y) for (int x = 0; x < 32; ++x) *(y < 16 ? &s_tip7[f][y][x] : &s_mid7[f][y - 16][x]) = (uint8_t)F7(top + y + (y < 16 ? 0 : 12), MID - 16 + x);
        for (int y = 0; f == 3 && y < 32; ++y) for (int x = 0; x < 16; ++x) s_beam7[y][x] = (uint8_t)F7(MID - 16 + y, MID + 8 + x);
    }
    #undef F7
    return 1;
}

/* ---- the flames of the vents, 211 frames a round ---- */
enum { VENT_T = 211 };
static const struct { uint16_t x; uint8_t down, at, lasts; } k_vent[] = {   /* x from page TB_VENTS on */
    {208, 0, 144, 1}, {240, 0, 29, 0}, {272, 1, 144, 1}, {272, 0, 40, 0}, {304, 0, 192, 1}, {336, 0, 118, 0}, {368, 1, 11, 1}, {368, 0, 174, 0},
    {496, 0, 177, 1}, {528, 0, 38, 0}, {560, 1, 180, 1}, {560, 0, 85, 0}, {592, 0, 104, 1}, {624, 0, 32, 0}, {656, 1, 88, 1}, {656, 0, 190, 0}, {688, 0, 49, 0},
};
enum { NVENT = sizeof k_vent / sizeof k_vent[0], VENT_TOP = 64, VENT_FLOOR = 160 };
static int vent_high(int i)                              /* how high its flame is now, 8 px at a time */
{
    int t = (word7(TB_CLOCK) - k_vent[i].at + VENT_T) % VENT_T;
    if (t < 16) return 8 + t / 2 * 8;
    t -= 16;
    if (k_vent[i].lasts) { if (t < 32) return 64; t -= 32; }
    return t < 11 ? 64 - t / 2 * 12 / 8 * 8 : 0;
}
/* a cell of the stage with v (0: what is there) over it */
static void flame_cell(int s, int page, int c, const uint8_t v[256], int shows)
{
    uint8_t t[4], own;
    if (mm6x9_cell(s, page, c & 15, c >> 4, t, &own) < 0) return;
    if (shows) {
        mm6x9_bt_cell(v, t); own = 2;
    }
    en_put_cell(page * 256 + (c & 15) * 16, (c >> 4) * 16, t, own);
}
static void vents_draw(int s)
{
    static uint8_t scr[96][1024];
    const int cam = CAM_X;
    if (cam < (TB_VENTS - 1) * 256 || cam >= (TB_VENTS + 3) * 256) return;
    mm6x7_page_tiles(s, cam >> 8);                       /* (the flames made here are in the way of what else does that, page_chr7) */
    if (!mm6x9_bt_begin(s, cam)) return;
    memset(scr, 0, sizeof scr);
    for (int i = 0; i < NVENT; ++i) {
        const int h = vent_high(i), f = word7(TB_CLOCK) / 2 % 3, down = k_vent[i].down;
        for (int y = 0; y < h; ++y) for (int x = 0; x < 32; ++x) {   /* (y from the tip; one from the ceiling has half a tip) */
            const int v = y < (down ? 8 : 16) ? s_tip7[f][y][x] : s_mid7[f][(down ? h - 1 - y : y) & 7][x];
            if (v) scr[down ? h - 1 - y : 96 - h + y][k_vent[i].x - 16 + x] = (uint8_t)v;
        }
    }
    for (int i = 0; i < NVENT; ++i)
        for (int col = k_vent[i].x / 16 - 1; col <= k_vent[i].x / 16; ++col) {
            const int x = TB_VENTS * 256 + col * 16;
            if (x < cam || x > cam + 240) continue;             /* (a cell half out of the picture is in the way of MM6's next column) */
            for (int row = 0; row < 6; ++row) {
                uint8_t v[256];
                int any = 0;
                for (int j = 0; j < 256; ++j) any |= v[j] = scr[row * 16 + (j >> 4)][col * 16 + (j & 15)];
                flame_cell(s, TB_VENTS + col / 16, (row + 4) << 4 | (col & 15), v, any);
            }
        }
    mm6x9_bt_end("the vents");
}
/* One object a room does the harm of all its flames: it is where he is when he is in one (nothing of it is seen) */
static void ai_vent(Obj *o)
{
    int x, y, in = 0;
    en_player_pos(&x, &y);
    o->hidden = 1; o->cls = 0;
    if (!o->phase) { o->phase = 1; o->aux = px(o->x) / 256; }
    for (int i = 0; i < NVENT; ++i) {
        const int h = vent_high(i), dx = x - TB_VENTS * 256 - k_vent[i].x;
        in |= h && dx > -15 && dx < 15 && (k_vent[i].down ? y - 10 < VENT_TOP + h : y + 10 > VENT_FLOOR - h);
    }
    if (!in || x / 256 != o->aux) { o->x = (o->aux * 256 + 128) * 256; o->y = 40 << 8; return; }
    o->x = x * 256; o->y = y * 256; o->cls = (uint8_t)(0xD0 | o->kd->contact);
}

/* ---- the shaft: flames shoot across, one after the other, and stay. Whom one touches is dead ---- */
static const struct { uint8_t page, row, left; uint16_t at; } k_beam[] = {   /* its upper row; from the left side; frames after he came in */
    {18, 2, 0, 55}, {18, 8, 1, 92}, {18, 10, 0, 111}, {19, 0, 1, 115}, {19, 2, 1, 131}, {19, 10, 1, 227},
    {20, 0, 1, 269}, {20, 2, 0, 274}, {20, 4, 1, 279}, {20, 6, 0, 284}, {20, 10, 0, 327}, {21, 2, 0, 355}, {21, 4, 1, 401}, {21, 10, 1, 415}, {21, 12, 0, 425},
};
enum { NBEAM = sizeof k_beam / sizeof k_beam[0] };
static int beam_span(int i, int *x0, int *x1)            /* what it covers of its room now; 2: a warning only */
{
    const int t = word7(TB_CLOCK) - k_beam[i].at;
    int n = 4 * t + 8;
    if (t < -48) return 0;
    if (t < 0) n = t & 4 ? 10 : 5;
    if (n > 224) n = 224;
    *x0 = k_beam[i].left ? 16 : 240 - n; *x1 = k_beam[i].left ? 16 + n : 240;
    return t < 0 ? 2 : 1;
}
static void beams_draw(int s)
{
    const int page = R(0x57);
    if (page < TB_SHAFT || page > TB_SHAFT + 3 || R(0x56)) return;
    mm6x7_page_tiles(s, page);
    if (!mm6x9_bt_begin(s, page * 256 + 1)) return;       /* (nor may the next room's tiles be taken: it rolls in with these) */
    const int go = clock7() / 2 * 5;
    for (int i = 0; i < NBEAM; ++i) {
        int x0, x1;
        if (k_beam[i].page != page) continue;
        const int on = beam_span(i, &x0, &x1);
        for (int c = 1; on && c < 15; ++c)
            for (int r = 0; r < 2; ++r) {
                const int row = k_beam[i].row + r;
                uint8_t v[256];
                int any = 0;
                if (en_solid(en_tile(s - MM6X_X9_MM7 + MM6X_MM7_FIRST, page * 256 + c * 16 + 8, row * 16 + 8))) continue;
                for (int j = 0; j < 256; ++j) {
                    const int x = c * 16 + (j & 15), y = r * 16 + (j >> 4), tip = k_beam[i].left ? x1 - 1 - x : x - x0, off = y < 16 ? 15 - y : y - 16;
                    v[j] = x >= x0 && x < x1 && (x1 - x0 >= 224 || tip * 2 > off) ? s_beam7[y][(x + (k_beam[i].left ? -go : go)) & 15] : 0;
                    any |= v[j];
                }
                flame_cell(s, page, row << 4 | c, v, any);
            }
    }
    mm6x9_bt_end("the shaft's flames");
}
static void ai_beam(Obj *o)
{
    int x, y, in = 0;
    en_player_pos(&x, &y);
    o->hidden = 1; o->cls = 0;
    if (!o->phase) { o->phase = 1; o->aux = px(o->x) / 256; }
    for (int i = 0; i < NBEAM && still7(); ++i) {
        int x0, x1;
        if (k_beam[i].page == o->aux && beam_span(i, &x0, &x1) == 1) in |= (x & 255) + 6 > x0 && (x & 255) - 6 < x1 && y + 10 > k_beam[i].row * 16 + 5 && y - 8 < k_beam[i].row * 16 + 27;
        if (k_beam[i].page == o->aux && word7(TB_CLOCK) == k_beam[i].at) SOUND(0x25);
    }
    if (!in || x / 256 != o->aux) { o->x = (o->aux * 256 + 128) * 256; o->y = 40 << 8; return; }
    o->x = x * 256; o->y = y * 256; o->cls = (uint8_t)(0xD0 | o->kd->contact);
}

/* ---- the tyres: an endless chain of them, 128 frames apart, comes out of the ceiling, runs to the left and goes up ---- */
enum { TYRE_N = 6, TYRE_T = 128, TYRE_X0 = 9 * 256 + 112, TYRE_RUN = 589 };
static int tyre_at(int i, int *x, int *y)                /* 1/256 px */
{
    const int t = (word7(TB_TYRE) + i * TYRE_T) % (TYRE_N * TYRE_T);
    *x = (TYRE_X0 << 8) - (t < 64 ? 0 : t < 64 + TYRE_RUN ? t - 64 : TYRE_RUN) * 0x140;
    *y = (t < 64 ? t - 32 : t < 64 + TYRE_RUN ? 32 : 32 - (t - 64 - TYRE_RUN)) * 256;
    return t < 128 + TYRE_RUN;
}
static void ai_tyre(Obj *o)
{
    static const uint8_t swing[7] = {3, 0, 4, 1, 2, 1, 0};
    uint8_t *m = en_stage_ram();
    int x, y;
    o->cls = 0;
    if (!tyre_at(o->aux, &x, &y)) { o->fate = 2; return; }
    if (y < 4 << 8) { o->hidden = y < -(24 << 8); y = 4 << 8; }
    o->x = x; o->y = y;
    if (o->timer) --o->timer;
    en_hold(o, o->timer ? swing[(63 - o->timer) / 9] : 0);
    const int dx = dist_x(o), dy = dist_y(o) - 16;
    if (dx > -17 && dx < 17 && dy > -19 && dy < 19 && !(m[TB_KNOCK] & 0x7F)) { o->timer = 63; m[TB_KNOCK] = (uint8_t)(30 | (dx > 0 ? 0x80 : 0)); W(0x5C8, 0); W(0x5B1, 0); SOUND(0x35); }
}
static void turbo_tick(int k)
{
    uint8_t *m = en_stage_ram();
    const int s = MM6X_X9_MM7 + idx(k), page = R(0x57), s_ok = still7();
    if (!cyc_mod_isolated() && (R(0xF9) ? page == TB_SHAFT + 5 : page == TB_SHAFT + 4)) mm6x7_page_tiles(s, TB_SHAFT + 4);   /* (the flames' tiles go, or the road's would never come: page_chr7) */
    if (page > TB_STILL || !s_ok) return;
    if (page >= 5 && page <= 9) {
        put7(TB_TYRE, (word7(TB_TYRE) + 1) % (TYRE_N * TYRE_T));
        for (int i = 0; i < TYRE_N; ++i) {
            int x, y, have = 0;
            if (!tyre_at(i, &x, &y) || px(x) < CAM_X - 24 || px(x) > CAM_X + 279) continue;
            for (int j = FIRST_SLOT; j <= LAST_SLOT; ++j) have |= en_slot_kind(j) == T_TYRE && R(O_AUX + j) == i;
            if (!have) { const int j = en_spawn(k, T_TYRE, px(x), y < 0 ? 4 : px(y), 0); if (j >= 0) W(O_AUX + j, i); }
        }
        if (m[TB_KNOCK] & 0x7F) {
            const int v = 0x280 * (m[TB_KNOCK] & 0x7F) / 30;
            en_push_player(k, m[TB_KNOCK] & 0x80 ? v : -v);
            if (!(--m[TB_KNOCK] & 0x7F)) m[TB_KNOCK] = 0;
        }
    }
    if (page >= TB_VENTS - 1 && page < TB_SHAFT) { put7(TB_CLOCK, (word7(TB_CLOCK) + 1) % VENT_T); vents_draw(s); m[TB_PAGE] = 0; }
    if (page >= TB_SHAFT && page <= TB_SHAFT + 3) {
        /* (MM7's clock runs on; who is late finds the next room no worse than who is not: ours) */
        static const uint16_t late[4] = {0, 95, 230, 325};
        if (m[TB_PAGE] != page) { if (word7(TB_CLOCK) > late[page - TB_SHAFT] || page == TB_SHAFT) put7(TB_CLOCK, late[page - TB_SHAFT]); m[TB_PAGE] = (uint8_t)page; }
        if (word7(TB_CLOCK) < 999) put7(TB_CLOCK, word7(TB_CLOCK) + 1);
        beams_draw(s);
    }
}

/* ---- the truck ----
 * It comes in from the left once he is in its yard, stops 64 frames, comes after him 1 px a frame, rests 149, goes back 171 px, rests 95, and again.
 * Its driver can be hurt, its spiked front turns shots away. MM7's camera keeps him in the yard and the truck drives out of the picture: here a
 * post is shut until it is beaten, and it stops just before that. */
enum { TRUCK_IN = 40, TRUCK_HALT = 176, TRUCK_END = 3 * 256 + 192 };
static void ai_truck(Obj *o)
{
    if (!o->phase) {
        o->hidden = 1; o->cls = 0; o->right = 1; o->y = 150 << 8;
        if (!o->aux && mm6x_group_on(o->stage, M7_SW_OUT) && R(0x46F) > 1) { o->fate = 2; return; }   /* he has beaten it and comes back */
        if (!o->aux) { o->aux = 1; mm6_crossover_unswitch_group(o->stage, M7_SW_OUT); }
        if (R(0x46F) != 1 || R(0x486) < 46) return;
        o->phase = 1; o->x = TRUCK_IN << 8; o->hidden = 0;
        const int s = en_spawn(o->stage, T_PLOW, TRUCK_IN, 150 + 31, 1);
        if (s >= 0) W(O_AUX + s, o->slot);
        SOUND(0x35);
        return;
    }
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    const int hit = en_take_hits(o);
    if (hit == 2) { mm6_crossover_switch_group(o->stage, M7_SW_OUT); return; }
    if (hit) o->aux = 20;
    if (o->aux > 1) --o->aux;
    const int t = o->timer++, x = px(o->x);
    int goes = 0, next = 0;
    if (x < CAM_X - 48 && x < TRUCK_END - 171) { o->x = (CAM_X - 48) << 8; if (o->phase < 3) { o->phase = 3; o->timer = 0; } }   /* (he cannot get away from it) */
    switch (o->phase) {
    case 1: goes = 0x100; next = x >= TRUCK_HALT; break;
    case 2: next = t >= 64; break;
    case 3: goes = 0x100; next = x >= TRUCK_END; break;
    case 4: next = t >= 149; break;
    case 5: goes = -0xC0; next = x <= TRUCK_END - 171; break;
    default: next = t >= 95;
    }
    if (next) { o->phase = o->phase == 6 ? 3 : o->phase + 1; o->timer = 0; goes = 0; }
    if (o->timer > 240) o->timer = 200;
    o->x += goes;
    const int w = goes ? (goes > 0 ? clock7() : 1439 - clock7()) / 6 % 3 : 0;
    en_hold(o, o->aux > 1 ? 6 : goes ? w : t % 60 < 30 ? 3 : 5);
}
static void ai_plow(Obj *o)
{
    if (en_slot_kind(o->aux) != T_TRUCK) { o->fate = 2; return; }
    o->x = en_get_x(o->aux) - (2 << 8); o->y = en_get_y(o->aux) + (31 << 8);
    o->hidden = 1;
    o->cls = o->kd->contact;
    en_shield(o); en_take_hits(o);
}

/* An engine: it settles, turns to and fro where it stands for 96 frames and races at him, 1 to 3.5 px a frame; past him it brakes, turns and comes back */
static void ai_engine(Obj *o)
{
    static const int8_t feet[2] = {-8, 8};
    static const uint8_t spin[4][2] = {{6, 10}, {11, 6}, {7, 10}, {8, 6}};
    if (en_take_hits(o) == 2) return;
    const int t = o->timer++, x = px(o->x), y = px(o->y);
    int f = 0;
    if (!o->phase && en_count(o->stage, T_ENGINE) > (en_count(o->stage, T_PLOW) ? 1 : 2)) { o->fate = 2; return; }   /* (not more at once: ours, for MM6's sprites) */
    if (!o->phase) { o->phase = 1; o->vx = 0; o->vy = 0x100; en_face_player(o); }
    if (o->phase == 1) {
        f = t < 5 ? 0 : 2;
        if (t >= 7) f = frame_at(spin, 4, (t - 7) % 32);
        if (t >= 7) o->x += 9 * (sine((t - 6) % 32, 32) - sine((t - 7) % 32, 32));
        if (t == 102) { o->phase = 2; o->timer = 0; o->vx = 0; en_face_player(o); }
    } else {
        const int way = o->right ? 1 : -1, dx = dist_x(o) * way, wall = en_solid(en_tile(o->stage, x + 15 * way, y));
        if (o->phase == 2) {                             /* races */
            f = 3 + t / 2 % 3;
            if (t > 200) o->timer = 200;
            if (o->vx * way < 0x380) o->vx += o->vx * way < 0x100 ? 0x20 * way : 0x10 * way;
            if (dx < -24 || wall) { o->phase = 3; o->timer = 0; }
        } else {                                         /* brakes and turns */
            f = t < 12 ? 0 : t < 22 ? 9 : 10;
            if (o->vx * way > 0) o->vx -= 0x1A * way;
            if (o->vx * way < 0) o->vx = 0;
            if (t >= 22 && !o->vx) { o->phase = 2; o->timer = 0; o->right ^= 1; }
            else if (t >= 22) { o->timer = 22; f = 0; }
        }
        if (wall) o->vx = 0; else o->x += o->vx;
    }
    en_hold(o, f);
    en_fall4(o, 16, -10, feet, 2);
}

/* A cone: 96 frames on the ground, a jump of 48; at its top it fires three */
static void ai_cone(Obj *o)
{
    static const uint8_t k[][2] = {{0, 43}, {2, 5}, {3, 6}, {4, 13}, {3, 9}, {2, 15}, {0, 3}, {1, 2}};
    static const int8_t feet[2] = {-8, 8};
    if (en_take_hits(o) == 2) return;
    if (!o->phase) { o->phase = 1; o->vy = 0x100; }
    const int t = o->timer;
    en_face_player(o);
    if (o->phase == 1) {
        en_fall4(o, 18, -12, feet, 2);
        en_hold(o, frame_at(k, 8, t));
        if (++o->timer < 96) return;
        o->phase = 2; o->timer = 0; o->vy = -0x5B0;
        return;
    }
    en_hold(o, t < 4 ? 1 : 0);
    o->y += o->vy; o->vy += 0x3D;
    if (t == 25) { SOUND(0x25); fire(o, T_PELLET, -10, 0, -0x200, 0); fire(o, T_PELLET, -10, 0, -0x180, -0x180); fire(o, T_PELLET, -10, 0, -0x180, 0x180); }
    ++o->timer;
    if (t > 40 && en_solid(en_tile(o->stage, px(o->x), px(o->y) + 18))) { o->y = ((px(o->y) + 18 & ~15) - 18) << 8; o->phase = 1; o->timer = 0; o->vy = 0x100; }
    if (o->timer > 90) o->fate = 2;
}

/* A head on three spiked barrels: each 86 frames it throws the lowest at him; at last it hops after him. aux: the barrels left */
static void ai_totem(Obj *o)
{
    static const uint8_t first[4] = {13, 9, 5, 0}, body[4] = {0, 3, 3, 4};   /* the frames of none, one, two, three, and how many before the one that throws */
    static const int8_t feet[2] = {-6, 6};
    if (!o->phase) { o->phase = 1; o->aux = 3; }
    if (en_take_hits(o) == 2) return;
    const int t = o->timer++, n = o->aux & 3;
    if (n) {
        en_face_player(o);
        o->hitbox = (uint8_t)en_hitbox(24, 14 + 14 * n);
        en_hold(o, first[n] + (t >= 70 ? body[n] : t / 8 % body[n]));
        if (t < 86) return;
        o->timer = 0; SOUND(0x25);
        const int bottom = px(o->y) + 25;
        const int s = en_spawn(o->stage, T_KEG, px(o->x), bottom - 8, o->right);
        if (s >= 0) en_set_speed(s, o->right ? 0x280 : -0x280, 0);
        --o->aux;
        if (n == 1) { o->y += 17 << 8; o->phase = 2; o->hitbox = (uint8_t)en_hitbox(16, 16); }
        return;
    }
    if (o->phase == 2) {                                 /* alone: it looks about, then rests of 17 frames between its hops */
        en_hold(o, 13 + (t / 8 % 4 == 3 ? 1 : t / 8 % 4));
        en_face_player(o);
        if (t < (o->vx ? 17 : 200)) return;
        o->phase = 3; o->timer = 0; o->vy = -0x600; o->vx = o->right ? 0x200 : -0x200;
        return;
    }
    en_hold(o, 17 + (t / 6 & 1));
    if (en_solid(en_tile(o->stage, px(o->x) + (o->vx > 0 ? 9 : -9), px(o->y)))) o->vx = -o->vx;
    o->x += o->vx;
    if (en_fall4(o, 8, -8, feet, 2) == 1 && t > 4) { o->phase = 2; o->timer = 0; }
}
static void ai_keg(Obj *o)
{
    static const int8_t feet[2] = {-14, 14};
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer < 9 ? o->timer / 3 : 3 + o->timer / 4 % 3);
    if (++o->timer > 200) o->timer = 9;
    if (!o->phase) { o->phase = 1; o->vy = 0x100; }
    o->x += o->vx;
    en_fall4(o, 7, -6, feet, 2);
    if (en_solid(en_tile(o->stage, px(o->x) + (o->vx > 0 ? 18 : -18), px(o->y)))) o->fate = 5;
}

/* The road train's face. Its eye is open; missiles leave its grille in pairs, fly out of the picture and come back over him. MM7's camera stands
 * there; what shuts the way is the cab's wall, which opens when it is beaten. */
static void ai_face(Obj *o)
{
    static const uint8_t blink[14] = {2, 2, 1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 1, 0};
    if (o->hitbox && !o->phase) { o->phase = 1; mm6_crossover_unswitch_group(o->stage, M7_SW_IN); }
    if (px(o->y) > 130) { o->fate = 2; return; }         /* (its second object: the grille) */
    o->right = 1;
    const int hit = en_take_hits(o);
    if (hit == 2) {
        mm6_crossover_switch_group(o->stage, M7_SW_IN); o->fate = 3; SOUND(0x35);
        return;
    }
    if (hit) o->aux = 28;
    o->hidden = !o->aux;
    if (o->aux) { --o->aux; en_hold(o, blink[(27 - o->aux) / 2]); } else en_hold(o, 2);
    const int dx = dist_x(o);
    if (dx < -230 || dx > 60) return;
    if (++o->timer < 102) { if (o->timer != 80) return; }
    else o->timer = 0;
    if (en_count(o->stage, T_ROCKET) > 3) return;
    const int s = en_spawn(o->stage, T_ROCKET, TB_FACE * 256 + 112, 159, 1);
    if (s >= 0) { en_set_speed(s, 0x280, 0); W(O_AUX + s, mm6_tanks_random() % 10); }
    SOUND(0x25);
}
static void ai_rocket(Obj *o)
{
    static const uint8_t up[10] = {43, 47, 63, 75, 83, 89, 115, 119, 135, 139};
    if (en_take_hits(o) == 2) return;
    en_hold(o, o->timer / 3 % 6);
    o->x += o->vx;
    if (o->phase) { o->right = 1; if (++o->timer > 180) o->timer = 0; return; }
    o->right = 0;                                        /* (they look to the right in the ROM) */
    if (++o->timer < 48) return;
    int l, r;
    en_sides(&l, &r);
    if (px(o->x) < CAM_X + 256 + r + 12) return;
    o->phase = 1; o->vx = -0x2C0; o->y = (159 - up[o->aux % 10]) << 8; o->right = 1;
}

/* ---- Turbo Man -------------------------------------------------------------- *
 * As measured, over and over:
 *   he calls four flames round him (Scorch Wheel), jumps, hangs in the air and sends them at the player; round him they stop, rise, and fall apart; where
 *   they land they burn on. He looks about meanwhile;
 *   his engine draws the player in, 2.5 px a frame, for 158 frames;
 *   he folds up into a car, races to the other side, waits there, races back.
 * He is at three quarters of his size, the flames at two thirds (MM6 has 64 sprites). phase: what he does, timer: its frames (halved in part) */
enum { TM_WAIT, TM_CALL, TM_JUMP, TM_LOOK, TM_PULL, TM_PULL2, TM_FOLD, TM_GO, TM_PARK, TM_BACK, TM_STAND };
enum { TM_FLOOR = 168 };
/* the wheel, stage RAM: what it does, for how long (2 bytes), its middle (x, y), where it was sent from (x, y) and to (x, y), how long that takes */
enum { W_DO = 4, W_T, W_X = 7, W_Y, W_X0, W_Y0, W_X1, W_Y1, W_N };
enum { WH_NONE, WH_HIM, WH_FLIES, WH_BURNS, WH_RISES, WH_STAYS, WH_FALLS };
#define FRAME(...) do { static const uint8_t k[][2] = {__VA_ARGS__}; f = frame_at(k, sizeof k / sizeof k[0], t); } while (0)
static void wheel_do(uint8_t *m, int what) { m[W_DO] = (uint8_t)what; m[W_T] = m[W_T + 1] = 0; }
static void wheel_tick(const Obj *o)
{
    uint8_t *m = en_stage_ram();
    const int t = m[W_T];
    if (m[W_DO] == WH_NONE) return;
    m[W_T] = (uint8_t)(t < 255 ? t + 1 : 255);
    switch (m[W_DO]) {
    case WH_HIM: m[W_X] = (uint8_t)px(o->x); m[W_Y] = (uint8_t)px(o->y); break;
    case WH_FLIES:
        m[W_X] = (uint8_t)(m[W_X0] + (m[W_X1] - m[W_X0]) * t / m[W_N]); m[W_Y] = (uint8_t)(m[W_Y0] + (m[W_Y1] - m[W_Y0]) * t / m[W_N]);
        if (t >= m[W_N]) wheel_do(m, WH_BURNS);
        break;
    case WH_BURNS: if (t == 16) wheel_do(m, WH_RISES); break;
    case WH_RISES: if (m[W_Y] > 51) m[W_Y] -= 3; else wheel_do(m, WH_STAYS); break;
    case WH_STAYS: if (t == 16) wheel_do(m, WH_FALLS); break;
    default: if (t == 200) wheel_do(m, WH_NONE);
    }
}
static void ai_turbo(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (en_boss_hits(o) == 2) return;
    const int t = o->timer, page = px(o->x) & ~255, x = px(o->x) & 255;
    int f = 0, next = -1, then = t + 1;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    wheel_tick(o);
    switch (o->phase) {
    case TM_WAIT:
        if (!t) wheel_do(m, WH_NONE);
        f = t < 11 && t / 2 % 2 ? 11 : 2; en_face_player(o);
        if (t == 79) next = TM_CALL;
        break;
    case TM_CALL:
        FRAME({2, 1}, {5, 1}, {18, 2}, {19, 2}, {18, 10}, {5, 2}, {22, 2}, {7, 8}, {21, 2}, {20, 34});
        if (!t) en_face_player(o);
        if (t == 32) {
            SOUND(0x3B); wheel_do(m, WH_HIM); m[W_X] = (uint8_t)x; m[W_Y] = TM_FLOOR;
            for (int i = 0; i < 4; ++i) { const int s = en_spawn(o->stage, T_FIRE, px(o->x), TM_FLOOR, 0); if (s >= 0) W(O_AUX + s, i); }
        }
        if (t == 63) next = TM_JUMP;
        break;
    case TM_JUMP:
        FRAME({20, 1}, {5, 3}, {7, 8}, {2, 3}, {3, 1}, {4, 32}, {23, 3}, {24, 8}, {25, 25}, {4, 31}, {5, 1}, {0, 2}, {1, 2}, {2, 2}, {3, 2}, {5, 2}, {1, 21});
        if (t == 16) { o->vy = -0x800; SOUND(0x25); }
        if (t >= 16 && t < 46) { o->y += o->vy; o->vy += 0x46; if (o->vy > 0) o->vy = 0; }
        if (t == 51) {
            int dx = dist_x(o), dy = dist_y(o), n = 1;
            while (16 * n * n < dx * dx + dy * dy) ++n;
            wheel_do(m, WH_FLIES); m[W_X0] = (uint8_t)x; m[W_Y0] = (uint8_t)px(o->y); m[W_X1] = (uint8_t)(x + dx); m[W_Y1] = (uint8_t)(px(o->y) + dy > 160 ? 160 : px(o->y) + dy); m[W_N] = (uint8_t)n;
            SOUND(0x3B);
        }
        if (t == 80) o->vy = 0;
        if (t >= 81) { o->y += o->vy; o->vy += 0x46; if (o->y >= TM_FLOOR << 8) { if (o->vy) SOUND(0x35); o->y = TM_FLOOR << 8; o->vy = 0; } }
        if (t == 146) { next = TM_LOOK; en_face_player(o); }
        break;
    case TM_LOOK: f = t < 7 ? 7 : (t - 7) / 8 % 2 ? 0 : 6; if (t == 100) next = TM_PULL; break;
    case TM_PULL:
        FRAME({5, 2}, {7, 6}, {0, 3}, {1, 3}, {2, 34}, {11, 1});
        if (t >= 48) f = t / 2 % 2 ? 11 : 2;
        if (t == 96) SOUND(0x3B);
        if (t == 101) next = TM_PULL2;
        break;
    case TM_PULL2:
        f = t / 2 % 2 ? 11 : 2;
        if (t < 158) { const int dx = dist_x(o); if (dx < -4 || dx > 4) en_push_player(o->stage, dx > 0 ? -0x280 : 0x280); }
        if (t == 249) next = TM_FOLD;
        break;
    case TM_FOLD:
        FRAME({13, 1}, {5, 3}, {2, 4}, {8, 2}, {16, 2}, {9, 2}, {17, 2}, {16, 2}, {9, 2}, {17, 2}, {9, 12});
        if (!t) { o->right = x < 128; SOUND(0x3B); }
        if (t >= 34) f = t / 2 % 2 ? 9 : 26;
        if (t == 113) next = TM_GO;
        break;
    case TM_GO: case TM_BACK: {
        const int way = o->right ? 1 : -1, end = o->right ? 256 - 54 : 54;
        f = t / 2 % 2 ? 9 : 26;
        if (!t) { o->vx = 0x280 * way; SOUND(0x25); }
        if (o->vx * way < 0x700) o->vx += 0x2C * way;
        o->x += o->vx;
        if ((end - (px(o->x) & 255)) * way <= 0 || px(o->x) - page < 0) { o->x = (page + end) * 256; next = o->phase == TM_GO ? TM_PARK : TM_STAND; o->right ^= 1; SOUND(0x35); }
        break;
    }
    case TM_PARK: f = t / 2 % 2 ? 9 : 26; if (t == 110) next = TM_BACK; break;
    default:
        FRAME({16, 1}, {8, 2}, {2, 2}, {5, 2}, {0, 42});
        en_face_player(o);
        if (t == 48) next = TM_CALL;
    }
    /* the car is low */
    o->hitbox = (uint8_t)(f == 9 || f == 16 || f == 17 || f == 26 ? en_hitbox(48, 40) : en_hitbox(k_kind[kind_of(T_TURBO)].w, k_kind[kind_of(T_TURBO)].h));
    en_hold(o, f);
    if (next >= 0) { o->phase = (uint8_t)next; o->timer = 0; } else o->timer = then;
}
#undef FRAME
/* One of his four flames: 64 / 3 frames a round, 26 px from the wheel's middle. phase 1: falls, 2: burns on the floor */
static void ai_fire(Obj *o)
{
    const uint8_t *m = en_stage_ram();
    const int t = o->timer++, page = px(o->x) & ~255;
    if (en_slot_kind(FIRST_SLOT) != T_TURBO) { o->fate = 5; return; }
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, t / 3 % 4 + (o->phase == 2 ? 4 : 0));
    if (o->phase == 2) { if (t == 95) o->fate = 2; return; }
    if (o->phase == 1) {
        o->x += o->vx; o->y += o->vy; o->vy += 0x33;
        if (o->y >= 184 << 8) { o->y = 184 << 8; o->phase = 2; o->timer = 0; }
        return;
    }
    if (m[W_DO] == WH_NONE) { o->fate = 2; return; }
    if (m[W_DO] == WH_FALLS) {
        o->phase = 1; o->vy = 0; o->vx = (px(o->x) - page - m[W_X]) * 4 + 0x60;
        if (m[W_X] > 128) o->vx -= 0xC0;
        return;
    }
    const int r = t < 32 ? t * 26 / 32 : 26, a = (t * 3 + o->aux * 16) % 64;
    o->x = (page + m[W_X]) * 256 + r * sine(a + 16, 64); o->y = m[W_Y] * 256 - r * sine(a, 64);
    if (t == 191) o->timer = 128;
    if (o->y < 4 << 8) o->y = 4 << 8;
}
static int turbo_build(int s)
{
    if (!flames_build()) return 0;
    for (int i = 0; i < 4; ++i) if (!place(s, T_VENT, 0, TB_VENTS + i, 128, 40) || !place(s, T_BEAM, 0, TB_SHAFT + i, 128, 40)) return 0;
    return need(s, T_TYRE, 6);
}
