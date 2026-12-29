/* [MM7] Slash Man's big dinosaur (MM7's enemies 50 and 51), included by mm6_enemies7x.c. MM7 has its body on the second layer (a room of the back
 * map) and its jaw, tail and legs as sprites: more than MM6 can show. Here all of it is background, made anew every frame in its room (page
 * RX_PAGE, which stands still), at three quarters of its size: about 145 tiles. The page's clouds are left out (k_edit) and their colour row is red.
 *
 * It comes in from the left when Mega Man is in the room, walks (20 pictures of 4 frames a double step of 75 px), stands, breathes flames in four
 * directions, one every 8 frames, and fires three balls at a time from its chest. Only its head can be hurt. MM7 keeps the room closed
 * until it is gone. All measured; which of these it does when is random there too, the chances are ours. */
enum { RX_ROOM = 52, RX_FLOOR = 176, RX_W = 256, RX_H = 176, RX_X0 = 130 /* its place on the canvas */, RX_LEFT = 24, RX_OFF = 64 };
/* stage RAM: on; its x + RX_OFF (MM7's px); picture of its walk; jaw; tail; hit; parts gone; the clock of its flames, of its chest */
enum { RX_ON = 8, RX_X, RX_STEP, RX_JAW, RX_HIT, RX_GONE, RX_FIRE, RX_GUN = 16, RX_XH };
enum { RX_MAGIC = 0x5A, RX_PARTS_LEGS = 1, RX_PARTS_JAW = 2, RX_PARTS_TAIL = 4, RX_ALL = 8, RX_HIDE = 16 };
/* its walk: x (of 75), y; its thigh's picture; the near shin (from it: x, y, picture) and foot, the far ones */
static const struct { uint8_t x, y, thigh; int8_t shin[3], foot[2], shin2[3], foot2[2]; } k_rex[20] = {
    {0, 55, 1, {-84, 81, 12}, {-66, 113}, {-72, 74, 20}, {-86, 113}},
    {4, 60, 0, {-88, 76, 12}, {-70, 108}, {-82, 64, 15}, {-76, 102}},
    {6, 54, 0, {-88, 76, 13}, {-72, 114}, {-82, 64, 14}, {-72, 103}},
    {12, 53, 0, {-88, 76, 14}, {-78, 115}, {-82, 64, 13}, {-66, 102}},
    {16, 54, 0, {-88, 76, 15}, {-82, 114}, {-82, 64, 12}, {-64, 96}},
    {20, 50, 0, {-88, 76, 16}, {-86, 118}, {-82, 64, 11}, {-58, 90}},
    {24, 52, 0, {-88, 76, 17}, {-90, 116}, {-82, 64, 11}, {-58, 90}},
    {27, 58, 0, {-88, 76, 18}, {-93, 110}, {-82, 64, 11}, {-58, 90}},
    {32, 54, 0, {-88, 76, 19}, {-98, 114}, {-82, 64, 11}, {-58, 90}},
    {36, 53, 0, {-88, 76, 20}, {-102, 115}, {-82, 64, 12}, {-64, 96}},
    {38, 60, 0, {-88, 76, 21}, {-104, 108}, {-74, 75, 12}, {-56, 107}},
    {39, 55, 3, {-98, 64, 17}, {-100, 104}, {-68, 81, 12}, {-50, 113}},
    {43, 60, 3, {-98, 64, 15}, {-92, 102}, {-72, 76, 12}, {-54, 108}},
    {45, 54, 3, {-98, 64, 14}, {-88, 103}, {-72, 76, 13}, {-56, 114}},
    {51, 53, 3, {-98, 64, 13}, {-82, 102}, {-72, 76, 14}, {-62, 115}},
    {55, 54, 3, {-98, 64, 12}, {-80, 96}, {-72, 76, 15}, {-66, 114}},
    {59, 50, 3, {-98, 64, 11}, {-74, 90}, {-72, 76, 16}, {-70, 118}},
    {63, 52, 2, {-93, 73, 11}, {-69, 99}, {-72, 76, 17}, {-74, 116}},
    {66, 58, 0, {-88, 76, 11}, {-64, 102}, {-72, 76, 18}, {-77, 110}},
    {71, 54, 1, {-84, 81, 11}, {-60, 107}, {-72, 76, 19}, {-82, 114}},
};
enum { C_NONE, C_BLACK, C_DARK, C_RED, C_WHITE, C_GREY, C_LOW, C_GOLD, C_BROWN, C_GREEN, C_LEAF, C_KINDS };
static uint8_t s_rexbody[104][168];                      /* the back map's room from (64, 72) on, as C_ */
enum { RX_BX = 64, RX_BY = 72 };
static uint8_t s_rexpart[64][64][64];                    /* frames 0-41 of set 0x4C, 0-3 of 0x4D from 48 on, mirrored; their origin at (40, 24) */
static int s_rexok;

