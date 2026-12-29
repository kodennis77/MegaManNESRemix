/* [MM7] Slash Man (mm6_enemies7x.c includes it). 28 energy, on the floor at 22 px above it. As measured in the original:
 *   Hops towards the player, 45 frames and 87 px high, a long one of 128 px or a short one of 32. Lands he within 80 px he strikes: 20 frames to
 *     see it coming, then a wave of claws 48 px before him, 2 damage.
 *   After 640 frames, sooner when he is hit, he leaps to the nearer wall, from there to the other, and so on up through the ceiling. Five eggs fall
 *     from there, one every 48 frames. The one that hits is goo: it holds the player for 186 frames; every new button makes that shorter, and
 *     anything that hurts him ends it.
 *   Then he comes down the side he went to, claws in the wall (88 frames), and dives at the player, 6 px a frame. Again from the start.
 * phase: what he does, timer: its frames, aux: where he leaves the ceiling (1 right) */
enum { L_LAND, L_CLAW, L_STRIKE, L_CROUCH, L_HOP, L_LEAVE, L_LEAP, L_WALL, L_GONE, L_DOWN, L_DIVE, L_STOP };
enum { L_HOME = 208 - 22, L_LEFT = 33, L_RIGHT = 222, M_PAD = 5, M_SINCE = 6, M_HP = 7 };
enum { G_EGG, G_HOLDS, G_DROP };                         /* what a piece of T_GOO is */
static void drops(const Obj *o, int x, int y)
{
    static const int16_t v[3][2] = {{0x100, -0x380}, {-0x180, -0x200}, {0x200, -0x100}};
    for (int i = 0; i < 3; ++i) { const int s = en_spawn(o->stage, T_GOO, x, y, 0); if (s >= 0) { W(O_PHASE + s, G_DROP); W(O_AUX + s, i & 1); en_set_speed(s, x & 8 ? -v[i][0] : v[i][0], v[i][1]); } }
}
static void ai_slash(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (en_boss_hits(o) == 2) return;
    const int t = o->timer, page = px(o->x) & ~255;
    int x = px(o->x) & 255, f = 0, next = -1;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    o->hidden = 0;
    if (!m[M_HP]) { m[M_HP] = o->hp; m[M_SINCE] = 0; o->phase = L_CROUCH; }
    if (m[M_HP] != o->hp) { m[M_HP] = o->hp; m[M_SINCE] = (uint8_t)(m[M_SINCE] < 150 ? m[M_SINCE] + 10 : 160); }
    if (!(clock7() & 3) && m[M_SINCE] < 160) ++m[M_SINCE];
    switch (o->phase) {
    case L_LAND:
        if (!t) en_face_player(o);
        f = t < 3 ? 0 : 1;
        if (t == 5) { const int d = dist_x(o); next = m[M_SINCE] >= 160 ? L_LEAVE : d > -80 && d < 80 ? L_CLAW : L_CROUCH; }
        break;
    case L_CLAW: f = t < 20 ? 0 : t < 22 ? 9 : 10; if (t == 23) next = L_STRIKE; break;
    case L_STRIKE:
        f = t == 0 ? 11 : t == 2 ? 13 : t < 10 ? 12 : 9;
        if (!t) { SOUND(0x25); en_spawn(o->stage, T_CLAW, px(o->x) + (o->right ? 48 : -48), px(o->y), o->right); }
        if (t == 15) next = m[M_SINCE] >= 160 ? L_LEAVE : L_CROUCH;
        break;
    case L_CROUCH:
    case L_LEAVE:
        if (!t) en_face_player(o);
        f = t < 3 ? 1 : 0;
        if (t < 4) break;
        if (o->phase == L_CROUCH) { next = L_HOP; o->vy = -0x800; o->vx = mm6_tanks_random() & 1 ? 0x2D0 : 0xC0; if (!o->right) o->vx = -o->vx; }
        else { next = L_LEAP; o->right = x >= 128; o->vy = -0x800; o->vx = o->right ? 0x600 : -0x600; }
        break;
    case L_HOP:
        f = 2;
        o->x += o->vx; o->y += o->vy; o->vy += 0x5F;
        if (o->y >= L_HOME * 256 && o->vy > 0) { o->y = L_HOME * 256; next = L_LAND; o->vx = o->vy = 0; }
        break;
    case L_LEAP:
        f = 5 - (t + 1) / 4 % 4;
        o->x += o->vx; o->y += o->vy; o->vy += 0x40;
        x = px(o->x) & 255;
        if (px(o->x) < page + L_LEFT || px(o->x) > page + L_RIGHT) next = L_WALL;
        if (o->y < 30 * 256) { next = L_GONE; o->aux = (uint8_t)o->right; }
        break;
    case L_WALL:                                         /* (he looks at the room) */
        if (!t) { o->right ^= 1; SOUND(0x35); }
        f = t < 3 ? 6 : t < 7 ? 7 : t < 11 ? 8 : 7;
        if (t == 15) { next = L_LEAP; o->vy = -0x800; o->vx = o->right ? 0x600 : -0x600; }
        break;
    case L_GONE:
        o->hidden = 1; o->cls = 0; o->y = 24 * 256;
        if (t % 48 == 47 && t < 240) en_spawn(o->stage, T_GOO, page + 48 + 8 * (mm6_tanks_random() % 21), 40, 0);
        if (t == 163) { next = L_DOWN; o->x = (page + (o->aux ? L_RIGHT : L_LEFT + 2)) * 256; o->right = !o->aux; }
        break;
    case L_DOWN:                                         /* (the last two eggs fall while he comes) */
        f = t / 3 % 2 ? 17 : 6;
        if (t < 44) o->y += 0x145;
        if (o->y < 44 * 256) { o->hidden = 1; o->cls = 0; }
        if (t == 27 || t == 75) en_spawn(o->stage, T_GOO, page + 48 + 8 * (mm6_tanks_random() % 21), 40, 0);
        if (t == 87) {
            int d = dist_x(o), n = 1;
            en_face_player(o);
            if (d < 0) d = -d;
            if (d < 29) d = 29;
            while (36 * n * n < d * d + 106 * 106) ++n;
            o->right = !o->aux;
            o->vx = (o->right ? d : -d) * 256 / n; o->vy = (L_HOME * 256 - o->y) / n + 1;
            next = L_DIVE;
            SOUND(0x25);
        }
        break;
    case L_DIVE:
        f = t % 2 ? 14 : t % 4 ? 16 : 15;
        o->x += o->vx; o->y += o->vy;
        if (o->y >= L_HOME * 256) { o->y = L_HOME * 256; o->vx = o->vy = 0; next = L_STOP; }
        break;
    case L_STOP:
        f = t < 3 ? 3 : t < 7 ? 4 : t < 11 ? 5 : t < 16 ? 2 : 0;
        if (t == 17) { next = L_CROUCH; m[M_SINCE] = 0; }
        break;
    }
    if (px(o->x) < page + L_LEFT) o->x = (page + L_LEFT) * 256;
    if (px(o->x) > page + L_RIGHT) o->x = (page + L_RIGHT) * 256;
    en_hold(o, f);
    if (next < 0) o->timer = t + 1; else { o->phase = next; o->timer = 0; }
}
/* the wave of his claws: there for 6 frames (3 in the original) */
static void ai_claw(Obj *o)
{
    if (o->timer == 6) { o->fate = 2; return; }
    en_hold(o, o->timer++ / 2);
}
static void ai_goo(Obj *o)
{
    uint8_t *m = en_stage_ram();
    const int t = o->timer;
    o->cls = 0;
    if (o->phase == G_DROP) {
        en_hold(o, 9 + o->aux);
        en_gravity4(o); en_move_free(o);
        if (o->y > 232 << 8) o->fate = 2;
        return;
    }
    if (o->phase == G_HOLDS) {
        const int alive = R(O_TYPE) && R(O_HP) && !(R(O_HP) & 0x80), pad = R(0x40);
        const int last = !alive || m[M_HELD] <= 1 || R(0xA2) || en_slot_kind(FIRST_SLOT) != T_SLASH;
        en_hold(o, t < 5 ? 5 : t < 11 ? 6 : t < 15 ? 7 : 4 + 4 * (t / 8 % 2));
        if (t < 200) ++o->timer;
        o->x = en_get_x(0) + (5 << 8); o->y = en_get_y(0) + (10 << 8);
        if (pad & ~m[M_PAD] && m[M_HELD] > 4) m[M_HELD] = (uint8_t)(m[M_HELD] - 3);
        m[M_PAD] = (uint8_t)pad;
        if (!last) mm6_coop_mute();
        W(0x42, 0); W(0x43, 0); W(0x9A, 0);
        if (last) { m[M_HELD] = 0; drops(o, px(o->x), px(o->y) - 8); o->fate = 2; return; }
        W(0x40, 0); W(0x41, 0); W(0x99, 0); W(0x9E, 0);
        --m[M_HELD];
        return;
    }
    if (en_slot_kind(FIRST_SLOT) != T_SLASH) { o->fate = 2; return; }
    if (o->aux) {                                        /* broken on the floor: harmless */
        en_hold(o, t < 3 ? 1 : t < 7 ? 2 : t < 13 ? 3 : 11);
        if (++o->timer == 60) o->fate = 2;
        return;
    }
    en_hold(o, 0);
    en_gravity4(o); en_move_free(o);
    const int dx = dist_x(o), dy = dist_y(o);
    if (dx > -16 && dx < 16 && dy > -20 && dy < 20 && !m[M_HELD] && !R(0xA2) && en_player_placed()) {
        SOUND(0x3B);
        drops(o, px(o->x), px(o->y));
        o->phase = G_HOLDS; o->timer = 0; m[M_HELD] = 186; m[M_PAD] = 0xFF;
        return;
    }
    if (px(o->y) < 200) return;
    SOUND(0x35);
    o->y = 200 << 8; o->vy = 0; o->aux = 1; o->timer = 0;
    drops(o, px(o->x), 198);
}
