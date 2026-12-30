/* [MM7] Wily's castle, stage 2 (mm6_enemies7x.c includes it). Measured in the running original; what is ours is said where it is. */
/* ---- the tower's blocks that spit fire --------------------------------------- *
 * Class 0, type 13 of MM7's list, on pages 15-17 and 20; the sub-type: bits 2, 3 when it begins, bit 4 to the side, bit 7 to the left or down.
 * 52 + 48 n frames after it comes into view its first flame, then one every 211; one lamp is yellow for 32 frames before it, for the last 16 all are red and
 * blink. In MM7 a block comes into view as the picture climbs; here all of a room's do as he comes in. The flame is drawn into the background, with the
 * vents' picture from Turbo Man's stage (MM7 has the same one there); the lamps are sprites. */
enum { W2_PAGE = 2, W2_CLOCK = 3 };                      /* stage RAM: the page the clock is of; 3-4 its frames */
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
        s_jet[s_njet].page = (uint8_t)p; s_jet[s_njet].x = (uint8_t)x; s_jet[s_njet].y = (uint8_t)y; s_jet[s_njet++].sub = mm6x7_u8(a + 2);
    }
    return s_njet > 0;
}
static void wily72_tick(int k)
{
    uint8_t *m = en_stage_ram();
    const int page = R(0x57);
    if (!still7()) return;
    if (m[W2_PAGE] != page || R(0x56)) { m[W2_PAGE] = (uint8_t)page; put7(W2_CLOCK, 0); }
    else if (word7(W2_CLOCK) < 211 * 200 + 196) put7(W2_CLOCK, word7(W2_CLOCK) + 1); else put7(W2_CLOCK, 196 + 1);
    int any = 0;
    for (int i = 0; i < s_njet; ++i) any |= s_jet[i].page == page;
    if (any) jets_draw(MM6X_X9_MM7 + idx(k), page);
}
