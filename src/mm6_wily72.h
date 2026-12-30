/* [MM7] Wily's castle, stage 2 (mm6_enemies7x.c includes it). Measured in the running original; what is ours is said where it is. */
/* ---- the tower's blocks that spit fire --------------------------------------- *
 * Class 0, type 13 of MM7's list, on pages 15-17 and 20; the sub-type: bits 2, 3 when it begins, bit 4 to the side, bit 7 to the left or down.
 * 52 + 48 n frames after it comes into view its first flame, then one every 211; one lamp is yellow for 32 frames before it, for the last 16 all are red and
 * blink. In MM7 a block comes into view as the picture climbs; here all of a room's do as he comes in. The flame is drawn into the background, with the
 * vents' picture from Turbo Man's stage (MM7 has the same one there); the lamps are sprites. */
enum { W2_PAGE = 2, W2_CLOCK = 3, W2_IN = 5, W2_TOP = 6, W2_OVER = 7, W2_BASS = 10 };                      /* stage RAM: the page the clock is of; 3-4 its frames */
enum { JETS = 24, JET_LONG = 64 };
static struct { uint8_t page, x, y, sub; } s_jet[JETS];  /* the block's middle */
static int s_njet;
static int jet_t(int i)                                  /* frames of its round: 0-62 it burns, from 163 on it warns; -1: neither yet */
{
    const int t = word7(W2_CLOCK) - 52 - 48 * (s_jet[i].sub >> 2 & 3);
    return t >= 0 ? t % 211 : t >= -48 ? 211 + t : -1;
}
static int jet_long(int i)                               /* how long its flame is now, 8 px at a time */
{
    const int t = jet_t(i);
    if (t < 0 || t >= 60) return 0;
    return t < 16 ? 8 + t / 2 * 8 : t < 48 ? JET_LONG : JET_LONG - (t - 48) / 2 * 12 / 8 * 8;
}
static void jet_box(int i, int len, int *x0, int *y0, int *x1, int *y1)   /* where so much of it is */
{
    const int side = s_jet[i].sub & 0x10, back = s_jet[i].sub & 0x80, x = s_jet[i].x, y = s_jet[i].y + 1;
    *x0 = side ? back ? x - 16 - len : x + 16 : x - 16; *x1 = side ? *x0 + len : x + 16;
    *y0 = side ? y - 16 : back ? y + 16 : y - 16 - len; *y1 = side ? y + 16 : *y0 + len;
}
static void jets_draw(int s, int page)
{
    mm6x7_page_tiles(s, page);                           /* (the flames may have the next room's tiles as long as he stays: page 17 leaves few) */
    if (R(0x56) || !mm6x9_bt_begin(s, page * 256)) return;
    for (int i = 0; i < s_njet; ++i) {
        if (s_jet[i].page != page) continue;
        const int len = jet_long(i), side = s_jet[i].sub & 0x10, back = s_jet[i].sub & 0x80, f = word7(W2_CLOCK) / 2 % 3;
        int x0, y0, x1, y1;
        jet_box(i, JET_LONG, &x0, &y0, &x1, &y1);
        for (int cy = y0 >> 4; cy <= (y1 - 1) >> 4; ++cy)
            for (int cx = x0 >> 4; cx <= (x1 - 1) >> 4; ++cx) {
                uint8_t v[256];
                int any = 0;
                if (cx < 0 || cx > 15 || cy < 0 || cy > 14 || en_solid(en_tile(s - MM6X_X9_MM7 + MM6X_MM7_FIRST, page * 256 + cx * 16 + 8, cy * 16 + 8))) continue;
                for (int j = 0; j < 256; ++j) {
                    const int x = cx * 16 + (j & 15) - x0, y = cy * 16 + (j >> 4) - y0, across = side ? y : x;
                    const int from = side ? back ? JET_LONG - 1 - x : x : back ? y : JET_LONG - 1 - y, tip = len - 1 - from;   /* from the block; from the tip */
                    v[j] = across < 0 || across > 31 || tip < 0 ? 0 : tip < 16 ? s_tip7[f][tip][across] : s_mid7[f][from & 7][across];
                    any |= v[j];
                }
                flame_cell(s, page, cy << 4 | cx, v, any);
            }
    }
    mm6x9_bt_end("the tower's flames");
}
static int lamp_draw(int i, uint8_t c[CANVAS][CANVAS])   /* yellow, red; the same for a block that spits up or down */
{
    memset(s_far[1], 0xFF, sizeof s_far[1]); memset(s_far[2], 0xFF, sizeof s_far[2]);
    s_far[1][0x27] = 0; s_far[2][0x16] = 0;
    for (int b = 0; b < 3; ++b)
        for (int y = 0; y < (i < 2 ? 4 : 14); ++y)
            for (int x = 0; (i & 1 || b == (i < 2 ? 2 : 1)) && x < (i < 2 ? 13 : 4); ++x) c[MID + (i < 2 ? 8 * b - 10 : -7) + y][MID + (i < 2 ? -7 : 7 * b - 9) + x] = i & 1 ? 2 : 1;
    return 1;
}
static void ai_lamp(Obj *o)
{
    const int i = o->aux, t = i < s_njet ? jet_t(i) : -1;
    o->cls = 0;
    if (i >= s_njet || s_jet[i].page != R(0x57) || t < 0 || (t >= 63 && t < 163)) { o->fate = 2; return; }
    o->hidden = t >= 195 && t & 4;
    en_hold(o, (t < 163 || t >= 195) + (s_jet[i].sub & 0x10 ? 0 : 2));
}
/* one object a room does the harm of all its flames (as ai_vent) */
static void ai_tower(Obj *o)
{
    int x, y, in = 0;
    en_player_pos(&x, &y);
    o->hidden = 1; o->cls = 0;
    if (!o->phase) { o->phase = 1; o->aux = px(o->x) / 256; }
    if (x / 256 == o->aux && R(0x57) == o->aux && !R(0x56) && still7())
        for (int i = 0; i < s_njet; ++i) {
            int x0, y0, x1, y1;
            if (s_jet[i].page != o->aux) continue;
            const int len = jet_long(i), t = jet_t(i);
            if (t == 0) SOUND(0x25);
            if (t == 163 || (t >= 0 && t < 63 && !(t & 15))) {
                int have = 0;
                for (int q = FIRST_SLOT; q <= LAST_SLOT; ++q) have |= en_slot_kind(q) == T_LAMP && R(O_AUX + q) == i;
                const int q = have ? -1 : en_spawn(o->stage, T_LAMP, o->aux * 256 + s_jet[i].x, s_jet[i].y, 0);
                if (q >= 0) W(O_AUX + q, i);
            }
            if (!len) continue;
            jet_box(i, len, &x0, &y0, &x1, &y1);
            if (s_jet[i].sub & 0x10) { y0 += 6; y1 -= 6; } else { x0 += 6; x1 -= 6; }
            in |= (x & 255) + 6 > x0 && (x & 255) - 6 < x1 && y + 11 > y0 && y - 9 < y1;
        }
    if (!in) { o->x = (o->aux * 256 + 128) * 256; o->y = 40 << 8; return; }
    o->x = x * 256; o->y = y * 256; o->cls = (uint8_t)(0xD0 | o->kd->contact);
}
/* ---- Bass with Treble -------------------------------------------------------- *
 * As measured: he hovers in under the ceiling, falls, the bar fills. A small hop, then low along the floor through the player, up the wall and back under
 * the ceiling to the other side; he hovers, dives at the player (straight down if he is under him), strikes with the rocket fist, that comes back, rests,
 * hops three times across the room, three shots a hop, and begins again. Ours: which way he turns, and that he always hops three times; his talk is left out.
 * phase as named; aux: the hops; timer */
