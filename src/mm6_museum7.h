/* [MM7] The Robot Museum (mm6_enemies7x.c includes it): Wily takes Guts Man away, and Mash. Measured in the running original; what is ours is said
 * where it is. */
enum { MU_ROOM = 5, MU_FLOOR = 208, MU_FEET = 22, MU_HEAD = 30, MU_X = 208, MU_CY = 157 };
/* Pictures. MM6 has 64 sprites in all: Wily's saucer and its claw are half as big as MM7's, he and Guts Man two thirds, Mash three quarters. */
enum { CP_TALK = 0, CP_SHUT = 4, CP_FLY = 8, CP_UP = 9, CP_N = 19, CP_BACK = 14 };
static const uint8_t k_wily7[CP_FLY] = {4, 5, 6, 7, 8, 11, 13, 15};
static void capsule_part(const uint8_t d[CANVAS][CANVAS], uint8_t c[CANVAS][CANVAS], int from_y, int to_y, int num, int den, int first)
{
    for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) {      /* row from_y of its picture comes to row to_y */
        const int sy = MID + from_y + ((y - MID - to_y) * den + den / 2 + num * 300) / num - 300, sx = MID + ((x - MID) * den + den / 2 + num * 300) / num - 300;
        if (sx >= 0 && sy >= 0 && sx < CANVAS && sy < CANVAS && d[sy][sx]) c[y][x] = (uint8_t)(first + d[sy][sx]);
    }
}
static int museum_draw(int type, int i, uint8_t c[CANVAS][CANVAS])
{
    static uint8_t d[CANVAS][CANVAS];
    if (type != T_CAPSULE) {
        const int t = kind_of(type);
        if (!draw(t, k_kind[t].f[i], c)) return 0;
        three_quarters(c, 0);
        for (int v = 6; v < 15; v = v == 7 ? 14 : v + 1) s_far[v][0x12] = 0;      /* (his body's dark blue and grey shall be blue, not black) */
        if (type == T_MASH) { memmove(c[0], c[5], CANVAS * (CANVAS - 5)); memset(c[CANVAS - 5], 0, 5 * CANVAS); }   /* (his place: the middle of his body, below the head) */
        return 1;
    }
    enum { SET = 0x62, PAL = 141 };
    static const struct { int8_t from, to; uint8_t f, num, den, row; } part[4] = {{18, 8, 19, 2, 3, 2}, {50, 17, 17, 1, 2, 0}, {0, -8, 0, 1, 2, 0}, {-48, -32, 0, 2, 3, 1}};
    uint8_t rgb[48 * 3];
    for (unsigned n = 0; n < 3; ++n) if (!mm6x7_colours(PAL | n << 8, rgb + 48 * n)) return 0;
    mm6x7_far(rgb, 48, s_far);
    for (int v = 8; v < 11; ++v) s_far[v][0x12] = 0;     /* (the saucer's blue) */
    for (int v = 22; v < 25; ++v) s_far[v][0x27] = 0;    /* (Wily's skin) */
    for (int p = 0; p < 4; ++p) {
        if (p == 3 && i >= CP_FLY) break;
        memset(d, 0, sizeof d);
        if (!draw_set(SET, p == 3 ? k_wily7[i] : part[p].f, p ? 0 : -16, d)) return 0;
        capsule_part(d, c, part[p].from, part[p].to, part[p].num, part[p].den, 16 * part[p].row);
    }
    if (i >= CP_UP) {                                    /* its last ones: the same 8, 16 .. px higher, without what is above the screen */
        const int up = 8 * (i - CP_UP + 1);
        memmove(c[0], c[up], (size_t)(CANVAS * (CANVAS - up))); memset(c[CANVAS - up], 0, (size_t)(CANVAS * up)); memset(c[0], 0, CANVAS * (MID - 24));
    }
    return 1;
}
static int museum_build(int s)
{
    s_last = 1;
    const int ok = place(s, T_CAPSULE, 0, MU_ROOM, MU_X, MU_CY) && place(s, T_MASH, 0, MU_ROOM, MU_X, 24);
    s_last = 0;
    return ok;
}

