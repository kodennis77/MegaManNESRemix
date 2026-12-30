/* [MM7] The guard of Wily 3, a flying demon mask (MM7's enemy 87), included by mm6_enemies7x.c. MM7 has its face on the second layer (room 60 of the back map,
 * palette 2) and its two drums, eyes and flame as sprites. Here all of that is background, made anew every frame in its room (page MK_PAGE, which stands
 * still), at two thirds of its size, as the turtle (mm6_turtle7.h). Sprites are its rockets, the bomb and the ray.
 *
 * In MM7 it chases him along a hall without an end, a pixel a frame, and who stops falls back to it. Here the hall stands still and its floor runs instead:
 * a belt to the left, whose picture moves. As measured: it falls down on him, rises, fires rockets high and low, looks at him (a thin line) and burns that
 * place with a ray, rushes forward, opens its drums and throws a bomb with a skull on it. Ours: how many of each, and when. */
enum { MK_PAGE = 35, MK_X0 = 62, MK_X1 = 158, MK_Y0 = 112, MK_FLOOR = 192, MK_TOP = 70 };
enum { MK_ON = 8, MK_X, MK_Y, MK_DRUM, MK_EYES, MK_LIT, MK_TARGET };   /* stage RAM: on; its place (y + 70); how far the drums are open; the eyes glow; hit; the ray's angle */
enum { MP_BODY, MP_LEFT, MP_RIGHT = 5, MP_EYES = 9, MP_FLAME = 11, MP_N = 14 };
enum { RAYS = 9, RAY_H = 100 };                          /* the ray's angles; from its eyes to the floor */
static int ray_dx(int i) { return -39 + 25 * i; }        /* how far from the eyes it meets the floor */
static uint8_t s_mk[MP_N][CANVAS][CANVAS];               /* at two thirds, as C_; its middle at MID */
static uint8_t s_mkscr[240][256];
static int mask_build(int s)
{
    static const uint8_t frame[MP_N] = {0, 0, 3, 5, 7, 8, 11, 13, 15, 22, 24, 16, 17, 19};
    static uint8_t c[CANVAS][CANVAS];
    uint8_t rgb[48], px_[256];
    uint16_t block[16][16];
    if (!mm6x7_open(mm6x7_look(s)->stage) || !mm6x7_room_at(60, block)) return 0;
    const uint8_t *pal = mm6x7_rgb(2);
    memset(c, 0, sizeof c);
    for (int i = 0; i < 256; ++i) {
        if (!mm6x7_block(block[i / 16][i % 16], px_)) continue;
        for (int j = 0; j < 256; ++j) {
            const int x = MID + i % 16 * 16 + j % 16 - 88, y = MID + i / 16 * 16 + j / 16 - 107;
            if (px_[j] && x >= 0 && x < CANVAS && y >= 0 && y < CANVAS) c[y][x] = rex_class(pal + 3 * px_[j]);
        }
    }
    two_thirds(c, 0);
    memcpy(s_mk[MP_BODY], c, sizeof c);
    if (!mm6x7_colours(0xAA, rgb) || !load_block(0x75)) return 0;
    for (int i = 1; i < MP_N; ++i) {
        memset(c, 0, sizeof c);
        if (!draw_set(0x7A, frame[i], 0, c)) return 0;
        two_thirds(c, 0);
        for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) { const int v = c[y][x]; s_mk[i][y][x] = !v ? 0 : i >= MP_FLAME ? C_WHITE : rex_class(rgb + 3 * v); }
    }
    return place(s, T_MASK, 0, MK_PAGE, 200, 40) && need(s, T_MROCKET, MK_PAGE) && need(s, T_SKULL, MK_PAGE) && need(s, T_RAY, MK_PAGE);
}
static void ray_draw(int i, uint8_t c[CANVAS][CANVAS])   /* 0-8 the thin line, 9-17 the ray; its middle is the object's place */
{
    const int dx = ray_dx(i % RAYS), wide = i >= RAYS ? 5 : 1, n = 2 * (abs(dx) > RAY_H ? abs(dx) : RAY_H);
    uint8_t rgb[48];
    int white = 1;
    memset(c, 0, CANVAS * CANVAS);
    if (mm6x7_colours(0xAA, rgb)) for (int q = 2; q < 16; ++q) if (rgb[3 * q] + rgb[3 * q + 1] + rgb[3 * q + 2] > rgb[3 * white] + rgb[3 * white + 1] + rgb[3 * white + 2]) white = q;
    for (int j = 0; j <= n; ++j) {
        const int x = MID - dx / 2 + dx * j / n, y = MID - RAY_H / 2 + RAY_H * j / n;
        for (int b = 0; b < wide; ++b) for (int a = 0; a < wide; ++a) {
            const int u = x + a - wide / 2, v = y + b - wide / 2;
            if (u >= 0 && u < CANVAS && v >= 0 && v < CANVAS && (wide > 1 || j / 6 % 2)) c[v][u] = (uint8_t)white;
        }
    }
}
static void mk_put(int part, int x, int y)
{
    for (int j = 0; j < CANVAS; ++j) for (int i = 0; i < CANVAS; ++i) {
        const int v = s_mk[part][j][i], a = x + i - MID, b = y + j - MID;
        if (v && a >= 0 && a < 256 && b >= 0 && b < MK_FLOOR) s_mkscr[b][a] = (uint8_t)v;
    }
}
/* the rows of the room: grey, the hall's two, red and gold */
static const struct { uint8_t to[C_KINDS], cost[C_KINDS]; } k_mkrow[3] = {
    {{0, 0, 0, 1, 3, 2, 1, 3, 1, 2, 1}, {0, 0, 1, 6, 0, 0, 0, 7, 6, 4, 4}},
    {{0}, {0}},
    {{0, 0, 1, 1, 3, 3, 0, 2, 1, 2, 1}, {0, 0, 1, 0, 0, 4, 5, 0, 1, 4, 4}},
};
static void mask_draw(int k)
{
    static uint8_t tiles[13 * 16][4], rows[13 * 16];
    uint8_t *m = en_stage_ram();
    size_t len = 0;
    const uint8_t *chr = cyc_chr_ram(&len);
    const int s = MM6X_X9_MM7 + idx(k);
    if (cyc_mod_isolated() || !chr) return;
    if (R(0x57) != MK_PAGE || CAM_X != MK_PAGE * 256) { m[MK_ON] = 0; return; }
    if (R(0x51) || R(0x0698) || !mm6x9_bt_begin(s, MK_PAGE * 256)) return;
    static const uint8_t red[2][3] = {{0x16, 0x27, 0x30}, {0x27, 0x30, 0x30}};
    for (int i = 0; i < 3; ++i) { const int v = red[m[MK_LIT] >> 1 & 1][i]; if (R(0x0369 + i) != v) { W(0x0369 + i, v); W(0x46, 1); } }
    const int x = m[MK_X], y = m[MK_Y] - MK_TOP, drum = m[MK_DRUM] & 3, run = clock7() / 2 & 15;
    memset(s_mkscr, 0, sizeof s_mkscr);
    if (m[MK_ON] == 1) {
        mk_put(MP_FLAME + clock7() / 3 % 3, x, y);
        mk_put(MP_BODY, x, y);
        mk_put(MP_EYES + (m[MK_EYES] & 1), x, y);
        mk_put(MP_LEFT + drum, x, y);
        mk_put(MP_RIGHT + drum, x, y);
    }
    for (int near_ = 0; near_ <= 14; near_ += 2) {       /* more tiles than there are: small differences go */
        mm6x9_bt_near(near_);
        for (int c = 0; c < 13 * 16; ++c) {
            const int x0 = (c & 15) * 16, y0 = (c >> 4) * 16;
            uint8_t v[256], own;
            int cnt[C_KINDS] = {0}, best = 0, least = 1 << 30;
            if (mm6x9_cell(s, MK_PAGE, c & 15, c >> 4, tiles[c], &own) < 0) return;
            rows[c] = own;
            if (c >= 12 * 16) {                          /* the floor runs to the left */
                for (int i = 0; i < 256; ++i) {
                    const int a = ((i & 15) + run) & 15;
                    const uint8_t *g = chr + tiles[c][(i >> 7) * 2 + (a >> 3)] * 16 + (i >> 4 & 7);
                    v[i] = (uint8_t)((g[0] >> (7 - (a & 7)) & 1) | (g[8] >> (7 - (a & 7)) & 1) << 1);
                }
                mm6x9_bt_cell(v, tiles[c]);
                continue;
            }
            for (int i = 0; i < 256; ++i) ++cnt[s_mkscr[y0 + (i >> 4)][x0 + (i & 15)]];
            if (cnt[0] == 256) continue;
            for (int r = 0; r < 3; r += 2) {
                int cost = 0;
                for (int q = 1; q < C_KINDS; ++q) cost += cnt[q] * k_mkrow[r].cost[q];
                if (cost < least) { least = cost; best = r; }
            }
            for (int i = 0; i < 256; ++i) v[i] = k_mkrow[best].to[s_mkscr[y0 + (i >> 4)][x0 + (i & 15)]];   /* (the hall behind it: black) */
            mm6x9_bt_cell(v, tiles[c]);
            rows[c] = (uint8_t)best;
        }
        if (!mm6x9_bt_lost()) break;
    }
    for (int c = 0; c < 13 * 16; ++c) en_put_cell(MK_PAGE * 256 + (c & 15) * 16, (c >> 4) * 16, tiles[c], rows[c]);
    mm6x9_bt_end("the mask");
    if (m[MK_ON] == 2) m[MK_ON] = 0;
}
enum { MU_WAIT, MU_COME, MU_UP, MU_BAR, MU_ROCKETS, MU_LOOK, MU_RUSH, MU_THROW, MU_BACK, MU_BEATEN };
static int mk_over(void) { return en_slot_kind(8) != T_MASK || R(O_PHASE + 8) == MU_BEATEN; }
static void ai_mask(Obj *o)                              /* aux: its looks */
{
    uint8_t *m = en_stage_ram();
    if (b4w_moved_now(o)) { o->cls = 0; return; }
    const int t = o->timer;
    int next = -1, x = m[MK_X], y = m[MK_Y] - MK_TOP, a, b;
    en_player_pos(&a, &b); a &= 255;
    o->right = 1;
    if (o->phase == MU_WAIT) {
        o->cls = 0; o->hidden = 1;
        if (R(0x56) || R(0x57) != MK_PAGE || R(0x46F) != MK_PAGE || !still7()) { o->timer = 0; return; }
        b2w_lock_input(1);
        if (++o->timer < 30) return;
        SOUND(0x0C);
        o->phase = MU_COME; o->timer = 0; o->aux = 0;
        m[MK_ON] = 1; m[MK_X] = MK_X0; m[MK_Y] = MK_TOP - 60; m[MK_DRUM] = m[MK_EYES] = m[MK_LIT] = 0;
        o->slot = b4w_to_slot8(o->slot);
        return;
    }
    if (o->hp > 0x7F) o->hp -= 0x100;                    /* (the bar's byte: $FF empty) */
    if (o->phase <= MU_BAR) b2w_lock_input(1);
    m[MK_LIT] = m[MK_LIT] ? m[MK_LIT] - 1 : 0;
    o->hidden = 1; o->cls = 0;
    o->x = (MK_PAGE * 256 + x) << 8; o->y = (y < 8 ? 8 : y) << 8;
    if (o->phase > MU_BAR && o->phase < MU_BEATEN) {
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        const int hit = en_boss_hits(o);
        if (hit) { W(0x0640, 60); m[MK_LIT] = 24; }
        if (hit == 2) { o->fate = 0; o->hp = -1; o->phase = MU_BEATEN; o->timer = 0; return; }
        y = MK_Y0 + sine(clock7() % 80, 80) * 3 / 256;
    } else W(O_INBOX + o->slot, 0);
    switch (o->phase) {
    case MU_COME: y += 4; if (y >= 144) { y = 144; SOUND(0x35); next = MU_UP; } break;
    case MU_UP: if (t > 20) --y; if (y <= MK_Y0) { y = MK_Y0; b4w_start_bar(o); next = MU_BAR; } break;
    case MU_BAR: if (b4w_fill_bar(o, t)) { next = MU_ROCKETS; b2w_lock_input(0); } break;
    case MU_ROCKETS: {                                   /* six, 56 frames apart: under a jump or over his head */
        static const uint8_t low[6] = {1, 0, 1, 1, 0, 1};
        if (t == 24) {
            const int s = en_spawn(o->stage, T_MROCKET, MK_PAGE * 256 + x + 30, y + 24, 0);
            SOUND(0x3B);
            if (s >= 0) { W(O_AUX + s, low[o->aux % 6]); en_set_speed(s, 0x2E0, 0); }
        }
        if (t >= 55) { if (++o->aux >= 6) { next = MU_LOOK; o->aux = 0; } else { o->timer = 0; m[MK_X] = (uint8_t)x; m[MK_Y] = (uint8_t)(y + MK_TOP); return; } }
        break;
    }
    case MU_LOOK:                                        /* where he stands now is where it burns 44 frames later */
        m[MK_EYES] = t < 60;
        if (t == 10) {
            int i = (a - (x + 6) + 39 + 12) / 25;
            i = i < 0 ? 0 : i >= RAYS ? RAYS - 1 : i;
            m[MK_TARGET] = (uint8_t)i;
            for (int q = 0; q < 2; ++q) {
                const int s = en_spawn(o->stage, T_RAY, MK_PAGE * 256 + x + 6 + ray_dx(i) / 2, MK_FLOOR - RAY_H / 2, 0);
                if (s >= 0) { W(O_AUX + s, i); W(O_PHASE + s, q + 1); }
            }
            SOUND(0x25);
        }
        if (t >= 84) { if (++o->aux >= 3) { next = MU_RUSH; o->aux = 0; } else { o->timer = 0; m[MK_X] = (uint8_t)x; m[MK_Y] = (uint8_t)(y + MK_TOP); return; } }
        break;
    case MU_RUSH:
        if (!t) SOUND(0x27);
        x += t < 8 ? 1 : 3;
        if (x >= MK_X1) { x = MK_X1; next = MU_THROW; }
        break;
    case MU_THROW: {
        const int u = t % 70;
        m[MK_DRUM] = (uint8_t)(u < 8 ? 0 : u < 14 ? 1 : u < 24 ? 2 : u < 34 ? 3 : u < 50 ? 2 : u < 56 ? 1 : 0);
        if (u == 34) {
            const int s = en_spawn(o->stage, T_SKULL, MK_PAGE * 256 + x + (t < 70 ? 22 : -24), y - 16, 0), from = x + (t < 70 ? 22 : -24);
            SOUND(0x25);
            if (s >= 0) en_set_speed(s, (a - from) * 256 / 44, -0x180);
        }
        if (t >= 140) { m[MK_DRUM] = 0; next = MU_BACK; }
        break;
    }
    case MU_BACK: x -= 1; if (x <= MK_X0) { x = MK_X0; next = MU_ROCKETS; } break;
    default:
        b2w_lock_input(0);
        m[MK_LIT] = (uint8_t)t;
        if (t % 8 == 0 && t < 120) { const int q = en_spawn(o->stage, T_SKULL, MK_PAGE * 256 + x - 36 + t * 37 % 72, y - 40 + t * 23 % 80, 0); if (q >= 0) W(O_PHASE + q, 2); }
        if (t > 40 && t % 3 == 0 && y < 150) ++y;
        if (t >= 128) { m[MK_ON] = 2; W(0x0642, 0); o->fate = 4; mm6_wily7_boss_down(o->stage, 180); }
    }
    m[MK_X] = (uint8_t)x; m[MK_Y] = (uint8_t)(y + MK_TOP);
    if (next >= 0) { o->phase = next; o->timer = 0; } else ++o->timer;
}
static void ai_mrocket(Obj *o)                           /* aux: a low one */
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    if (mk_over()) { o->fate = 2; return; }
    if (en_take_hits(o) == 2) return;
    o->right = 1;
    en_hold(o, o->timer++ / 2 % 2);
    o->vy = o->aux && px(o->y) < 176 ? 0x240 : 0;
    en_move_free(o);
    if ((px(o->x) >> 8) != MK_PAGE || (px(o->x) & 255) > 248) o->fate = 5;
}
static void ai_skull(Obj *o)                             /* the bomb; phase 1: it has burst; 2: an explosion of the mask's */
{
    if (o->phase == 2) { o->cls = 0; o->hidden = 1; SOUND(0x35); o->fate = 5; return; }
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    if (mk_over()) { o->fate = 2; return; }
    if (o->phase == 1) { o->hidden = 1; o->hitbox = (uint8_t)en_hitbox(36, 36); if (++o->timer > 4) o->fate = 3; return; }
    en_hold(o, o->timer++ / 3 % 7);
    o->vy += 0x18;
    en_move_free(o);
    if (px(o->y) >= MK_FLOOR - 10) { o->y = (MK_FLOOR - 10) << 8; o->phase = 1; o->timer = 0; SOUND(0x35); }
    if ((px(o->x) >> 8) != MK_PAGE) o->fate = 2;
}
static void ai_ray(Obj *o)                               /* aux: its angle. phase 1 its picture, 2 what hurts: where it is as high as he is */
{
    const int t = o->timer++, on = t >= 44;
    int a, b;
    o->cls = 0;
    if (mk_over() || t >= 60) { o->fate = 2; o->cls = 0; return; }
    if (o->phase == 1) { if (t == 44) SOUND(0x3B); o->hidden = t < 44 && t % 4 > 2; en_hold(o, (on ? RAYS : 0) + o->aux % RAYS); return; }
    o->hidden = 1;
    if (!on) return;
    en_player_pos(&a, &b);
    const int ex = en_stage_ram()[MK_X] + 6, h = b - (MK_FLOOR - RAY_H);
    if (h < 0) return;
    o->x = (MK_PAGE * 256 + ex + ray_dx(o->aux % RAYS) * (h > RAY_H ? RAY_H : h) / RAY_H) << 8; o->y = b << 8;
    o->cls = (uint8_t)(0xD0 | o->kd->contact); o->hitbox = (uint8_t)en_hitbox(8, 16);
}
