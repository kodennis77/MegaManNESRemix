/* [MM7] The two last machines of Wily, included by mm6_enemies7x.c: the skull on two legs (MM7's enemies 92 and 93) and his capsule (90, 91).
 *
 * The skull: MM7 has its head on the second layer (room 21 of the back map, looking left; room 30 is the same, mirrored) and its legs, the glass of its
 * eye and Wily's face behind it as sprites. Here all of that is background, made anew every frame in its room (page SW_PAGE, which stands still), at two
 * thirds of its size, as the flying mask (mm6_mask7.h). The two little skulls that walk are sprites.
 * As measured: it walks in from the right; a step carries the body 12 px and a foot 24, in 90 frames, or in 30 when it hurries. Then in turn: it hops across
 * the room; or takes four slow steps while its head throws out two little ones, and walks across. Each time it leaves with a leap and comes down at a side.
 * Ours: that it always does the one after the other, and how far each hop goes.
 *
 * The capsule: sprites in MM7, background here, at three quarters; it stands still while it is seen. As measured: it comes out from under a cape at one of
 * four places, sends out four orbs of fire, ice and lightning, and is gone again; the orbs wait, fly at him, wait and fly at him once more. Fire burns,
 * ice freezes him, lightning stuns him. */
enum { SW_PAGE = 7, WC_PAGE = 9, SW_FLOOR = 192, SW_BODY = 132, SW_FOOT = 139, SW_FEET = 12 };
enum { SW_ON = 8, SW_XL, SW_XH, SW_Y, SW_NX, SW_NY, SW_FX, SW_FY, SW_DIR, SW_FACE, SW_GLASS, SW_LIT, SW_HELD };   /* stage RAM: on; its place (x + 256; y + 112); the near and the far
                                                         * foot (from the body, + 128) and how high; 1: to the right; Wily's face; the glass, 3 open; hit; frames he is still held */