enum { MU_HIT = 2, MU_HOLE = 3, MU_AT = 4 };             /* stage RAM: a shot met the head; the ceiling is broken; its cell of this frame */
static int museum_in(void) { return !R(0x56) && R(0x57) == MU_ROOM && R(0x46F) == MU_ROOM && still7(); }
/* Wily has Guts Man on his saucer's claw: a look at the player, then out through the ceiling. (MM7 has them talk before.) */
static void ai_capsule(Obj *o)
{
    const int t = o->timer;
    int f = CP_TALK + t / 6 % 4;
    o->cls = 0; o->right = 0;
    switch (o->phase) {
    case 0:
        if (!museum_in()) { o->timer = (t + 1) % 24; break; }
        o->timer = 0; o->phase = 1;
        break;
    case 1:
        if (t >= 72) f = CP_SHUT + (t - 72) / 6;
        if (++o->timer >= 96) { o->phase = 2; o->timer = 0; SOUND(0x3B); }
        break;
    default:
        f = CP_FLY;
        if (o->timer < 40) { ++o->timer; o->y = (MU_CY << 8) - (o->timer < 20 ? o->timer : 40 - o->timer) * 0xA0; break; }   /* it lifts him, sinks a little */
        o->y -= 0x126;
        if (px(o->y) < 32 + 52 && !en_stage_ram()[MU_HOLE]) { en_stage_ram()[MU_HOLE] = 1; SOUND(0x35); }
        if (o->y < 8 << 8) { if (++o->aux > CP_N - CP_UP) { o->fate = 2; return; } o->y += 8 << 8; }
        f = o->aux ? CP_UP + o->aux - 1 : CP_FLY;
    }
    en_hold(o, f);
}

/* ---- Mash ----------------------------------------------------------------- *
 * Only his head can be hurt. He jumps at the player, high, low, high... A hit sends the head flying: it bounces about until it lies still, the body
 * hops after the player; then he jumps to it and puts it on again. As measured; his bars and blinks are MM6's.
 * vx: the jump's speed; vy: 1 the next jump is low, 2 his head is off; aux: where he jumps from */
