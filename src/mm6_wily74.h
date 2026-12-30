/* [MM7] Wily's castle, stage 4 (mm6_enemies7x.c includes it). The flow (teleporter, the lift's floors, the refights) is mm6_wily7.c.
 *
 * The lift: MM7 scrolls its second layer, two pipes with eight ledges (rooms 22, 26 and 27 of the back map), behind the ball he stands on. Here their
 * cells are made anew every frame while they move, in the page's red row. Left and right are the same picture. */
enum { LF_PAGE = 8, LF_H = 640, LF_W = 80, LF_ROW = 1 };
static uint8_t s_lift[LF_H][LF_W];                       /* x 16-95 of the back map's column: 0 black, 1-3 the red row's */
static int wily74_build(int s)
{
    static const uint8_t room[3] = {22, 26, 27};
    uint8_t px_[256];
    uint16_t block[16][16];
    if (!mm6x7_open(mm6x7_look(s)->stage)) return 0;
    const uint8_t *rgb = mm6x7_rgb(mm6x7_look(s)->sub[2]);
    for (int n = 0; n < 3; ++n) {
        if (!mm6x7_room_at(room[n], block)) return 0;
        for (int i = 0; i < 256; ++i) {
            const int cx = i % 16 - 1, y0 = n * 256 + (i / 16) * 16;
            if (cx < 0 || cx >= LF_W / 16 || y0 >= LF_H || !mm6x7_block(block[i / 16][i % 16], px_)) continue;
            for (int j = 0; j < 256; ++j) {
                if (!px_[j]) continue;
                const uint8_t *c = rgb + 3 * (px_[j] & 127);
                const int sum = c[0] + c[1] + c[2];
                s_lift[y0 + j / 16][cx * 16 + j % 16] = (uint8_t)(sum < 120 || (c[2] > c[0] && sum < 350) ? 0 : sum < 260 ? 1 : sum < 440 ? 2 : 3);
            }
        }
    }
    return skull_build(s);
}
static int lift_px(int x, int y, int pos, int shut)      /* x 0-79 from the outer edge of the pipe on; shut: this side's doors, bit = floor */
{
    static const uint16_t ledge[4] = {128, 240, 384, 496};
    y += pos;
    if (y >= LF_H) return 0;
    for (int f = 0; f < 4 && x < 48; ++f) if (shut >> f & 1 && y >= ledge[f] - 46 && y < ledge[f]) return x < 4 || x > 43 ? 1 : (ledge[f] - y) % 8 == 0 ? 0 : (ledge[f] - y) % 8 == 7 ? 3 : 2;
    return s_lift[y][x];
}
static void hall_draw(int k)
{
    static uint8_t tiles[2][15 * 5][4];
    const int s = MM6X_X9_MM7 + idx(k);
    int shut;                                            /* (no player yet: the room is being loaded) */
    const int pos = mm6_wily7_lift(&shut);
    if (cyc_mod_isolated() || !R(O_TYPE) || R(0x57) != LF_PAGE || CAM_X != LF_PAGE * 256 || R(0x51) || R(0x0698) || !mm6x9_bt_begin(s, LF_PAGE * 256)) return;
    for (int near_ = 0; near_ <= 14; near_ += 2) {
        mm6x9_bt_near(near_);
        for (int side = 0; side < 2; ++side) for (int c = 0; c < 15 * 5; ++c) {
            uint8_t v[256];
            int doors = 0;
            for (int f = 0; f < 4; ++f) doors |= (shut >> (2 * f + side) & 1) << f;
            for (int i = 0; i < 256; ++i) {
                const int x = c % 5 * 16 + (i & 15);
                v[i] = (uint8_t)lift_px(side ? LF_W - 1 - x : x, c / 5 * 16 + (i >> 4), pos, doors);
            }
            mm6x9_bt_cell(v, tiles[side][c]);
        }
        if (!mm6x9_bt_lost()) break;
    }
    for (int side = 0; side < 2; ++side) for (int c = 0; c < 15 * 5; ++c) en_put_cell(LF_PAGE * 256 + ((side ? 10 : 1) + c % 5) * 16, c / 5 * 16, tiles[side][c], LF_ROW);
    mm6x9_bt_end("the lift");
}
static void wily74_tick(int k)
{
    hall_draw(k);
    skull_draw(k);
}