enum { SB_WAIT, SB_HOVER0, SB_FALL0, SB_BAR, SB_HOP0, SB_DASH, SB_SWOOP, SB_HOVER, SB_DIVE, SB_FIST, SB_REST, SB_HOPS, SB_LAND, SB_BEATEN, SB_GO };
enum { SF_STAND = 0, SF_LAND = 2, SF_FLY = 3, SF_AIR = 5, SF_FIRE = 7, SF_HOVER = 9, SF_JUMP = 12, SF_BEATEN = 16, SF_BEAM = 18, SB_FLOOR = 168, SB_TOP = 34 };
static void superb_draw(int i, uint8_t c[CANVAS][CANVAS])
{
    if (i == SF_FLY) {                                   /* Treble's flame behind him, where his own picture leaves room */
        static uint8_t d[CANVAS][CANVAS];
        memset(d, 0, sizeof d);
        if (draw_set(0x4A, 54, -4, d)) for (int y = 0; y < CANVAS; ++y) for (int x = CANVAS - 1; x >= 10; --x) if (!c[y][x]) c[y][x] = d[y][x - 10];
    }
    three_quarters(c, 24);
}
static void superb_room(int k)
{
    uint8_t *m = en_stage_ram();
    const int page = R(0x46F), x = R(0x486), in = page == W2_BASS - 1 || (page == W2_BASS && x < 30 && R(0x4CB) < 144 && !m[W2_IN]), on = mm6x_group_on(k, M7_SW_IN);
    if (page < W2_BASS) m[W2_IN] = 0; else if (!in) m[W2_IN] = 1;
    if (page <= W2_BASS && in && !on) mm6_crossover_switch_group(k, M7_SW_IN);
    if (page >= W2_BASS && !in && on) mm6_crossover_unswitch_group(k, M7_SW_IN);
    if (page < W2_BASS && mm6x_group_on(k, M7_SW_OUT)) mm6_crossover_unswitch_group(k, M7_SW_OUT);
    if (page > W2_BASS && !mm6x_group_on(k, M7_SW_OUT)) mm6_crossover_switch_group(k, M7_SW_OUT);
}
static int superb_jump(int vy) { return SF_JUMP + (vy < -0x300 ? 0 : vy < -0x80 ? 1 : vy < 0x300 ? 2 : 3); }
static void ai_superb(Obj *o)
{
    if (b4w_moved_now(o)) { o->cls = 0; return; }
    const int t = o->timer, x = px(o->x) & 255, dx = dist_x(o);
    int f = SF_STAND, next = -1;
    if (o->phase == SB_WAIT) {
        o->cls = 0; o->hidden = 1; o->right = 0;
        if (mm6x_group_on(o->stage, M7_SW_OUT)) { o->fate = 2; return; }
        if (R(0x56) || R(0x57) != W2_BASS || R(0x46F) != W2_BASS || !still7() || !en_stage_ram()[W2_IN]) { o->timer = 0; return; }
        b2w_lock_input(1);
        if (++o->timer < 40) return;
        SOUND(0x0C);
        o->phase = SB_HOVER0; o->timer = 0; o->aux = 0; o->vx = 0; o->vy = 0; o->hidden = 0;
        o->x = (W2_BASS * 256 + 176) << 8; o->y = 80 << 8;
        o->slot = b4w_to_slot8(o->slot);
        return;
    }
    if (o->hp > 0x7F) o->hp -= 0x100;                    /* (the bar's byte: $FF empty) */
    if (o->phase <= SB_BAR) b2w_lock_input(1);
    if (o->phase >= SB_HOP0 && o->phase <= SB_LAND) {
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        const int hit = en_boss_hits(o);
        if (hit) W(0x0640, 60);
        if (hit == 2) { o->fate = 0; o->hp = -1; o->flash = 0; o->phase = SB_BEATEN; o->timer = 0; o->vx = 0; if (o->vy < 0) o->vy = 0; return; }
    } else { o->cls = 0; W(O_INBOX + o->slot, 0); }
    switch (o->phase) {
    case SB_HOVER0:
        f = SF_HOVER + (t / 3 % 3); if (t >= 70) next = SB_FALL0;
        break;
    case SB_FALL0:
        o->y += o->vy; o->vy += 0x38; f = superb_jump(o->vy);
        if (o->y >= SB_FLOOR << 8) { o->y = SB_FLOOR << 8; next = SB_BAR; }
        break;
    case SB_BAR:
        f = t < 10 ? SF_LAND : SF_STAND + (t / 8 % 6 == 5);
        if (t == 14) b4w_start_bar(o);
        if (t >= 16 && b4w_fill_bar(o, t - 16) && t >= 76) { next = SB_HOP0; b2w_lock_input(0); }
        break;
    case SB_HOP0:
        en_face_player(o);
        o->y += o->vy; o->vy += 0x2C; f = superb_jump(2 * o->vy);
        if (o->vy > 0 && o->y >= SB_FLOOR << 8) { o->y = SB_FLOOR << 8; next = SB_DASH; }
        break;
    case SB_DASH: {                                      /* to the wall behind the player, faster and faster to 4 px */
        const int v = t < 8 ? 0x100 : t < 20 ? 0x100 + (t - 8) * 0x40 : 0x400;
        f = SF_FLY + (t >> 1 & 1); if (!t) SOUND(0x27);
        o->x += o->right ? v : -v;
        if (o->right ? x >= 186 : x <= 70) next = SB_SWOOP;
        break;
    }
    case SB_SWOOP: {                                     /* where he is every 6 frames, going left; the turn at the wall is out of the picture in MM7, by 8 px less here */
        static const uint8_t way[11][2] = {{66, 168}, {44, 146}, {34, 116}, {32, 90}, {36, 68}, {50, 52}, {74, 40}, {104, 35}, {136, 34}, {166, 34}, {192, 34}};
        const int i = t / 6, q = t % 6, at = (way[i][0] * (6 - q) + way[i + 1][0] * q) * 256 / 6;
        if (!t) o->aux = o->right;
        o->right = t < 22 ? o->aux : !o->aux;
        o->x = (px(o->x) & ~255) * 256 + (o->aux ? 256 * 256 - at : at);
        o->y = (way[i][1] * (6 - q) + way[i + 1][1] * q) * 256 / 6;
        f = SF_FLY + (t >> 1 & 1);
        if (t >= 59) next = SB_HOVER;
        break;
    }
    case SB_HOVER: en_face_player(o); f = SF_HOVER + (t / 3 % 3); if (t >= 56) next = SB_DIVE; break;
    case SB_DIVE:
        f = superb_jump(o->vy); if (t < 8) f = SF_JUMP + 1;
        o->x += o->vx; o->y += o->vy;
        if (o->y >= SB_FLOOR << 8) { o->y = SB_FLOOR << 8; next = SB_FIST; }
        break;
    case SB_FIST:
        if (t < 3) en_face_player(o);
        f = t < 3 ? SF_LAND : t < 15 ? SF_FIRE : SF_FIRE + 1;
        if (t == 3) { SOUND(0x3B); fire(o, T_PUNCH, -20, -4, -0x500, 0); }
        if (t >= 18) next = SB_REST;
        break;
    case SB_REST: f = SF_STAND; en_face_player(o); if (t >= 28) { o->aux = 0; next = SB_HOPS; } break;
    case SB_HOPS:
        o->x += o->vx; o->y += o->vy; o->vy += 0x38;
        if ((x < 34 && o->vx < 0) || (x > 222 && o->vx > 0)) o->vx = -o->vx;
        f = t >= 8 && t < 40 ? SF_AIR + (t % 12 >= 4) : superb_jump(o->vy);
        if (t < 40 && (t == 8 || t == 20 || t == 32)) { SOUND(0x25); fire(o, T_BASSHOT, -24, -4, -0x400, 0); }
        if (o->vy > 0 && o->y >= SB_FLOOR << 8) { o->y = SB_FLOOR << 8; ++o->aux; next = SB_LAND; }
        break;
    case SB_LAND: f = SF_LAND; if (t >= 6) next = o->aux < 3 ? SB_HOPS : SB_HOP0; break;
    case SB_BEATEN:
        b2w_lock_input(0);
        if (o->y < SB_FLOOR << 8) { o->y += o->vy; o->vy += 0x38; o->timer = 0; if (o->y > SB_FLOOR << 8) o->y = SB_FLOOR << 8; en_hold(o, SF_JUMP + 3); return; }
        f = SF_BEATEN + (t / 8 & 1); o->flash = t & 2;
        if (t >= 90) { o->flash = 0; next = SB_GO; SOUND(0x01); /* (the stage's song again: mm6_music.c) */ W(0x0642, 0); mm6_crossover_switch_group(o->stage, M7_SW_OUT); }
        break;
    default:
        f = t < 3 ? SF_BEAM + 2 : t < 6 ? SF_BEAM + 1 : SF_BEAM;
        if (t >= 6) o->y -= 8 << 8;
        if (o->y < 12 << 8) { o->fate = 2; return; }
    }
    en_hold(o, f);
    if (next < 0) { o->timer = t >= 239 ? 200 : t + 1; return; }
    o->phase = next; o->timer = 0;
    if (next == SB_FALL0) o->vy = 0;
    if (next == SB_HOP0) { o->vy = -0x31C; SOUND(0x27); }
    if (next == SB_DIVE) {
        const int d = abs(dx) < 40 ? 0 : (abs(dx) > 140 ? 140 : abs(dx)) - 28;
        o->vy = 0x340; o->vx = (dx < 0 ? -d : d) * 256 / 42;
    }
    if (next == SB_HOPS) { en_face_player(o); o->vx = o->right ? 0x180 : -0x180; o->vy = -0x760; SOUND(0x27); }
}
/* out by 48 px and back to his arm */
static void ai_punch(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer / 2 % 3);
    if (o->timer == 6) o->vx = -o->vx;
    if (++o->timer > 12) { o->fate = 2; return; }
    en_move_free(o);
}
static int wily72_build(int s)
{
    if (!flames_build()) return 0;
    s_njet = 0;
    for (uint32_t a = 0x10000u + mm6x7_u16(0x1D2F5u + 2u * mm6x7_look(s)->stage); !(mm6x7_u8(a) & 0x80); a += 7) {
        if (mm6x7_u8(a) || mm6x7_u8(a + 1) != 13) continue;
        const int x = mm6x7_u16(a + 3), y = mm6x7_u16(a + 5), p = mm6x9_page_of(MM6X_X9_MM7 + s, x >> 8, y >> 8);
        if (p < 0 || s_njet == JETS) return 0;
        int first = 1;
        for (int i = 0; i < s_njet; ++i) first &= s_jet[i].page != p;
        if (first && !place(s, T_TOWER, 0, p, 128, 40)) return 0;
        s_jet[s_njet].page = (uint8_t)p; s_jet[s_njet].x = (uint8_t)(x - (p == 16 && (x & 255) < 112 && (y & 255) > 144 ? 16 : 0));   /* (the two blocks mm6_crossover9.c moves) */
        s_jet[s_njet].y = (uint8_t)(y + (p == 15 ? 16 : 0)); s_jet[s_njet++].sub = mm6x7_u8(a + 2);
    }
    if (!s_njet || !place(s, T_SUPERB, 0, W2_BASS, 192, 40) || !turtle_build(s)) return 0;
    s_last = 1;
    const int ok = place(s, T_GAMER, 0, TT_PAGE, 200, 40);
    s_last = 0;
    return ok;
}
/* The tower's rooms (15-17) are one shaft in MM7, whose picture climbs with him. Here the next room comes when he leaves the picture from a block at its
 * top, so that he can land on that block from below */
