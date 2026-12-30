/* [MM7] The opening stage (mm6_enemies7x.c includes it): the Mad Grinder and Bass. Measured in the running original; what is ours is said where it is. */
/* The Mad Grinder is 131 x 110 px: its body a room of the back map, its arm, marks, hind wheel, mane and jets sprites. Here 9 / 20 of it, all sprites
 * (MM6 has 64). Those parts' place stands GR_X, GR_Y before MID in the room's picture; GR_MX, GR_MY of that, its head, is the canvas' middle; the ground
 * is GR_FEET below it */
enum { GR_ROOM = 28, GR_X = -66, GR_Y = -88, GR_MX = 131, GR_MY = 80, GR_FEET = 36, OP_FLOOR = 160, OP_GRINDER = 8, OP_BASS = 11 };
/* arm, marks on the drum, hind wheel, mane (NO7: nothing) */
enum { NO7 = 0xFF };
enum { GF_ROLL = 0, GF_LEAN = 4, GF_STAND, GF_JET, GF_JET2, GF_MANE, GF_MANE2, GF_BALD, GF_DOWN };
static const uint8_t k_grinder[][4] = {{0, 20, 12, 34}, {1, 26, 13, 34}, {0, 23, 10, 34}, {1, 30, 11, 34}, {3, 20, 12, 34}, {6, 20, 12, 34}, {8, 20, 12, 34}, {9, 20, 12, 34},
                                       {6, 20, 12, 39}, {6, 20, 12, 43}, {6, 20, 12, NO7}, {4, 20, 12, 34}};
static int grinder_draw(int i, uint8_t c[CANVAS][CANVAS])
{
    static uint8_t w[2 * CANVAS][2 * CANVAS], d[CANVAS][CANVAS];
    uint8_t rgb[48 * 3] = {0}, of[256] = {0}, px_[256];
    uint16_t block[16][16];
    int n = 0;
    memset(w, 0, sizeof w);
    if (!mm6x7_colours(k_kind[kind_of(T_GRINDER)].pal, rgb) || !mm6x7_open(0) || !mm6x7_room_at(GR_ROOM, block)) return 0;
    uint8_t pal[128 * 3];
    memcpy(pal, mm6x7_rgb(0), sizeof pal);
    if (!mm6x7_more_colours(113, pal) || !mm6x7_more_colours(114, pal)) return 0;   /* (MM7 loads them for this fight) */
    for (int b = 0; b < 256; ++b) {
        if (!mm6x7_block(block[b / 16][b % 16], px_)) continue;
        for (int j = 0; j < 256; ++j) {
            const int x = b % 16 * 16 + j % 16, y = b / 16 * 16 + j / 16, v = px_[j];
            if (!v || x < 0 || x >= 2 * CANVAS || y < 0 || y >= 2 * CANVAS) continue;
            if (!of[v]) { if (n == 31) continue; of[v] = (uint8_t)(17 + n); memcpy(rgb + 3 * (17 + n++), pal + 3 * v, 3); }
            w[y][x] = of[v];
        }
    }
    static const uint8_t order[4] = {2, 1, 3, 0};
    for (int k = 0; k < 4; ++k) {
        const uint8_t f = k_grinder[i][order[k]];
        if (f == NO7) continue;
        memset(d, 0, sizeof d);
        if (!load_block(k_kind[kind_of(T_GRINDER)].block) || !draw_set(0x4E, f, 0, d)) return 0;
        for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) {
            const int wy = GR_Y + y + MID, wx = GR_X + x + MID;
            if (d[y][x] && wy >= 0 && wx >= 0) w[wy][wx] = d[y][x];
        }
    }
    mm6x7_far(rgb, 48, s_far);
    for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) {
        const int wy = GR_MY + ((y - MID) * 20 + 4 + 9 * 300) / 9 - 300, wx = GR_MX + ((x - MID) * 20 + 4 + 9 * 300) / 9 - 300;
        c[y][x] = wy >= 0 && wx >= 0 && wy < 2 * CANVAS && wx < 2 * CANVAS ? w[wy][wx] : 0;
    }
    return 1;
}
static int opening_build(int s)
{
    if (!place(s, T_GRINDER, 0, OP_GRINDER, 236, OP_FLOOR - GR_FEET)) return 0;
    s_last = 1;                                          /* Bass has the last room's tiles to himself */
    const int ok = place(s, T_BASS, 0, OP_BASS, 176, OP_FLOOR - 24);
    s_last = 0;
    return ok;
}

