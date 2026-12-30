/* [MM7] The last machine of Wily 2, a turtle (MM7's enemy 76), included by mm6_enemies7x.c. MM7 has its shell on the second layer (room 32 of the back map)
 * and its head, legs, tail, flames and the house under the shell as sprites. Here all of that is background, made anew every frame in its room (page
 * TT_PAGE, which stands still), at three quarters of its size, as the big dinosaur (mm6_rex7.h); the row the room does not use is its red and white.
 * Sprites are its fire balls and the small turtles.
 *
 * As measured: it comes down, puts out head and legs, spits four fire balls at the player twice, 64 frames apart, draws everything in, rises, flies at him
 * and back twice, lands, spits again; then the shell flies off and leaves a house, from whose door a small turtle comes every 120 frames, eight in all.
 * They walk out, take off and fly after him. The shell comes back and all begins again. Only the head can be hurt; the shell throws shots back.
 * Ours: what is still in the air when the shell comes back flies away; no more than four small turtles at a time. */
enum { TT_PAGE = 23, TT_GROUND = 174, TT_HIGH = 158, TT_X0 = 184, TT_XL = 49, TT_FLOOR = 192, TT_HIN = 0, TT_HOUT = 198 };
enum { TT_ON = 8, TT_X, TT_Y, TT_HEAD, TT_LEGS, TT_JET, TT_HOUSE, TT_DOOR, TT_LIT };   /* stage RAM: on; its place (y + 70); the head's and the legs' picture; 1 jets down, 2 back; the house's y, 0 in the shell; its door; hit */
_Static_assert(TT_LIT < EN_STAGE_RAM, "the stage RAM's size");
enum { TP_HEAD = 0, TP_TAIL = 11, TP_LEGS = 15, TP_JET = 21, TP_HOUSE = 28, TP_HATCH = 31, TP_RIBS, TP_SHELL, TP_N };
static uint8_t s_tt[TP_N][CANVAS][CANVAS];               /* three quarters, as C_; their origin at MID */
static uint8_t s_ttscr[240][256];
static int turtle_build(int s)
{
    static uint8_t c[CANVAS][CANVAS];
    uint8_t rgb[48], px_[256];
    uint16_t block[16][16];
    if (!mm6x7_colours(0xA9, rgb)) return 0;
    for (int i = 0; i < TP_SHELL; ++i) {
        const int head = i < TP_LEGS;
        memset(c, 0, sizeof c);
        if ((!i || i == TP_LEGS) && !load_block(head ? 0 : 0x74)) return 0;
        if (!draw_set(head ? 125 : 121, (unsigned)(head ? i : i < TP_JET ? i - TP_LEGS : i < TP_HOUSE ? i - TP_JET + 6 : i - TP_HOUSE + 17), 0, c)) return 0;
        three_quarters(c, 0);
        for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) { const int v = c[y][x]; s_tt[i][y][x] = !v ? 0 : i >= TP_JET && i < TP_HOUSE ? C_WHITE : rex_class(rgb + 3 * v); }
    }
    if (!mm6x7_open(mm6x7_look(s)->stage) || !mm6x7_room_at(32, block)) return 0;
    const uint8_t *pal = mm6x7_rgb(5);
    memset(c, 0, sizeof c);
    for (int i = 0; i < 256; ++i) {
        if (!mm6x7_block(block[i / 16][i % 16], px_)) continue;
        for (int j = 0; j < 256; ++j) {
            const int x = MID + i % 16 * 16 + j % 16 - 152, y = MID + i / 16 * 16 + j / 16 - 160;
            if (px_[j] && x >= 0 && x < CANVAS && y >= 0 && y < CANVAS) c[y][x] = rex_class(pal + 3 * px_[j]);
        }
    }
    three_quarters(c, 0);
    memcpy(s_tt[TP_SHELL], c, sizeof c);
    return 1;
}
static void tt_put(int part, int x, int y)
{
    for (int j = 0; j < CANVAS; ++j) for (int i = 0; i < CANVAS; ++i) {
        const int v = s_tt[part][j][i], a = x + i - MID, b = y + j - MID;
        if (v && a >= 0 && a < 256 && b >= 0 && b < TT_FLOOR) s_ttscr[b][a] = (uint8_t)v;
    }
}
/* the rows of the room: green, red, orange (the floor's only), grey */
static const struct { uint8_t to[C_KINDS], cost[C_KINDS]; } k_ttrow[4] = {
    {{0, 0, 1, 2, 3, 3, 1, 3, 2, 3, 2}, {0, 0, 5, 9, 3, 4, 4, 5, 7, 0, 0}},
    {{0, 0, 1, 2, 3, 3, 1, 3, 2, 3, 1}, {0, 0, 3, 0, 0, 3, 3, 4, 2, 7, 5}},
    {{0}, {0}},
    {{0, 0, 1, 1, 3, 2, 1, 3, 2, 3, 1}, {0, 0, 5, 9, 0, 0, 0, 4, 5, 7, 6}},
};
static void turtle_draw(int k)
{
    static uint8_t tiles[12 * 16][4], rows[12 * 16];
    uint8_t *m = en_stage_ram();
    size_t len = 0;
    const uint8_t *chr = cyc_chr_ram(&len);
    const int s = MM6X_X9_MM7 + idx(k);
    if (!m[TT_ON] || cyc_mod_isolated() || !chr) return;
    if (R(0x57) != TT_PAGE || CAM_X != TT_PAGE * 256) { m[TT_ON] = 0; return; }
    if (R(0x51) || R(0x0698) || !mm6x9_bt_begin(s, TT_PAGE * 256)) return;
    static const uint8_t red[2][3] = {{0x0B, 0x16, 0x30}, {0x0B, 0x27, 0x27}};
    for (int i = 0; i < 3; ++i) { const int v = red[m[TT_LIT] >> 1 & 1][i]; if (R(0x0365 + i) != v) { W(0x0365 + i, v); W(0x46, 1); } }
    const int x = m[TT_X], y = m[TT_Y] - 70, f = clock7() / 2 % 3;
    memset(s_ttscr, 0, sizeof s_ttscr);
    if (m[TT_ON] == 1) {
        const int hy = m[TT_HOUSE] ? m[TT_HOUSE] : y;
        tt_put(TP_HATCH, x, y);
        tt_put(TP_HOUSE + m[TT_DOOR], x, hy);
        tt_put(TP_RIBS, x, hy);
        tt_put(TP_SHELL, x, y);
        if (m[TT_LEGS] < 5) { tt_put(TP_LEGS + m[TT_LEGS], x, y); tt_put(TP_TAIL + (m[TT_LEGS] > 3 ? 3 : m[TT_LEGS]), x, y); }
        if (!m[TT_JET] || m[TT_HEAD] == 7) tt_put(TP_HEAD + m[TT_HEAD], x, y);
        if (m[TT_JET]) tt_put(TP_JET + (m[TT_JET] == 2 ? 4 : 0) + f, x, y);
    }
    for (int near_ = 0; near_ <= 12; near_ += 2) {       /* more tiles than there are: small differences go */
        mm6x9_bt_near(near_);
        for (int c = 0; c < 12 * 16; ++c) {
            const int x0 = (c & 15) * 16, y0 = (c >> 4) * 16;
            uint8_t v[256], own;
            int cnt[C_KINDS] = {0}, behind = 0, best = 0, least = 1 << 30;
            if (mm6x9_cell(s, TT_PAGE, c & 15, c >> 4, tiles[c], &own) < 0) return;
            rows[c] = own;
            for (int i = 0; i < 256; ++i) ++cnt[s_ttscr[y0 + (i >> 4)][x0 + (i & 15)]];
            if (cnt[0] == 256) continue;
            for (int i = 0; i < 256; ++i) {
                const uint8_t *g = chr + tiles[c][(i >> 7) * 2 + (i >> 3 & 1)] * 16 + (i >> 4 & 7);
                behind += !s_ttscr[y0 + (i >> 4)][x0 + (i & 15)] && (g[0] | g[8]) >> (7 - (i & 7)) & 1;
            }
            for (int r = 0; r < 4; ++r) {
                int cost = r == own || (r + own) == 1 ? 0 : behind * 4;
                if (r == 2) continue;
                for (int q = 1; q < C_KINDS; ++q) cost += cnt[q] * k_ttrow[r].cost[q];
                if (cost < least) { least = cost; best = r; }
            }
            for (int i = 0; i < 256; ++i) {
                const uint8_t *g = chr + tiles[c][(i >> 7) * 2 + (i >> 3 & 1)] * 16 + (i >> 4 & 7);
                const int d = s_ttscr[y0 + (i >> 4)][x0 + (i & 15)], w = (g[0] >> (7 - (i & 7)) & 1) | (g[8] >> (7 - (i & 7)) & 1) << 1;
                v[i] = d ? k_ttrow[best].to[d] : (uint8_t)(best == own ? w : best == 3 ? 0 : w > 1 ? 1 : w);
            }
            mm6x9_bt_cell(v, tiles[c]);
            rows[c] = (uint8_t)best;
        }
        if (!mm6x9_bt_lost()) break;
    }
    for (int c = 0; c < 12 * 16; ++c) en_put_cell(TT_PAGE * 256 + (c & 15) * 16, (c >> 4) * 16, tiles[c], rows[c]);
    mm6x9_bt_end("the turtle");
    if (m[TT_ON] == 2) m[TT_ON] = 0;                     /* (gone: the room as it was) */
}
enum { TU_WAIT, TU_COME, TU_OUT0, TU_BAR, TU_SPIT, TU_SHUT, TU_RISE, TU_RAM, TU_LAND, TU_OUT, TU_SPIT2, TU_SHUT2, TU_SPLIT, TU_AWAY, TU_HOUSE, TU_BACK, TU_JOIN, TU_BEATEN };
static int turtles(void) { int n = 0; for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) n += en_slot_kind(s) == T_TURTLE; return n; }
static void ai_gamer(Obj *o)                             /* the machine. aux: its laps, the turtles that have come out; vx: which way it flies */
{
    static const uint8_t legs[8] = {5, 4, 3, 3, 2, 1, 1, 0}, head[8] = {7, 6, 5, 4, 3, 2, 1, 0};
    uint8_t *m = en_stage_ram();
    if (b4w_moved_now(o)) { o->cls = 0; return; }
    const int t = o->timer;
    int next = -1, x = m[TT_X], y = m[TT_Y] - 70;
    o->right = 0;
    if (o->phase == TU_WAIT) {
        o->cls = 0; o->hidden = 1;
        if (R(0x56) || R(0x57) != TT_PAGE || R(0x46F) != TT_PAGE || !still7()) { o->timer = 0; return; }
        b2w_lock_input(1);
        if (++o->timer < 30) return;
        SOUND(0x0C);
        o->phase = TU_COME; o->timer = 0; o->aux = 0; o->vx = 0;
        m[TT_ON] = 1; m[TT_X] = TT_X0; m[TT_Y] = 70 - 60; m[TT_HEAD] = 7; m[TT_LEGS] = 5; m[TT_JET] = 1; m[TT_HOUSE] = 0; m[TT_DOOR] = 0; m[TT_LIT] = 0;
        en_spawn(o->stage, T_TSHELL, TT_PAGE * 256 + 128, 40, 0);
        o->slot = b4w_to_slot8(o->slot);
        return;
    }
    if (o->hp > 0x7F) o->hp -= 0x100;                    /* (the bar's byte: $FF empty) */
    if (o->phase <= TU_BAR) b2w_lock_input(1);
    m[TT_LIT] = m[TT_LIT] ? m[TT_LIT] - 1 : 0;
    o->hidden = 1; o->cls = 0;
    o->x = (TT_PAGE * 256 + x - 34) << 8; o->y = (y < 8 ? 8 : y) << 8;
    if (o->phase >= TU_SPIT && o->phase < TU_BEATEN && o->phase != TU_AWAY && o->phase != TU_HOUSE) {
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        if (m[TT_HEAD] != 0 && m[TT_HEAD] < 8) { en_shield(o); en_take_hits(o); }   /* the drill */
        else {
            const int hit = en_boss_hits(o);
            if (hit) { W(0x0640, 60); m[TT_LIT] = 24; }
            if (hit == 2) { o->fate = 0; o->hp = -1; o->phase = TU_BEATEN; o->timer = 0; return; }
        }
    } else W(O_INBOX + o->slot, 0);
    switch (o->phase) {
    case TU_COME: case TU_BACK:
        m[TT_JET] = y < TT_GROUND - 8; y += y < TT_GROUND - 40 ? 4 : 2;
        if (y >= TT_GROUND) { y = TT_GROUND; m[TT_JET] = 0; SOUND(0x35); next = o->phase == TU_COME ? TU_OUT0 : TU_JOIN; }
        break;
    case TU_OUT0: case TU_OUT:
        m[TT_LEGS] = legs[t / 5 > 7 ? 7 : t / 5]; m[TT_HEAD] = head[t / 5 > 7 ? 7 : t / 5];
        if (o->phase == TU_OUT0 && t == 40) b4w_start_bar(o);
        if (t >= 42) next = o->phase == TU_OUT0 ? TU_BAR : TU_SPIT2;
        break;
    case TU_BAR: m[TT_HEAD] = t % 40 > 34 ? 8 : 0; if (b4w_fill_bar(o, t)) { next = TU_SPIT; b2w_lock_input(0); } break;
    case TU_SPIT: case TU_SPIT2: {
        const int u = t - 24, n = u & 63;
        m[TT_HEAD] = t >= 16 && t < 24 + 64 + 24 && (n < 22 || t < 24 || n > 56) ? 10 : 0;
        if (u >= 0 && u < 128 && n < 16 && !(n & 3)) {
            const int q = en_spawn(o->stage, T_TFIRE, TT_PAGE * 256 + x - 40, y + 3, 0);
            if (!n) SOUND(0x25);
            if (q >= 0) {
                int a, b;
                en_player_pos(&a, &b);
                const int dx = (a & 255) - (x - 40), dy = b - (y + 3), far_ = abs(dx) > abs(dy) ? abs(dx) + abs(dy) / 2 : abs(dy) + abs(dx) / 2;
                en_set_speed(q, far_ ? dx * 0x220 / far_ : -0x200, far_ ? dy * 0x220 / far_ : 0);
            }
        }
        if (t >= 150) next = o->phase == TU_SPIT ? TU_SHUT : TU_SHUT2;
        break;
    }
    case TU_SHUT: case TU_SHUT2:
        m[TT_LEGS] = legs[t / 5 > 7 ? 0 : 7 - t / 5]; m[TT_HEAD] = head[t / 5 > 7 ? 0 : 7 - t / 5];
        if (t >= 46) next = o->phase == TU_SHUT ? TU_RISE : TU_SPLIT;
        break;
    case TU_RISE: m[TT_JET] = 1; if (!t) SOUND(0x27); if (!(t & 1) && y > TT_HIGH) --y; if (t >= 36) { o->aux = 0; next = TU_RAM; } break;
    case TU_RAM: {                                       /* (vx: 16ths of a px, the odd ones by the clock) */
        const int left = !(o->aux & 1), v = t < 8 ? 1 : t < 14 ? 2 : 2 + (t & 3 ? 1 : 0);
        m[TT_JET] = left ? 2 : 1;
        if (!t) SOUND(0x3B);
        x += left ? -v : v;
        if (left ? x <= TT_XL : x >= TT_X0) { x = left ? TT_XL : TT_X0; ++o->aux; o->timer = 0; if (o->aux == 4) next = TU_LAND; else { m[TT_X] = (uint8_t)x; return; } }
        break;
    }
    case TU_LAND: m[TT_JET] = 1; if (!(t & 1) && y < TT_GROUND) ++y; if (t >= 34) { m[TT_JET] = 0; SOUND(0x35); next = TU_OUT; } break;
    case TU_SPLIT:                                       /* the house comes down out of the shell */
        m[TT_HOUSE] = (uint8_t)(TT_GROUND + (TT_HOUT - TT_GROUND) * (t > 54 ? 54 : t) / 54);
        m[TT_JET] = t > 60;
        if (t >= 76) next = TU_AWAY;
        break;
    case TU_AWAY: if (!t) SOUND(0x27); m[TT_JET] = 1; y -= t < 10 ? 2 : 4; if (y <= -60) { y = -60; next = TU_HOUSE; o->aux = 0; } break;
    case TU_HOUSE:                                       /* a turtle every 120 frames */
        m[TT_JET] = 0;
        m[TT_DOOR] = o->aux >= 8 ? (t < 20 ? 2 : t < 30 ? 1 : 0) : o->aux || t >= 40 ? 2 : t >= 30 ? 1 : 0;
        if (o->aux < 8 && t == 60) {
            if (turtles() < 4 && en_spawn(o->stage, T_TURTLE, TT_PAGE * 256 + x - 10, TT_FLOOR - 7, 0) >= 0) SOUND(0x35);
            ++o->aux;
        }
        if (t >= 119) { if (o->aux >= 8 && m[TT_DOOR] == 0) { next = TU_BACK; o->aux = 0; } else { o->timer = 0; return; } }
        break;
    case TU_JOIN: {
        const int h = TT_HOUT - (TT_HOUT - TT_GROUND) * (t > 50 ? 50 : t) / 50;
        m[TT_HOUSE] = (uint8_t)(t >= 50 ? 0 : h);
        if (t >= 56) next = TU_OUT;
        break;
    }
    case TU_BEATEN:
        b2w_lock_input(0);
        m[TT_LIT] = (uint8_t)t;
        if (t % 8 == 0 && t < 88) { const int q = en_spawn(o->stage, T_TFIRE, TT_PAGE * 256 + x - 36 + t * 37 % 72, y - 24 + t * 23 % 40, 0); if (q >= 0) W(O_PHASE + q, 2); }
        if (t >= 96) { m[TT_ON] = 2; W(0x0642, 0); o->fate = 4; mm6_wily7_boss_down(o->stage, 180); }
    }
    m[TT_X] = (uint8_t)x; m[TT_Y] = (uint8_t)(y + 70);
    if (next >= 0) { o->phase = next; o->timer = 0; } else o->timer = t >= 239 ? 200 : t + 1;
}
static void ai_tshell(Obj *o)                            /* where the shell is: it throws shots back and hurts */
{
    const uint8_t *m = en_stage_ram();
    o->hidden = 1; o->cls = 0;
    if (m[TT_ON] != 1 || en_slot_kind(8) != T_GAMER || R(O_PHASE + 8) == TU_BEATEN) { if (m[TT_ON] != 1) o->fate = 2; return; }
    if (m[TT_Y] < 70 || R(O_PHASE + 8) <= TU_BAR) { o->y = 20 << 8; return; }
    o->x = (TT_PAGE * 256 + m[TT_X] + 5) << 8; o->y = (m[TT_Y] - 70 - 10) << 8;
    o->cls = o->kd->contact;
    en_shield(o); en_take_hits(o);
}
static int tt_over(void) { return en_slot_kind(8) != T_GAMER || R(O_PHASE + 8) == TU_BEATEN; }
static void ai_tfire(Obj *o)                             /* phase 2: an explosion of the machine's */
{
    if (o->phase == 2) { o->cls = 0; o->hidden = 1; SOUND(0x35); o->fate = 5; return; }
    ai_shot(o);
    if (tt_over()) { o->cls = 0; o->fate = 2; }
}
static void ai_turtle(Obj *o)                            /* walks out, takes off, flies after him */
{
    const int t = o->timer, dx = dist_x(o), dy = dist_y(o);
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    if (tt_over()) { o->cls = 0; o->fate = 5; return; }
    if (en_take_hits(o)) return;
    const int back = en_slot_kind(8) != T_GAMER || R(O_PHASE + 8) != TU_HOUSE;
    int f;
    o->right = 0;
    if (!o->phase) {
        f = t / 6 % 4; f = f == 3 ? 0 : f;
        if (t % 3 == 0) o->x -= 1 << 8;
        if (t >= 80) { o->phase = 1; o->timer = 0; o->vx = o->vy = 0; SOUND(0x27); en_hold(o, 3); return; }
    } else if (t < 24 && o->phase == 1) { f = t < 8 ? 3 : 4; if (t >= 8) o->y -= 0x100; }
    else {
        o->phase = 2;
        if (back) { o->vx = 0; if (o->vy > -0x200) o->vy -= 0x10; }
        else {
            o->vx += dx < 0 ? -5 : 5; o->vy += dy < 0 ? -4 : 4;
            if (o->vx > 0x1A0) o->vx = 0x1A0;
            if (o->vx < -0x1A0) o->vx = -0x1A0;
            if (o->vy > 0x100) o->vy = 0x100;
            if (o->vy < -0x100) o->vy = -0x100;
        }
        o->x += o->vx; o->y += o->vy;
        if (o->y > (TT_FLOOR - 7) << 8) { o->y = (TT_FLOOR - 7) << 8; if (o->vy > 0) o->vy = -0x40; }
        if (px(o->y) < 8 || (px(o->x) >> 8) != TT_PAGE) { o->fate = 2; return; }
        f = o->vx < -0xA0 ? 4 : o->vx < -0x30 ? 5 : o->vx < 0x30 ? 6 : o->vx < 0xA0 ? 7 : 8;
    }
    en_hold(o, f);
    o->timer = t >= 239 ? 120 : t + 1;
}