enum { MS_WAIT, MS_FALL, MS_LAND0, MS_ROAR, MS_REST, MS_WIND, MS_JUMP, MS_LAND, MS_LOOK, MS_ARMS, MS_OFF, MS_HOP, MS_HOPLAND, MS_CATCH, MS_CATCHLAND, MS_PUTON, MS_DYING };
enum { MF_STAND = 0, MF_WIND, MF_WIND2, MF_SPIN, MF_BARE = 11, MF_LAND = 19, MF_LAND2, MF_DOWN, MF_NONE = 24, MF_FLAT, MF_REACH, MF_PUT = 28, MF_ARMS = 33 };
enum { MU_STAND = MU_FLOOR - MU_FEET, MS_HIGH = 97, MS_LOW = 69, HD_ON = 0, HD_FLY, HD_LIES };
static int mash_head(void) { for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) if (en_slot_kind(s) == T_MASHHEAD) return s; return -1; }
static int mash_x(int x) { return x < 34 ? 34 : x > 222 ? 222 : x; }
static void mash_leap(Obj *o, int frames, int high, int to)
{
    const int x = px(o->x) & 255;
    o->vx = (mash_x(to) - x) * 256 / frames; o->aux = high;
    (void)x;
}
static int mash_up(const Obj *o, int frames)             /* how high he is, frame timer of such a jump */
{
    const int32_t t = 2 * o->timer - frames;
    return (int)(o->aux - o->aux * t * t / (frames * frames));
}
static void ai_mash(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (b4w_moved_now(o)) { o->cls = 0; return; }
    if (o->phase == MS_WAIT) {
        o->cls = 0; o->hidden = 1; o->right = 0;
        if (en_player_placed() && R(0x57) != MU_ROOM) { m[MU_HOLE] = 0; return; }
        if (!museum_in()) return;
        b2w_lock_input(1);
        if (en_count(o->stage, T_CAPSULE) || ++o->timer < 40) return;
        SOUND(0x0C);
        o->phase = MS_FALL; o->timer = 0; o->vx = 0; o->vy = 0x300; o->aux = 0;
        o->x = (MU_ROOM * 256 + 203) << 8; o->y = 8 << 8;
        m[MU_HIT] = 0;
        o->slot = b4w_to_slot8(o->slot);
        return;
    }
    if (o->hp > 0x7F) o->hp -= 0x100;                    /* (the bar's byte: $FF empty) */
    int px7, py7;
    en_player_pos(&px7, &py7);
    px7 &= 255; (void)py7;
    const int t = ++o->timer, x = px(o->x) & 255, hs = mash_head();
    int f = MF_NONE, next = -1, up = 0;
    if (o->phase <= MS_ROAR) b2w_lock_input(1);
    if (o->phase > MS_ROAR && o->phase < MS_DYING) {
        W(O_INBOX + o->slot, m[MU_HIT]);                 /* (what met the body itself does not count) */
        o->cls = 0x10;
        const int hit = en_boss_hits(o);
        if (hit) W(0x0640, 60);
        if (hit == 2) {
            o->fate = 0; o->hp = -1; o->flash = 0; o->phase = MS_DYING; o->timer = 0; m[MU_HIT] = 0;
            en_hold(o, o->vy & 2 ? MF_NONE : MF_STAND);
            return;
        }
        if (hit == 1 && !(o->vy & 2) && hs >= 0) {
            o->vy |= 2; o->phase = MS_OFF; o->timer = 0;
            W(O_PHASE + hs, HD_FLY); W(O_TIMER + hs, 0);
            en_set_speed(hs, px7 < x ? -0x200 : 0x200, -0x480);
            m[MU_HIT] = 0; en_hold(o, MF_NONE);
            return;
        }
    } else W(O_INBOX + o->slot, 0);
    m[MU_HIT] = 0;
    o->cls = (uint8_t)(0x60 | o->kd->contact);
    switch (o->phase) {
    case MS_FALL:
        f = MF_SPIN + t / 4 % 8;
        o->y += o->vy; o->vy += 0x30;
        if (o->y >= MU_STAND << 8) { o->y = MU_STAND << 8; o->vy = 0; next = MS_LAND0; SOUND(0x35); b4w_start_bar(o); }
        break;
    case MS_LAND0: f = t < 6 ? MF_LAND2 : t < 14 ? MF_LAND : MF_LAND2; if (t >= 20) next = MS_ROAR; break;
    case MS_ROAR:
        f = t < 30 ? MF_STAND : t % 28 < 14 ? MF_ARMS + 1 : MF_ARMS + (t / 7 % 2 ? 0 : 2);
        if (b4w_fill_bar(o, t) && t >= 120) {
            next = MS_REST; b2w_lock_input(0);
            en_spawn(o->stage, T_MASHHEAD, px(o->x), px(o->y) - MU_HEAD, 0);
        }
        if (o->timer > 239) o->timer = 200;
        break;
    case MS_REST: f = MF_STAND; if (t >= 4) next = MS_WIND; break;
    case MS_WIND:
        f = t <= 13 ? MF_STAND : t <= 16 ? MF_WIND : MF_WIND2;
        if (t >= 23) { next = MS_JUMP; mash_leap(o, o->vy & 1 ? 48 : 57, o->vy & 1 ? MS_LOW : MS_HIGH, px7); SOUND(0x25); }
        break;
    case MS_JUMP: {
        const int n = o->vy & 1 ? 48 : 57;
        f = MF_SPIN + t * 3 / 4 % 8; up = mash_up(o, n); o->x += o->vx;
        if (t >= n) { next = MS_LAND; up = 0; o->vy ^= 1; SOUND(0x35); }
        break;
    }
    case MS_LAND: f = t <= 5 ? MF_LAND2 : t <= 11 ? MF_LAND : MF_LAND2; if (t >= 18) next = MS_LOOK; break;
    case MS_LOOK: f = MF_STAND; if (t >= 36) next = MS_ARMS; break;
    case MS_ARMS: f = MF_ARMS + (t < 11 ? 1 : t < 16 ? 2 : t < 22 ? 1 : 0); if (t >= 27) next = MS_REST; break;
    case MS_OFF:                                         /* the head has just left: (out of the air he falls first) */
        f = t < 8 ? MF_DOWN : t < 15 ? MF_DOWN + 1 : MF_DOWN + 2;
        if (o->y < MU_STAND << 8) { o->y += 5 << 8; o->timer = 0; f = MF_BARE; if (o->y >= MU_STAND << 8) SOUND(0x35); up = -1; if (o->y > MU_STAND << 8) o->y = MU_STAND << 8; }
        else if (t >= 23) { next = MS_HOP; mash_leap(o, 47, MS_LOW, x + (px7 < x ? -70 : 70)); }
        break;
    case MS_HOP:
        f = MF_BARE + t * 3 / 4 % 8; up = mash_up(o, 47); o->x += o->vx;
        if (t >= 47) { next = MS_HOPLAND; up = 0; SOUND(0x35); }
        break;
    case MS_HOPLAND:
        f = t <= 5 ? MF_LAND2 : t <= 11 ? MF_LAND : MF_LAND2;
        if (t > 18) f = MF_NONE;
        if (t < 22) break;
        if (hs >= 0 && R(O_PHASE + hs) == HD_LIES) { next = MS_CATCH; mash_leap(o, 57, MS_HIGH, px(en_get_x(hs)) & 255); }
        else { next = MS_HOP; mash_leap(o, 47, MS_LOW, x + (px7 < x ? -70 : 70)); }
        break;
    case MS_CATCH:
        f = MF_BARE + t * 3 / 4 % 8; up = mash_up(o, 57); o->x += o->vx;
        if (t >= 57) { next = MS_CATCHLAND; up = 0; SOUND(0x35); if (hs >= 0) W(O_PHASE + hs, HD_ON); }
        break;
    case MS_CATCHLAND: f = t <= 5 ? MF_LAND2 : t <= 11 ? MF_FLAT : MF_REACH; if (t >= 18) next = MS_PUTON; break;
    case MS_PUTON: f = MF_PUT + (t < 20 ? 0 : t < 32 ? 1 : t < 44 ? 2 : t / 6 % 2 ? 3 : 4); if (t >= 77) { next = MS_REST; o->vy &= 1; } break;
    default:                                             /* beaten */
        o->cls = 0; b2w_lock_input(0);
        f = o->vy & 2 ? MF_NONE : MF_STAND;
        up = -1;
        if (o->y < MU_STAND << 8) { o->y += 4 << 8; if (o->y > MU_STAND << 8) o->y = MU_STAND << 8; }
        o->flash = t & 2;
        if (t >= 65) { W(0x0642, 0); o->fate = 4; mm6_wily7_boss_down(o->stage, 180); }
    }
    if (o->phase > MS_FALL && up >= 0) o->y = (MU_STAND - up) << 8;
    en_hold(o, f);
    if (next >= 0) { o->phase = next; o->timer = 0; }
}
static void ai_mashhead(Obj *o)
{
    const int b = 8, bp = en_slot_kind(b) == T_MASH ? R(O_PHASE + b) : MS_DYING, x = px(o->x) & 255;
    const uint8_t v = R(O_INBOX + o->slot);
    W(O_INBOX + o->slot, 0);
    if (bp == MS_DYING) { if (o->phase == HD_ON) o->fate = 2; else o->fate = 5; return; }
    if (v && !en_stage_ram()[MU_HIT] && R(O_CLASS + o->slot) >> 4 == 1) en_stage_ram()[MU_HIT] = v;
    o->hp = 0x7F;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    en_hold(o, o->timer / 4 % 8);
    if (o->phase == HD_ON) {
        o->hidden = 1;
        o->x = en_get_x(b); o->y = en_get_y(b) - ((bp == MS_LAND ? 20 : MU_HEAD) << 8);
        if (bp == MS_CATCHLAND || bp == MS_PUTON) o->cls = 0;    /* (he holds it: not yet) */
        if (o->y < 8 << 8) o->y = 8 << 8;
        return;
    }
    o->hidden = 0;
    if (o->phase == HD_LIES) { en_hold(o, 0); return; }
    if (o->timer < 250) ++o->timer;
    o->x += o->vx; o->y += o->vy; o->vy += 0x28;
    if (x < 22 && o->vx < 0) o->vx = -o->vx;
    if (x > 234 && o->vx > 0) o->vx = -o->vx;
    if (o->y < 40 << 8 && o->vy < 0) { o->y = 40 << 8; o->vy = 0; }
    if (o->y >= (MU_FLOOR - 8) << 8) {
        o->y = (MU_FLOOR - 8) << 8;
        o->vy = -(o->vy * 13 / 16);
        if (o->vy > -0xC0) o->vy = -0xC0;
        if (o->timer >= 230) { o->vy = 0; o->vx = 0; o->phase = HD_LIES; }
        else SOUND(0x27);
    }
}
/* The hole in the ceiling: cells of the dark wall instead, one a frame (a menu may draw the room anew) */
static void museum_tick(int k)
{
    uint8_t *m = en_stage_ram();
    if (R(0x57) != MU_ROOM) { if (R(0x57) < MU_ROOM) m[MU_HOLE] = 0; return; }
    if (!m[MU_HOLE] || !museum_in()) return;
    uint8_t t[4], own;
    for (int j = 0; j < 4; ++j) {
        const int i = m[MU_AT] = (uint8_t)((m[MU_AT] + 1) % 8);
        if (mm6x9_cell(MM6X_X9_MM7 + idx(k), MU_ROOM, 3, 5, t, &own) < 0) return;
        en_put_cell(MU_ROOM * 256 + (11 + i % 4) * 16, i / 4 * 16, t, own);
    }
}