/* ---- the Mad Grinder ------------------------------------------------------ *
 * Three Mets first. Then it rolls in, and over and over: it rests, throws its mane, rolls forward at him, throws it again, rolls back, rests, leaps on
 * its jets and comes down. The drum turns shots away (T_DRUM), only its head can be hurt. As measured, its ways about half as long, as it is about half as big.
 * MM7's fight has two screens, this one the room it is in: the way out is shut until it is beaten. */
enum { GR_WAIT, GR_IN, GR_REST, GR_THROW, GR_FORTH, GR_THROW2, GR_BACK, GR_IDLE, GR_CROUCH, GR_LEAP, GR_HANG, GR_FALL, GR_LAND };
enum { GR_PARK = 196, GR_FRONT = 106, GR_HIGH = 28 };
static void ai_grinder(Obj *o)
{
    const int t = o->timer, page = OP_GRINDER * 256, x = px(o->x) - page;
    int f = GF_STAND, next = -1, goes = 0, up = 0;
    if (o->phase == GR_WAIT) {
        o->hidden = 1; o->cls = 0; o->right = 0;
        if (mm6x_group_on(o->stage, M7_SW_OUT)) { o->fate = 2; return; }
        if (R(0x56) || R(0x57) != OP_GRINDER || R(0x46F) != OP_GRINDER || !still7()) { o->timer = 0; return; }
        if (o->aux < 3) {
            if (o->timer % 48 == 40) { en_spawn(o->stage, T_MET, page + 240, OP_FLOOR - 11, 0); ++o->aux; }
            ++o->timer;
            return;
        }
        if (++o->timer > 250) { o->timer = 200; ++o->aux; }
        if (o->timer < 170 || (o->aux < 12 && en_count(o->stage, T_MET))) return;
        o->x = (page + 252) << 8; o->hidden = 0; o->phase = GR_IN; o->timer = 0; o->aux = 0;
        const int s = en_spawn(o->stage, T_DRUM, page + 252, OP_FLOOR - 14, 0);
        if (s >= 0) W(O_AUX + s, o->slot);
        SOUND(0x35);
        return;
    }
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    if (en_take_hits(o) == 2) {
        o->fate = 3; SOUND(0x35);
        for (int i = 0; i < 5; ++i) {
            static const int16_t v[5][2] = {{-0x280, -0x480}, {-0x100, -0x580}, {0x80, -0x500}, {0x180, -0x400}, {-0x180, -0x300}};
            const int s = en_spawn(o->stage, T_WRECK, px(o->x) + 14 * (i - 2), px(o->y) + 10 * (i & 1), 0);
            if (s >= 0) { W(O_AUX + s, i); en_set_speed(s, v[i][0], v[i][1]); }
        }
        mm6_crossover_switch_group(o->stage, M7_SW_OUT);
        return;
    }
    switch (o->phase) {
    case GR_IN:    goes = -0x100; if (x <= GR_PARK) next = GR_REST; break;
    case GR_REST:  f = GF_ROLL; if (t >= 90) next = GR_THROW; break;
    case GR_THROW:
    case GR_THROW2:
        f = t < 12 ? GF_MANE : t < 24 ? GF_MANE2 : GF_BALD;
        if (t == 24) { SOUND(0x25); en_spawn(o->stage, T_MANE, px(o->x) - 22, px(o->y) - 10, 0); }
        if (t > 30 && !en_count(o->stage, T_MANE)) next = o->phase == GR_THROW ? GR_FORTH : GR_BACK;
        if (t > 240) o->timer = 200;
        break;
    case GR_FORTH: if (t < 18) { f = GF_LEAN; break; } goes = -0x180; if (x <= GR_FRONT) next = GR_THROW2; break;   /* (it leans over before that: ours, a warning) */
    case GR_BACK:  goes = 0x180; if (x >= GR_PARK) next = GR_IDLE; break;
    case GR_IDLE:  f = GF_ROLL; if (t >= 63) next = GR_CROUCH; break;
    case GR_CROUCH: f = t < 8 ? GF_LEAN : GF_DOWN; if (t >= 16) { next = GR_LEAP; SOUND(0x3B); } break;
    case GR_LEAP:  f = GF_JET + (t / 3 & 1); up = GR_HIGH * (t + 1) / 20; if (t >= 19) next = GR_HANG; goes = x > GR_FRONT ? -0x100 : 0; break;
    case GR_HANG:  f = GF_JET + (t / 3 & 1); up = GR_HIGH; if (t >= 9) next = GR_FALL; break;
    case GR_FALL:  f = GF_LEAN; up = GR_HIGH - t * t / 8; if (up <= 0) { up = 0; next = GR_LAND; SOUND(0x35); } break;
    default:       f = t < 8 ? GF_DOWN : GF_STAND; if (t >= 47) next = x < GR_PARK - 8 ? GR_BACK : GR_REST;
    }
    if (goes) f = GF_ROLL + (goes < 0 ? t : 1439 - t) / 4 % 4;
    if (goes && o->phase == GR_LEAP) f = GF_JET + (t / 3 & 1);
    o->x += goes;
    o->y = (OP_FLOOR - GR_FEET - up) << 8;
    en_hold(o, f);
    if (next >= 0) { o->phase = next; o->timer = 0; } else if (o->timer == t) o->timer = t + 1;
}
static void ai_drum(Obj *o)
{
    if (en_slot_kind(o->aux) != T_GRINDER) { o->fate = 2; return; }
    o->x = en_get_x(o->aux); o->y = en_get_y(o->aux) + ((GR_FEET - 14) << 8);
    o->hidden = 1;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    en_shield(o); en_take_hits(o);
}
/* Its mane, a ring: thrown in an arc, it runs over the floor, faster and faster, and leaps back from the wall */
static void ai_mane(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer / 3 % 4);
    o->timer = (o->timer + 1) % 240;
    switch (o->phase) {
    case 0: o->phase = 1; o->vx = -0x180; o->vy = -0xC0; break;
    case 1: o->x += o->vx; o->y += o->vy; o->vy += 0x20; if (px(o->y) >= OP_FLOOR - 11) { o->y = (OP_FLOOR - 11) << 8; o->vx = -0x80; o->phase = 2; SOUND(0x35); } break;
    case 2: o->x += o->vx; o->vx -= 0x18; if ((px(o->x) & 255) < 24 || (px(o->x) >> 8) != OP_GRINDER) { o->x = (OP_GRINDER * 256 + 24) << 8; o->vx = 0x2C0; o->vy = -0x600; o->phase = 3; SOUND(0x35); } break;
    default: o->x += o->vx; o->y += o->vy; o->vy += 0x28;
    }
    int g = -1;
    for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) if (en_slot_kind(s) == T_GRINDER) g = s;
    if (g < 0) { o->fate = 5; return; }
    if (o->phase == 3 && o->x >= en_get_x(g) - (24 << 8)) o->fate = 2;
    if (o->y < 8 << 8) o->y = 8 << 8;
}
static void ai_wreck(Obj *o)
{
    o->cls = 0; en_hold(o, o->aux % o->kd->frames);
    en_gravity4(o); en_move_free(o);
    if (++o->timer > 70 || o->y > 232 << 8) o->fate = 5;
}