static uint8_t rex_class(const uint8_t *c)
{
    const int r = c[0], g = c[1], b = c[2], hi = r > g ? (r > b ? r : b) : g > b ? g : b, lo = r < g ? (r < b ? r : b) : g < b ? g : b;
    if (hi < 75) return C_BLACK;
    if (hi - lo < 50 && r <= g + 35) return hi > 205 ? C_WHITE : hi > 150 ? C_GREY : C_LOW;
    if (g > r && g > b) return hi > 170 ? C_GREEN : C_LEAF;
    if (r > 150 && g > 100 && b < 120) return g > 150 ? C_GOLD : C_BROWN;
    if (r > g + 20 && b < 60) return r > 130 ? C_BROWN : C_DARK;
    return r > 180 ? C_RED : r > 100 ? C_DARK : C_BLACK;
}
static int rex_build(void)
{
    static uint8_t c[CANVAS][CANVAS];
    uint8_t rgb[16 * 3], px[256];
    uint16_t block[16][16];
    s_rexok = 0;
    if (!mm6x7_open(5) || !mm6x7_room_at(RX_ROOM, block)) return 0;
    const uint8_t *pal = mm6x7_rgb(3);
    memset(s_rexbody, 0, sizeof s_rexbody);
    for (int i = 0; i < 256; ++i) {
        if (!mm6x7_block(block[i / 16][i % 16], px)) continue;
        for (int j = 0; j < 256; ++j) {
            const int x = i % 16 * 16 + j % 16 - RX_BX, y = i / 16 * 16 + j / 16 - RX_BY;
            if (px[j] && x >= 0 && x < 168 && y >= 0 && y < 104) s_rexbody[y][x] = rex_class(pal + 3 * px[j]);
        }
    }
    memset(s_rexpart, 0, sizeof s_rexpart);
    for (int i = 0; i < 52; ++i) {
        const int up = i >= 48;                          /* (the thigh) */
        if (i > 41 && !up) continue;
        if ((!i || i == 48) && (!load_block(up ? 0x51 : 0x50) || !mm6x7_colours(0x69, rgb))) return 0;
        memset(c, 0, sizeof c);
        if (!draw_set(up ? 0x4D : 0x4C, (unsigned)(up ? i - 48 : i), 0, c)) return 0;
        for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) { const int v = c[MID + y - 24][MID - 1 - (x - 40)]; if (v) s_rexpart[i][y][x] = rex_class(rgb + 3 * v); }
    }
    return s_rexok = 1;
}
static uint8_t s_rexcan[RX_H + 40][RX_W];
static void rex_put(int part, int x, int y, int from, int to)   /* its rows from - to (from the origin) */
{
    for (int j = from; j < to; ++j)
        for (int i = 0; i < 64; ++i) {
            const int v = s_rexpart[part][j + 24][i], px_ = RX_X0 + x + i - 40, py = y + j;
            if (v && px_ >= 0 && px_ < RX_W && py >= 0 && py < RX_H + 40) s_rexcan[py][px_] = (uint8_t)v;
        }
}
static int rex_x(void) { return (en_stage_ram()[RX_X] | en_stage_ram()[RX_XH] << 8) - RX_OFF; }
static void rex_go(int x) { en_stage_ram()[RX_X] = (uint8_t)(x + RX_OFF); en_stage_ram()[RX_XH] = (uint8_t)((x + RX_OFF) >> 8); }
static int rex_y(void) { return k_rex[en_stage_ram()[RX_STEP] % 20].y; }
/* a point `dx`, `dy` from its place (MM7's px) in the room here */
static int rex_px(int dx) { return RX_LEFT + ((rex_x() + dx) * 3 + 400) / 4 - 100; }
static int rex_py(int dy) { return RX_FLOOR - ((168 - rex_y() - dy) * 3 + 400) / 4 + 100; }
/* the colours of a row for each C_, 0-3, and what that costs a pixel; the last four numbers: which of them the page's own colours become */
static const struct { uint8_t to[C_KINDS], cost[C_KINDS]; } k_rexrow[4] = {
    {{0, 1, 2, 2, 3, 3, 2, 3, 2, 3, 2}, {0, 0, 12, 12, 9, 9, 9, 6, 6, 0, 0}},     /* leaves */
    {{0, 1, 2, 2, 3, 3, 2, 3, 2, 3, 2}, {0, 1, 6, 8, 5, 5, 5, 0, 0, 3, 3}},       /* earth: its jaw */
    {{0, 1, 2, 2, 3, 3, 2, 3, 2, 2, 2}, {0, 0, 7, 9, 0, 0, 0, 6, 6, 3, 3}},       /* metal: its legs */
    {{0, 1, 1, 2, 3, 3, 1, 3, 2, 3, 1}, {0, 0, 1, 0, 0, 1, 2, 4, 4, 3, 3}},       /* red */
};
static void rex_row(int hit, int back)
{
    static const uint8_t c[3][3] = {{0x06, 0x16, 0x10}, {0x16, 0x26, 0x30}, {0x02, 0x11, 0x12}};
    const uint8_t *p = c[back ? 2 : hit];
    for (int i = 0; i < 3; ++i) if (R(0x036D + i) != p[i]) { W(0x036D + i, p[i]); W(0x46, 1); }
}
/* the room as it was */
static void rex_page(int s)
{
    uint8_t t[4], p;
    for (int c = 0; c < 15 * 16 && R(0x57) == RX_PAGE; ++c) if (mm6x9_cell(s, RX_PAGE, c & 15, c >> 4, t, &p) >= 0) en_put_cell(RX_PAGE * 256 + (c & 15) * 16, (c >> 4) * 16, t, p);
}
static void rex_draw(int k)
{
    uint8_t *m = en_stage_ram();
    if (m[RX_ON] != RX_MAGIC) return;
    if (cyc_mod_isolated()) return;
    const int s = MM6X_X9_MM7 + idx(k);
    if (CAM_X != RX_PAGE * 256 || m[RX_GONE] & RX_ALL) { rex_page(s); mm6x7_page_tiles(s, R(0x57)); rex_row(0, 1); m[RX_ON] = 0; return; }
    const int gone = m[RX_GONE], X = rex_x(), Y = rex_y(), hide = gone & RX_HIDE && clock7() & 2;
    if (R(0x51) || R(0x0698) || !mm6x9_bt_begin(s, RX_PAGE * 256)) return;
    rex_row(m[RX_HIT] >> 1 & 1, 0);
    memset(s_rexcan, 0, sizeof s_rexcan);
    if (!hide) {
        const int i = m[RX_STEP] % 20, jaw = m[RX_JAW];
        if (!(gone & RX_PARTS_LEGS)) { rex_put(k_rex[i].shin2[2], k_rex[i].shin2[0], Y + k_rex[i].shin2[1], -24, 40); rex_put(24, k_rex[i].foot2[0], Y + k_rex[i].foot2[1], -24, 40); }
        if (!(gone & RX_PARTS_TAIL)) rex_put(7 + clock7() / 8 % 4, -128, Y + 49, -24, 40);
        if (!(gone & RX_PARTS_JAW)) rex_put(jaw, 0, Y, jaw == 3 || jaw == 4 ? 3 : -24, 40);
        for (int y = 0; y < 104; ++y) for (int x = 0; x < 168; ++x) { const int v = s_rexbody[y][x], px_ = RX_X0 - 179 + RX_BX + x, py = Y - 96 + RX_BY + y; if (v && px_ >= 0 && py >= 0) s_rexcan[py][px_] = (uint8_t)v; }
        if (jaw == 3 || jaw == 4) rex_put(jaw, 0, Y, -24, 3);   /* (it blinks) */
        if (!(gone & RX_PARTS_LEGS)) { rex_put(48 + k_rex[i].thigh, -66, Y + 52, -24, 40); rex_put(k_rex[i].shin[2], k_rex[i].shin[0], Y + k_rex[i].shin[1], -24, 40); rex_put(24, k_rex[i].foot[0], Y + k_rex[i].foot[1], -24, 40); }
    }
    size_t len = 0;
    const uint8_t *chr = cyc_chr_ram(&len);
    static uint8_t tiles[15 * 16][4], rows[15 * 16], scr[RX_FLOOR][256];
    memset(scr, 0, sizeof scr);
    for (int y = 0; y < RX_FLOOR; ++y)
        for (int x = 0; x < 256; ++x) {
            const int px_ = RX_X0 - X + (((x - RX_LEFT) * 2 + 1) * 4 + 6 * 256) / 6 - 256, py = 176 - ((RX_FLOOR - y) * 8 - 4) / 6 - 1;
            if (px_ >= 0 && px_ < RX_W && py >= 0) scr[y][x] = s_rexcan[py][px_];
        }
    for (int near_ = 0; near_ <= 12; near_ += 2) {       /* more tiles than there are: small differences go */
        mm6x9_bt_near(near_);
        for (int c = 0; c < 15 * 16; ++c) {
            const int x0 = (c & 15) * 16, y0 = (c >> 4) * 16;
            uint8_t v[256], own;
            int cnt[C_KINDS] = {0}, behind = 0, best = 0, least = 1 << 30;
            if (mm6x9_cell(s, RX_PAGE, c & 15, c >> 4, tiles[c], &own) < 0) return;
            rows[c] = own;
            if (y0 >= RX_FLOOR) continue;
            for (int i = 0; i < 256; ++i) ++cnt[scr[y0 + (i >> 4)][x0 + (i & 15)]];
            if (cnt[0] == 256) continue;
            for (int i = 0; i < 256; ++i) {
                const uint8_t *g = chr + tiles[c][(i >> 7) * 2 + (i >> 3 & 1)] * 16 + (i >> 4 & 7);
                behind += !scr[y0 + (i >> 4)][x0 + (i & 15)] && (g[0] | g[8]) >> (7 - (i & 7)) & 1;
            }
            for (int r = 0; r < 4; ++r) {
                int cost = r == own ? 0 : r == 3 ? behind : behind * 8;
                for (int q = 1; q < C_KINDS; ++q) cost += cnt[q] * k_rexrow[r].cost[q];
                if (cost < least) { least = cost; best = r; }
            }
            for (int i = 0; i < 256; ++i) {
                const uint8_t *g = chr + tiles[c][(i >> 7) * 2 + (i >> 3 & 1)] * 16 + (i >> 4 & 7);
                const int d = scr[y0 + (i >> 4)][x0 + (i & 15)], w = (g[0] >> (7 - (i & 7)) & 1) | (g[8] >> (7 - (i & 7)) & 1) << 1;
                v[i] = d ? k_rexrow[best].to[d] : (uint8_t)(best == 3 && own == 2 && w == 2 ? 3 : w);   /* (the fence stays grey) */
            }
            mm6x9_bt_cell(v, tiles[c]);
            rows[c] = (uint8_t)best;
        }
        if (!mm6x9_bt_lost()) break;
    }
    for (int c = 0; c < 15 * 16; ++c) en_put_cell(RX_PAGE * 256 + (c & 15) * 16, (c >> 4) * 16, tiles[c], rows[c]);
    mm6x9_bt_end("the big dinosaur");
}