_Static_assert(SW_HELD < EN_STAGE_RAM, "the stage RAM's size");
enum { SP_HEAD, SP_LEG, SP_NEAR, SP_FAR, SP_FACE, SP_GLASS = 10, SP_N = 13, WP_N = 11 };
static uint8_t s_sw[SP_N][CANVAS][CANVAS], s_wc[WP_N][CANVAS][CANVAS], s_swscr[240][256];   /* as C_, their origin at MID */
static uint8_t skull_class(const uint8_t *c)             /* rex_class, but blue is not black */
{
    const int hi = c[0] > c[1] ? c[0] : c[1];
    return c[2] > 90 && c[2] > hi + 25 ? c[2] > 180 ? C_GREY : C_LOW : rex_class(c);
}
static int skull_build(int s)
{
    static const uint8_t frame[SP_N] = {0, 3, 0, 1, 26, 27, 28, 29, 30, 31, 32, 33, 34}, cape[WP_N] = {3, 4, 5, 14, 30, 19, 20, 21, 22, 23, 18};
    static uint8_t c[CANVAS][CANVAS];
    uint8_t rgb[48], px_[256];
    uint16_t block[16][16];
    if (!mm6x7_open(mm6x7_look(s)->stage) || !mm6x7_room_at(21, block)) return 0;
    const uint8_t *pal = mm6x7_rgb(1);
    memset(c, 0, sizeof c);
    for (int i = 0; i < 256; ++i) {
        if (!mm6x7_block(block[i / 16][i % 16], px_)) continue;
        for (int j = 0; j < 256; ++j) {
            const int x = MID + i % 16 * 16 + j % 16 - 116, y = MID + i / 16 * 16 + j / 16 - 132;
            if (px_[j] && x >= 0 && x < CANVAS && y >= 0 && y < CANVAS) c[y][x] = skull_class(pal + 3 * px_[j]);
        }
    }
    two_thirds(c, 0);
    memcpy(s_sw[SP_HEAD], c, sizeof c);
    for (int w = 0; w < 2; ++w) {
        if (!mm6x7_colours(w ? 0xC6 : 0x9F, rgb) || !load_block(w ? 0x89 : 0x6A)) return 0;
        for (int i = !w; i < (w ? WP_N : SP_N); ++i) {
            memset(c, 0, sizeof c);
            if (!draw_set(w ? 0x84 : 0x6A, w ? cape[i] : frame[i], 0, c)) return 0;
            if (w) three_quarters(c, 0); else two_thirds(c, 0);
            for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) (w ? s_wc : s_sw)[i][y][x] = c[y][x] ? skull_class(rgb + 3 * c[y][x]) : 0;
        }
    }
    if (!place(s, T_STRIDER, 0, SW_PAGE, 200, 40) || !need(s, T_LITTLE, SW_PAGE) || !need(s, T_FOOT, SW_PAGE)) return 0;
    s_last = 1;                                          /* the last room's own tiles */
    const int ok = place(s, T_WILYCAP, 0, WC_PAGE, 200, 40) && need(s, T_ORB, WC_PAGE) && need(s, T_HELD, WC_PAGE);
    s_last = 0;
    return ok;
}
static void sw_put(uint8_t part[CANVAS][CANVAS], int x, int y, int mirror, int far_)
{
    for (int j = 0; j < CANVAS; ++j) for (int i = 0; i < CANVAS; ++i) {
        const int v = part[j][i], a = x + (mirror ? MID - i : i - MID), b = y + j - MID;
        if (v && a >= 0 && a < 256 && b >= 0 && b < SW_FLOOR) s_swscr[b][a] = (uint8_t)(!far_ ? v : v == C_WHITE ? C_GREY : v == C_GREY ? C_LOW : v);
    }
}
/* the rows of both rooms: 2 grey, 3 red and gold */
static const struct { uint8_t to[C_KINDS], cost[C_KINDS]; } k_swrow[2] = {
    {{0, 0, 1, 1, 3, 2, 1, 3, 1, 2, 1}, {0, 0, 2, 6, 0, 0, 0, 7, 6, 4, 4}},
    {{0, 0, 1, 1, 3, 3, 1, 2, 2, 2, 1}, {0, 0, 1, 0, 0, 4, 3, 0, 1, 4, 4}},
};
static void skull_show(int k, int page, int white)       /* s_swscr over the room; what is solid stays in front */
{
    static uint8_t tiles[12 * 16][4], rows[12 * 16];
    const int s = MM6X_X9_MM7 + idx(k);
    if (!mm6x9_bt_begin(s, page * 256)) return;
    for (int near_ = 0; near_ <= 14; near_ += 2) {       /* more tiles than there are: small differences go */
        mm6x9_bt_near(near_);
        for (int c = 0; c < 12 * 16; ++c) {
            const int x0 = (c & 15) * 16, y0 = (c >> 4) * 16, at = mm6x9_cell(s, page, c & 15, c >> 4, tiles[c], &rows[c]);
            uint8_t v[256];
            int cnt[C_KINDS] = {0}, best = 0, least = 1 << 30;
            if (at < 0) return;
            if (at) continue;
            for (int i = 0; i < 256; ++i) ++cnt[s_swscr[y0 + (i >> 4)][x0 + (i & 15)]];
            if (cnt[0] == 256) continue;
            for (int r = 0; r < 2; ++r) {
                int cost = 0;
                for (int q = 1; q < C_KINDS; ++q) cost += cnt[q] * k_swrow[r].cost[q];
                if (cost < least) { least = cost; best = r; }
            }
            for (int i = 0; i < 256; ++i) { const int d = s_swscr[y0 + (i >> 4)][x0 + (i & 15)]; v[i] = white && d > C_BLACK ? 3 : k_swrow[best].to[d]; }
            mm6x9_bt_cell(v, tiles[c]);
            rows[c] = (uint8_t)(2 + best);
        }
        if (!mm6x9_bt_lost()) break;
    }
    for (int c = 0; c < 12 * 16; ++c) en_put_cell(page * 256 + (c & 15) * 16, (c >> 4) * 16, tiles[c], rows[c]);
    mm6x9_bt_end("Wily's machine");
}
static void skull_draw(int k)
{
    uint8_t *m = en_stage_ram();
    const int page = R(0x57);
    if (!m[SW_ON] || cyc_mod_isolated() || !R(O_TYPE)) return;
    if ((page != SW_PAGE && page != WC_PAGE) || CAM_X != page * 256) { m[SW_ON] = 0; return; }
    if (R(0x51) || R(0x0698)) return;
    const int x = (m[SW_XL] | m[SW_XH] << 8) - 256, y = m[SW_Y] - 112, r = m[SW_DIR];
    memset(s_swscr, 0, sizeof s_swscr);
    if (m[SW_ON] == 1 && page == WC_PAGE) {
        if (m[SW_FACE] < WP_N) sw_put(s_wc[m[SW_FACE]], x, y, 0, 0);
    } else if (m[SW_ON] == 1) {
        const int gy = y + SW_FOOT - SW_BODY, nx = x + m[SW_NX] - 128, fx = x + m[SW_FX] - 128;
        sw_put(s_sw[SP_LEG], fx, gy - m[SW_FY], r, 1);
        sw_put(s_sw[SP_FAR], fx, gy - m[SW_FY], r, 1);
        sw_put(s_sw[SP_HEAD], x, y, r, 0);
        sw_put(s_sw[SP_FACE + m[SW_FACE] % 6], x, y, r, 0);
        if (m[SW_GLASS] < 3) sw_put(s_sw[SP_GLASS + m[SW_GLASS]], x, y, r, 0);
        sw_put(s_sw[SP_LEG], nx, gy - m[SW_NY], r, 0);
        sw_put(s_sw[SP_NEAR], nx, gy - m[SW_NY], r, 0);
    }
    skull_show(k, page, m[SW_LIT] >> 1 & 1);
    if (m[SW_ON] == 2) m[SW_ON] = 0;                     /* (gone: the room as it was) */
}
static void sw_place(int x, int y) { uint8_t *m = en_stage_ram(); m[SW_XL] = (uint8_t)(x + 256); m[SW_XH] = (uint8_t)((x + 256) >> 8); m[SW_Y] = (uint8_t)(y + 112); }
static void sw_stand(int lead)                           /* both feet down; lead: the far one is ahead */
{
    uint8_t *m = en_stage_ram();
    const int d = m[SW_DIR] ? 1 : -1, f = lead ? SW_FEET / 2 : -SW_FEET / 2;
    m[SW_NX] = (uint8_t)(128 + d * (-34 - f)); m[SW_FX] = (uint8_t)(128 + d * (19 + f));
    m[SW_NY] = m[SW_FY] = 0;
}
/* frame t of a walk whose steps take `len`; how far the body has come. The near foot begins, as it is the one behind then */
static int sw_walk(int t, int len)
{
    uint8_t *m = en_stage_ram();
    const int d = m[SW_DIR] ? 1 : -1, n = t / len, u = t % len, go = 2 * SW_FEET / 2 * u / len, far_ = n & 1, up = sine(u, 2 * len) * 14 / 256;
    m[SW_NX] = (uint8_t)(128 + d * (-34 + (far_ ? 6 - go : go - 6)));
    m[SW_FX] = (uint8_t)(128 + d * (19 + (far_ ? go - 6 : 6 - go)));
    m[SW_NY] = (uint8_t)(far_ ? 0 : up); m[SW_FY] = (uint8_t)(far_ ? up : 0);
    if (u == len - 1) { SOUND(0x35); }
    return SW_FEET * n + go;
}
enum { SU_WAIT, SU_ENTER, SU_BAR, SU_CROUCH, SU_HOP, SU_SLOW, SU_FAST, SU_LEAP, SU_GONE, SU_DROP, SU_SETTLE, SU_BEATEN };
static int sw_over(void) { return en_slot_kind(8) != T_STRIDER || R(O_PHASE + 8) == SU_BEATEN; }
static void sw_little(const Obj *o, int x, int y, int dir)
{
    int n = 0;
    for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) n += en_slot_kind(s) == T_LITTLE;
    if (n >= 2) return;
    const int s = en_spawn(o->stage, T_LITTLE, SW_PAGE * 256 + (x < 16 ? 16 : x > 240 ? 240 : x), y < 16 ? 16 : y, dir);
    if (s >= 0) { en_set_speed(s, dir ? 0x300 : -0x300, -0x300); SOUND(0x25); }
}
/* aux: where its walk began (x / 2 + 64), or how many hops; vx: 1 it walks this time, 0 it hops */
static void ai_strider(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (b4w_moved_now(o)) { o->cls = 0; return; }
    const int t = o->timer, d = m[SW_DIR] ? 1 : -1;
    int next = -1, x = (m[SW_XL] | m[SW_XH] << 8) - 256, y = m[SW_Y] - 112;
    o->right = 1;
    if (o->phase == SU_WAIT) {
        o->cls = 0; o->hidden = 1;
        if (R(0x56) || R(0x57) != SW_PAGE || R(0x46F) != SW_PAGE || !still7()) { o->timer = 0; return; }
        b2w_lock_input(1);
        if (++o->timer < 30) return;
        SOUND(0x0C);
        o->phase = SU_ENTER; o->timer = 0; o->vx = 0; o->aux = 0;
        m[SW_ON] = 1; m[SW_DIR] = m[SW_FACE] = m[SW_GLASS] = m[SW_LIT] = m[SW_HELD] = 0;
        sw_place(296, SW_BODY); sw_stand(1);
        o->slot = b4w_to_slot8(o->slot);
        return;
    }
    if (o->hp > 0x7F) o->hp -= 0x100;                    /* (the bar's byte: $FF empty) */
    if (o->phase <= SU_BAR) b2w_lock_input(1);
    m[SW_LIT] = m[SW_LIT] ? m[SW_LIT] - 1 : 0;
    const int seen = x > 12 && x < 244 && y > 20;
    o->hidden = 1; o->cls = 0;
    o->x = (SW_PAGE * 256 + (x < 8 ? 8 : x > 247 ? 247 : x)) << 8; o->y = (y < 8 ? 8 : y > 180 ? 180 : y) << 8;
    if (o->phase > SU_BAR && o->phase < SU_BEATEN && seen) {
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        const int hit = en_boss_hits(o);
        if (hit) { W(0x0640, 60); m[SW_LIT] = 24; }
        if (hit == 2) { o->fate = 0; o->hp = -1; o->phase = SU_BEATEN; o->timer = 0; m[SW_GLASS] = 3; return; }
    } else W(O_INBOX + o->slot, 0);
    m[SW_FACE] = (uint8_t)(m[SW_LIT] ? 4 : clock7() / 16 % 2);
    switch (o->phase) {
    case SU_ENTER:                                       /* eight steps of 45 frames, two at a time: 296 to 200 */
        x = 296 - 24 * o->aux - sw_walk(t, 45);
        if (t >= 89) { x = 272 - 24 * o->aux; if (++o->aux >= 4) next = SU_SETTLE; else { sw_place(x, y); o->timer = 0; return; } }
        break;
    case SU_SETTLE:                                      /* the glass opens, the bar fills */
        if (t % 6 == 5 && m[SW_GLASS] < 3) ++m[SW_GLASS];
        if (!t) sw_stand(1);
        if (t > 40) { b4w_start_bar(o); next = SU_BAR; }
        break;
    case SU_BAR: if (b4w_fill_bar(o, t)) { next = SU_CROUCH; o->aux = 0; o->vx = 0; b2w_lock_input(0); } break;
    case SU_CROUCH:                                      /* down 12 px, then the hop */
        if (!t) sw_stand(o->aux & 1);
        y = SW_BODY + (t < 12 ? t : 24 - t) * 2 / 3;
        if (t >= 22) { next = SU_HOP; SOUND(0x25); y = SW_BODY; }
        break;
    case SU_HOP: {                                       /* 36 frames, 20 px up and 36 or 54 on; every third one long and high */
        const int big = o->aux % 3 == 2, len = big ? 48 : 36, u = t + 1;
        y = SW_BODY - (big ? 44 : 22) * 4 * u * (len - u) / (len * len);
        x += d * (big ? 2 : 1 + (t & 1));
        if (u >= len) {
            y = SW_BODY; SOUND(0x35); ++o->aux;
            next = (d > 0 ? x > 216 : x < 40) ? SU_LEAP : SU_CROUCH;
        }
        break;
    }
    case SU_SLOW:                                        /* two steps of 90 frames; a little one at the start of each */
        if (t == 10) sw_little(o, x, y - 30, d > 0);
        if (t == 100) sw_little(o, x, y - 30, d < 0);
        x = 2 * o->aux - 128 + d * sw_walk(t, 90);
        if (t >= 179) { next = SU_FAST; o->aux = (uint8_t)((x + d + 128) / 2); }
        break;
    case SU_FAST: {                                      /* two steps of 30 at a time (a timer is a byte) */
        x = 2 * o->aux - 128 + d * sw_walk(t, 30);
        if (t >= 59) {
            x = 2 * o->aux - 128 + d * 2 * SW_FEET; o->aux = (uint8_t)((x + 128) / 2);
            if (d > 0 ? x > 216 : x < 40) { next = SU_LEAP; sw_stand(0); } else next = SU_FAST;
        }
        break;
    }
    case SU_LEAP:
        if (t < 20) y = SW_BODY + (t < 10 ? t : 20 - t);
        else { if (t == 20) SOUND(0x25); y -= 8; if (y < -100) next = SU_GONE; }
        break;
    case SU_GONE:                                        /* it comes down on the side where he is not */
        m[SW_GLASS] = 3;
        if (t == 0) { x = 128; y = -104; }
        if (t >= 60) {
            int a, b;
            en_player_pos(&a, &b);
            m[SW_DIR] = (a & 255) > 128;
            x = m[SW_DIR] ? 44 : 212; y = -104;
            o->vx = !o->vx;
            sw_stand(0);
            next = SU_DROP;
        }
        break;
    case SU_DROP:
        y += 8;
        if (y >= SW_BODY) { y = SW_BODY; SOUND(0x35); next = o->vx ? SU_SLOW : SU_CROUCH; o->aux = o->vx ? (uint8_t)((x + 128) / 2) : 0; }
        break;
    default:                                             /* beaten: he goes on to the capsule */
        b2w_lock_input(1);
        m[SW_LIT] = (uint8_t)t;
        if (y < SW_BODY) y += 4;
        if (t % 8 == 0 && t < 130) {
            const int a = x - 30 + t * 37 % 60, q = en_spawn(o->stage, T_LITTLE, SW_PAGE * 256 + (a < 10 ? 10 : a > 245 ? 245 : a), 90 + t * 23 % 80, 0);
            if (q >= 0) W(O_PHASE + q, 9);
        }
        if (t == 140) m[SW_ON] = 2;
        if (t >= 170) { b2w_lock_input(0); W(0x0642, 0); o->fate = 4; mm6_wily7_warp(o->stage, WC_PAGE, 48, SW_FLOOR - 12); }
    }
    if (o->phase == SU_BAR && next == SU_CROUCH)
        for (int i = 0; i < 2; ++i) { const int s = en_spawn(o->stage, T_FOOT, SW_PAGE * 256 + 200, 180, 0); if (s >= 0) W(O_AUX + s, i); }
    sw_place(x, y);
    if (next >= 0) { o->phase = next; o->timer = 0; } else ++o->timer;
}
static void ai_foot(Obj *o)                              /* what hurts of a leg; aux 1: the far one */
{
    const uint8_t *m = en_stage_ram();
    o->hidden = 1; o->cls = 0;
    if (sw_over()) { o->fate = 5; return; }
    const int x = (m[SW_XL] | m[SW_XH] << 8) - 256 + m[o->aux ? SW_FX : SW_NX] - 128, y = m[SW_Y] - 112 + SW_FLOOR - 16 - SW_BODY - m[o->aux ? SW_FY : SW_NY];
    if (x < 6 || x > 249 || y < 16) return;
    o->x = (SW_PAGE * 256 + x) << 8; o->y = (y > 200 ? 200 : y) << 8;
    o->cls = (uint8_t)(0xD0 | o->kd->contact); o->hitbox = (uint8_t)en_hitbox(22, 28);
}
/* A little skull. phase 0 thrown out, 1 walks at him, 9 an explosion of the machine's */
static void ai_little(Obj *o)
{
    if (o->phase == 9) { o->cls = 0; o->hidden = 1; SOUND(0x35); o->fate = 5; return; }
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    if (sw_over()) { o->fate = 3; return; }
    if (en_take_hits(o) == 2) return;
    const int x = px(o->x) & 255;
    if (!o->phase) {
        en_hold(o, 8);
        o->vy += 0x30;
        if ((x < 20 && o->vx < 0) || (x > 235 && o->vx > 0)) o->vx = 0;
        en_move_free(o);
        if (o->vy > 0 && px(o->y) >= SW_FLOOR - 11) { o->y = (SW_FLOOR - 11) << 8; o->phase = 1; o->timer = 0; o->vx = o->vy = 0; SOUND(0x35); }
        return;
    }
    const int t = o->timer;
    o->timer = (uint8_t)(t + 1 > 239 ? 40 : t + 1);
    if (t < 40) { en_hold(o, 8 + (t < 6)); if (t == 39) o->right = dist_x(o) > 0; return; }
    en_hold(o, t / 5 % 8);
    if (t == 40) o->right = dist_x(o) > 0;
    o->x += o->right ? 0x100 : -0x100;
    if ((px(o->x) & 255) < 16) o->right = 1;
    if ((px(o->x) & 255) > 239) o->right = 0;
}