int mm6_en7x_tower_up(void) { return (R(0x46F) == 15 || R(0x46F) == 16) && en_stage_ram()[W2_TOP]; }
/* MM6 holds him at the picture's upper edge while he still rises, which makes the jump between the tower's top blocks too short. MM7's goes on
 * above it: how far (W2_OVER, quarters of a pixel) is counted, and he comes down only when that is used up */
static void tower_over(uint8_t *m)
{
    const int page = R(0x46F), vy = (int16_t)(R(0x5C8) << 8 | R(0x5B1)) / 64;
    if (R(0x94) != 7 || page < 15 || page > 17 || R(0x4B4) || R(0x58) || !R(O_HP) || (R(O_HP) & 0x80)) { m[W2_OVER] = 0; return; }
    if (vy < 0) { if (!R(0x4CB)) { const int o = m[W2_OVER] - vy; m[W2_OVER] = (uint8_t)(o > 240 ? 240 : o); } return; }
    if (!m[W2_OVER]) return;
    const int o = m[W2_OVER] - vy;
    m[W2_OVER] = (uint8_t)(o > 0 ? o : 0);
    W(0x4CB, o > 0 ? 0 : -o / 4);
}
static void wily72_tick(int k)
{
    uint8_t *m = en_stage_ram();
    const int page = R(0x57);
    superb_room(k);
    turtle_draw(k);
    if (R(0x94) <= 2) m[W2_TOP] = !R(0x4B4) && R(0x4CB) < 16;
    tower_over(m);
    if (!still7()) return;
    if (m[W2_PAGE] != page || R(0x56)) { m[W2_PAGE] = (uint8_t)page; put7(W2_CLOCK, 0); }
    else if (word7(W2_CLOCK) < 211 * 200 + 196) put7(W2_CLOCK, word7(W2_CLOCK) + 1); else put7(W2_CLOCK, 196 + 1);
    int any = 0;
    for (int i = 0; i < s_njet; ++i) any |= s_jet[i].page == page;
    if (any) jets_draw(MM6X_X9_MM7 + idx(k), page);
}