/* ---- what it does. Phases: the head (T_REX: it is the one that is hurt); RP_BODY its body, RP_BOOM an explosion */
enum { RP_WAIT, RP_IN, RP_STAND, RP_FORTH, RP_BACK, RP_DIES, RP_BODY = 0x40, RP_BOOM };
static int rex_child(Obj *o, uint8_t type, int x, int y, int phase)
{
    const int s = en_spawn(o->stage, type, RX_PAGE * 256 + (x < 4 ? 4 : x > 252 ? 252 : x), y < 8 ? 8 : y, 0);
    if (s >= 0) W(O_PHASE + s, phase);
    return s;
}
static void rex_next(Obj *o)
{
    const uint8_t *m = en_stage_ram();
    const int r = mm6_tanks_random() & 15, x = rex_x();
    o->timer = 0;
    o->phase = r < 5 ? RP_STAND : r < 11 ? RP_FORTH : RP_BACK;
    if (x > 190 && o->phase == RP_FORTH) o->phase = RP_BACK;
    if (x < 60 && o->phase == RP_BACK) o->phase = RP_FORTH;
    if (o->phase == RP_STAND && !m[RX_FIRE]) en_stage_ram()[RX_GUN] = r & 1 ? 230 : 115;
}
static void ai_rex(Obj *o)
{
    static const int16_t k_way[4][2] = {{0x1CC, 0x266}, {0x21F, 0x21F}, {0x266, 0x1CC}, {0x2AF, 0x157}}, k_gun[3][2] = {{0x21F, 0x21F}, {0x300, 0}, {0x21F, -0x21F}};
    uint8_t *m = en_stage_ram();
    int mx, my; en_player_pos(&mx, &my); mx -= RX_PAGE * 256;
    o->hidden = 1; en_hold(o, 0); o->right = 1;
    if (o->phase == RP_BOOM) { o->cls = 0; if (o->timer++) return; SOUND(0x27); o->fate = 5; return; }
    if (o->phase == RP_BODY) {                           /* its chest and legs */
        if (m[RX_ON] != RX_MAGIC || m[RX_GONE]) { o->cls = 0; o->fate = 2; return; }
        o->cls = (uint8_t)(0xD0 | o->kd->contact);
        o->hitbox = (uint8_t)en_hitbox(48, 60);
        const int x = rex_px(-54);
        o->x = (RX_PAGE * 256 + (x < 0 ? 0 : x)) * 256; o->y = rex_py(70) * 256;
        if (x < 0) o->cls = 0;
        return;
    }
    if (m[RX_ON] != RX_MAGIC) {                          /* (the room may still be coming in) */
        o->cls = 0;
        if (CAM_X != RX_PAGE * 256 || R(O_XPAGE) != RX_PAGE || !s_rexok || o->phase) return;
        for (int i = RX_ON; i <= RX_XH; ++i) if (i < 14 || i > 15) m[i] = 0;
        m[RX_ON] = RX_MAGIC; rex_go(-63); o->timer = 0;
    }
    if (m[RX_HIT]) --m[RX_HIT];
    if (o->phase != RP_DIES && mx > 236 && R(O_XPAGE) >= RX_PAGE) { W(O_XPAGE, RX_PAGE); W(O_X, 236); }   /* the room is closed */
    switch (o->phase) {
    case RP_WAIT:
        o->cls = 0;
        if (++o->timer < 60 && mx < 100) return;
        o->phase = RP_IN; o->timer = 0; o->hp = 28;
        rex_child(o, T_REX, 8, 120, RP_BODY);
        return;
    case RP_IN: case RP_FORTH: case RP_BACK: {
        const int dir = o->phase == RP_BACK ? 19 : 1, n = o->phase == RP_IN ? 160 : 40;
        if (o->timer % 4 == 0) {
            const int was = k_rex[m[RX_STEP]].x, i = (m[RX_STEP] + dir) % 20;
            m[RX_STEP] = (uint8_t)i;
            rex_go(rex_x() + (dir == 1 ? (k_rex[i].x - was + 75) % 75 : -((was - k_rex[i].x + 75) % 75)));
            if (i == 0 || i == 10) SOUND(0x35);          /* its foot comes down */
        }
        if (++o->timer >= n) rex_next(o);
        break; }
    case RP_STAND:
        if (++o->timer >= 48 && !m[RX_GUN] && !m[RX_FIRE]) rex_next(o);
        break;
    case RP_DIES: {
        static const int8_t at[8][2] = {{-120, 50}, {-90, 100}, {-60, 60}, {-70, 90}, {-30, 40}, {-40, 70}, {-10, 10}, {20, 0}};
        const int t = o->timer++;
        o->cls = 0;
        if (t % 8 == 0 && t < 112) rex_child(o, T_REX, rex_px(at[t / 8 % 8][0]), rex_py(at[t / 8 % 8][1]), RP_BOOM);
        m[RX_GONE] = (uint8_t)((t > 24 ? RX_PARTS_TAIL : 0) | (t > 56 ? RX_PARTS_LEGS : 0) | (t > 88 ? RX_PARTS_JAW : 0) | (t > 96 ? RX_HIDE : 0) | (t > 120 ? RX_ALL : 0) | 0x80);
        if (t > 120) o->fate = 2;
        return; }
    }
    /* its flames: a clock that runs down to them (from 255 up: 128 frames, then n of 8 frames), whatever else it does */
    if (o->phase != RP_IN) {
        if (!m[RX_FIRE] && !m[RX_GUN]) { if ((mm6_tanks_random() & 127) < 2) m[RX_FIRE] = (uint8_t)(8 * (4 + (mm6_tanks_random() & 7)) + 24); }
        else if (m[RX_FIRE]) {
            const int t = --m[RX_FIRE];
            m[RX_JAW] = t < 8 ? 1 : 2;
            if (t >= 8 && t % 8 == 0 && m[RX_JAW] == 2) {
                const int s = rex_child(o, T_FLAME, rex_px(17), rex_py(11), 0), i = t / 8 % 4;
                if (s >= 0) en_set_speed(s, k_way[i][0], k_way[i][1]);
                SOUND(0x25);
            }
            if (!t) m[RX_JAW] = 0;
        } else if (m[RX_GUN]) {
            if (--m[RX_GUN] % 115 == 65)
                for (int i = 0; i < 3; ++i) { const int s = rex_child(o, T_RING, rex_px(-24), rex_py(72), 0); if (s >= 0) en_set_speed(s, k_gun[i][0], k_gun[i][1]); if (!i) SOUND(0x25); }
            const int t = m[RX_GUN] % 115;
            m[RX_JAW] = t > 16 || t == 0 ? 0 : t % 9 < 3 ? 0 : t % 9 < 5 ? 3 : 4;
        }
    }
    const int x = rex_px(14), y = rex_py(4);
    o->x = (RX_PAGE * 256 + (x < 0 ? 0 : x)) * 256; o->y = y * 256;
    o->hitbox = (uint8_t)en_hitbox(o->kd->hit_w, o->kd->hit_h);
    o->cls = (uint8_t)(x < 8 ? 0 : 0x10 | o->kd->contact);
    if (x < 8) return;
    const int hp = o->hp;
    if (en_take_hits(o) == 2) { o->fate = 0; o->hp = 1; o->phase = RP_DIES; o->timer = 0; o->cls = 0; m[RX_JAW] = 0; m[RX_HIT] = 0; m[RX_GONE] = 0x80; return; }
    if (o->hp != hp) m[RX_HIT] = 6;
}
static void ai_flame(Obj *o)                             /* 28 frames */
{
    static const uint8_t f[10] = {6, 7, 8, 3, 4, 5, 3, 1, 2, 0};
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, f[o->timer / 3]);
    if (++o->timer > 28 || en_stage_ram()[RX_GONE]) { o->fate = 2; return; }
    en_move_free(o);
}