/* ---- Bass ----------------------------------------------------------------- *
 * He comes down where the road ends, stands and fires, and jumps over what is shot at him. After nine hits he has seen enough and goes: the stage is
 * done. phase as named; aux: how long until he fires; vx: frames since the player's shot; vy as ever */
enum { BS_WAIT, BS_BEAM, BS_LAND, BS_STAND, BS_JUMP, BS_ENOUGH, BS_GO };
enum { BS_Y = OP_FLOOR - 24, BF_STAND = 0, BF_FIRE = 2, BF_JUMP = 4, BF_AIR = 8, BF_ARMS = 9, BF_BEAM = 13 };
static int bass_next(void) { return 30 + clock7() * 37 % 58; }
int mm6_en7x_bass_goes(void) { for (int s = FIRST_SLOT; s <= LAST_SLOT; ++s) if (en_slot_kind(s) == T_BASS) return R(O_PHASE + s) >= BS_ENOUGH; return 0; }
static void ai_bass71(Obj *o);                           /* mm6_wily71.h */
static void ai_bass(Obj *o)
{
    if (idx(o->stage) != 8) { ai_bass71(o); return; }
    const int t = o->timer;
    int f = BF_STAND + (t / 20 & 1), next = -1;
    if (o->phase >= BS_LAND && o->phase < BS_GO) en_face_player(o);
    if (o->phase >= BS_STAND && o->phase <= BS_JUMP) {
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        if (en_take_hits(o) == 2) { o->fate = 0; o->hp = 0x7F; o->flash = 0; o->phase = BS_ENOUGH; o->timer = 0; return; }
        if (R(0x40) & 0x40 && !o->vx) o->vx = 1;         /* the player fires: he jumps 17 frames later */
        else if (o->vx && ++o->vx > 40) o->vx = 0;
        if (o->aux) --o->aux;
    } else o->cls = 0;
    switch (o->phase) {
    case BS_WAIT:
        o->hidden = 1; o->right = 0;
        if (R(0x56) || R(0x57) != OP_BASS || R(0x46F) != OP_BASS || !still7()) { o->timer = 0; return; }
        if (t >= 40) { next = BS_BEAM; o->y = 4 << 8; o->hidden = 0; SOUND(0x0C); }
        break;
    case BS_BEAM:
        f = BF_BEAM; o->y += 8 << 8;
        if (o->y >= BS_Y << 8) { o->y = BS_Y << 8; next = BS_LAND; }
        break;
    case BS_LAND:
        f = t < 2 ? BF_BEAM + 1 : t < 4 ? BF_BEAM + 2 : BF_STAND;
        if (t >= 60) { next = BS_STAND; o->aux = 8; o->vx = 0; }
        break;
    case BS_STAND:
        if (o->aux < 9 && o->aux) f = BF_FIRE + (o->aux > 2 && o->aux < 6);
        if (o->aux == 5) { SOUND(0x25); fire(o, T_BASSHOT, -22, -5, -0x400, 0); }
        if (!o->aux) o->aux = bass_next();
        if (o->vx == 17 && o->aux != 5) { next = BS_JUMP; o->vy = -0x600; if (o->aux < 40) o->aux = clock7() & 1 ? 24 : 60; }
        break;
    case BS_JUMP:
        f = o->vy < -0x300 ? BF_JUMP : o->vy < -0x180 ? BF_JUMP + 1 : o->vy < -0x80 ? BF_JUMP + 2 : o->vy < 0x180 ? BF_JUMP + 3 : o->vy < 0x300 ? BF_JUMP + 1 : BF_JUMP;
        if (o->aux && o->aux < 9) f = BF_AIR;
        if (o->aux == 5) { SOUND(0x25); fire(o, T_BASSHOT, -22, -7, -0x400, 0); }
        if (!o->aux) o->aux = bass_next();
        o->y += o->vy; o->vy += 0x40;
        if (o->y >= BS_Y << 8) { o->y = BS_Y << 8; next = BS_STAND; o->vx = 18; }
        break;
    case BS_ENOUGH:                                      /* (shot out of the air he lands first) */
        if (o->y < BS_Y << 8) { if (o->vy < 0) o->vy = 0; o->y += o->vy; o->vy += 0x40; f = BF_JUMP; o->timer = 0; if (o->y >= BS_Y << 8) o->y = BS_Y << 8; en_hold(o, f); return; }
        f = BF_ARMS + (t % 60 < 50 ? 0 : t / 4 % 4);
        if (t == 8) SOUND(0x0C);                         /* (his phase is in the RAM by now) */
        if (t == 150) { next = BS_GO; mm6_wily7_boss_down(o->stage, 110); SOUND(0x35); }
        break;
    default:
        f = t < 3 ? BF_BEAM + 2 : t < 6 ? BF_BEAM + 1 : BF_BEAM;
        if (t >= 6) o->y -= 8 << 8;
        if (o->y < 8 << 8) { o->fate = 2; return; }
    }
    en_hold(o, f);
    if (next >= 0) { o->phase = next; o->timer = 0; } else o->timer = t >= 239 ? 0 : t + 1;
}
static void opening_tick(int k)
{
    if (R(0x57) < OP_GRINDER && mm6x_group_on(k, M7_SW_OUT)) mm6_crossover_unswitch_group(k, M7_SW_OUT);
}