/* ---- the capsule ------------------------------------------------------------- */
enum { WC_WAIT, WC_COME, WC_BAR, WC_FIRE, WC_GO, WC_AWAY, WC_BEATEN };
static int wc_over(void) { return en_slot_kind(8) != T_WILYCAP || R(O_PHASE + 8) == WC_BEATEN; }
static void ai_wilycap(Obj *o)                           /* aux: the place it was at last; vx: it has its bar */
{
    static const uint8_t at[5][2] = {{128, 64}, {216, 72}, {40, 40}, {40, 144}, {104, 72}}, cape[6] = {9, 8, 7, 6, 5, 10};
    uint8_t *m = en_stage_ram();
    if (b4w_moved_now(o)) { o->cls = 0; return; }
    const int t = o->timer, x = at[o->aux % 5][0], y = at[o->aux % 5][1];
    int next = -1;
    o->right = 1; o->hidden = 1;
    if (o->phase == WC_WAIT) {
        o->cls = 0;
        if (R(0x56) || R(0x57) != WC_PAGE || R(0x46F) != WC_PAGE || !still7()) { o->timer = 0; return; }
        b2w_lock_input(1);
        if (++o->timer < 30) return;
        o->phase = WC_COME; o->timer = 0; o->aux = 0; o->vx = 0;
        m[SW_LIT] = m[SW_HELD] = 0; m[SW_ON] = 0;
        SOUND(0x0C);
        o->slot = b4w_to_slot8(o->slot);
        return;
    }
    if (o->hp > 0x7F) o->hp -= 0x100;
    if (o->phase <= WC_BAR && !o->vx) b2w_lock_input(1);
    m[SW_LIT] = m[SW_LIT] ? m[SW_LIT] - 1 : 0;
    o->cls = 0;
    o->x = (WC_PAGE * 256 + x) << 8; o->y = y << 8;
    if (o->phase == WC_FIRE || (o->phase == WC_COME && t > 24 && o->vx)) {
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        const int hit = en_boss_hits(o);
        if (hit) { W(0x0640, 60); m[SW_LIT] = 24; }
        if (hit == 2) { o->fate = 0; o->hp = -1; o->phase = WC_BEATEN; o->timer = 0; m[SW_ON] = 1; return; }
    } else W(O_INBOX + o->slot, 0);
    switch (o->phase) {
    case WC_COME:
        if (!t) { m[SW_ON] = 1; SOUND(0x27); }
        sw_place(x, y);
        m[SW_FACE] = (uint8_t)(t < 30 ? cape[t / 5] : clock7() / 3 % 2);
        if (t >= 60) { if (o->vx) next = WC_FIRE; else { b4w_start_bar(o); next = WC_BAR; } }
        break;
    case WC_BAR:
        m[SW_FACE] = (uint8_t)(clock7() / 3 % 2);
        if (b4w_fill_bar(o, t)) { next = WC_GO; o->vx = 1; b2w_lock_input(0); }
        break;
    case WC_FIRE:
        m[SW_FACE] = (uint8_t)(t < 30 ? t & 2 ? 3 : 4 : clock7() / 3 % 2);
        if (t == 30) {
            SOUND(0x3B);
            for (int i = 0; i < 4; ++i) {
                const int s = en_spawn(o->stage, T_ORB, WC_PAGE * 256 + x, y, 0);
                if (s < 0) continue;
                W(O_AUX + s, (i + o->aux) % 4 | i << 4);
                en_set_speed(s, i & 1 ? 0x380 : -0x380, i & 2 ? 0x380 : -0x380);
            }
        }
        if (t >= 72) next = WC_GO;
        break;
    case WC_GO:
        m[SW_FACE] = (uint8_t)cape[5 - (t / 5 > 5 ? 5 : t / 5)];
        if (t == 0) SOUND(0x27);
        if (t >= 29) { next = WC_AWAY; m[SW_ON] = 2; }
        break;
    case WC_AWAY:
        if (t >= 110) {
            int a, b;
            en_player_pos(&a, &b);
            const int n = 1 + ((clock7() ^ a ^ o->hp * 5) & 3);
            o->aux = (uint8_t)(n == o->aux ? 1 + n % 4 : n);
            next = WC_COME;
        }
        break;
    default:
        m[SW_LIT] = (uint8_t)(t < 100 ? t : 0);
        m[SW_FACE] = 4;
        if (t % 8 == 0 && t < 110) { const int q = en_spawn(o->stage, T_ORB, WC_PAGE * 256 + x - 28 + t * 37 % 56, y - 28 + t * 23 % 56, 0); if (q >= 0) W(O_PHASE + q, 9); }
        if (t >= 116) { m[SW_ON] = 2; W(0x0642, 0); o->fate = 4; mm6_wily7_boss_down(o->stage, 180); }
    }
    if (next >= 0) { o->phase = next; o->timer = 0; } else ++o->timer;
}
/* An orb. aux: 0 and 3 fire, 1 ice, 2 lightning. phase 0 out, 1 waits, 2 at him, 3 waits, 4 at him and away; 9 an explosion of the capsule's */
static void ai_orb(Obj *o)
{
    const int kind = o->aux & 3, t = o->timer++;
    if (o->phase == 9) { o->cls = 0; o->hidden = 1; SOUND(0x35); o->fate = 5; return; }
    en_hold(o, (kind == 3 ? 0 : kind) * 3 + clock7() / 2 % 3);
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    if (wc_over()) { o->fate = 5; return; }
    o->right = 1;
    if (kind == 1 || kind == 2) {                        /* these hold him: nothing is taken from his energy */
        const int dx = dist_x(o), dy = dist_y(o);
        o->cls = 0;
        if (dx > -12 && dx < 12 && dy > -16 && dy < 16 && !en_stage_ram()[SW_HELD] && !R(0xA2) && en_player_placed()) {
            const int s = en_spawn(o->stage, T_HELD, px(o->x) + dx, px(o->y) + dy, 0);
            if (s >= 0) { W(O_AUX + s, kind); en_stage_ram()[SW_HELD] = 90; }
            SOUND(0x3B);
            o->fate = 5;
            return;
        }
    }
    static const uint8_t len[5] = {20, 15, 15, 16, 250};
    if (o->phase == 0 && ((px(o->y) < 12 && o->vy < 0) || (px(o->y) > 180 && o->vy > 0))) o->vy = 0;
    if (o->phase == 0 && (((px(o->x) & 255) < 12 && o->vx < 0) || ((px(o->x) & 255) > 243 && o->vx > 0))) o->vx = 0;
    if (o->phase != 1 && o->phase != 3) en_move_free(o);
    if ((px(o->x) >> 8) != WC_PAGE || (px(o->x) & 255) < 5 || (px(o->x) & 255) > 250 || px(o->y) < 6 || px(o->y) > 200) { o->fate = 5; return; }
    if (t + 1 < len[o->phase]) return;
    o->phase++; o->timer = 0;
    if (o->phase == 5) { o->fate = 5; return; }
    if (o->phase == 2 || o->phase == 4) {
        const int dx = dist_x(o), dy = dist_y(o), a = abs(dx), b = abs(dy), n = a > b ? a + b * 3 / 8 : b + a * 3 / 8;
        o->vx = 0x480 * dx / (n ? n : 1); o->vy = 0x480 * dy / (n ? n : 1);
        SOUND(0x25);
    }
}
/* He is held: in ice (aux 1), or stunned. As ai_block */
static void ai_held(Obj *o)
{
    uint8_t *m = en_stage_ram();
    o->cls = 0;
    en_hold(o, 0);
    o->hidden = o->aux != 1;
    o->x = en_get_x(0); o->y = en_get_y(0) - (2 << 8);
    const int alive = R(O_TYPE) && R(O_HP) && !(R(O_HP) & 0x80), last = !alive || m[SW_HELD] <= 1 || R(0xA2) || wc_over();
    if (!last) mm6_coop_mute();
    W(0x42, 0); W(0x43, 0); W(0x9A, 0);
    if (last) { m[SW_HELD] = 0; o->fate = 5; SOUND(0x35); return; }
    W(0x40, 0); W(0x41, 0); W(0x99, 0); W(0x9E, 0);
    --m[SW_HELD];
}
