/* [MM7] Junk Man's stage (mm6_enemies7x.c includes it): what lives and moves there. Measured in the running original; what is ours is said where it is. */
/* The three cups fly to and fro, all at once: 232 frames' rest, 128 frames' way. World px. */
static const struct { int16_t x0, y0, x1, y1; } k_cup[] = {
    {20 * 256 + 96, 123, 20 * 256 + 64, 219}, {21 * 256 + 32, 107, 21 * 256 + 128, 139}, {22 * 256 + 64, 107, 21 * 256 + 224, 139},
};
static int junk_build(int s)
{
    for (unsigned i = 0; i < sizeof k_junk / sizeof k_junk[0]; ++i) if (!place(s, k_junk[i].type, k_junk[i].sub, k_junk[i].page, k_junk[i].x, k_junk[i].y)) return 0;
    return 1;
}
static void ai_barrel(Obj *o) { en_oneway(o); en_hold(o, 0); }
static void ai_magnet(Obj *o) { o->cls = 0; en_hold(o, 0); }

/* Under its hat 36 frames, it looks out, fires three shots, runs 21 frames towards him, hides. 95 frames in all. */
static void ai_met(Obj *o)
{
    static const uint8_t k[][2] = {{5, 11}, {4, 3}, {3, 3}, {0, 8}, {1, 3}, {2, 3}, {1, 3}, {7, 6}, {3, 6}, {8, 6}, {9, 3}, {3, 3}, {2, 3}, {3, 3}, {4, 3}, {5, 3}, {6, 3}, {5, 3}, {6, 3}, {5, 16}};
    static const int8_t feet[2] = {-6, 6};
    int t = o->timer, i = 0;
    if (!o->phase) { o->phase = 1; o->vy = 0x100; t = o->timer = 0; }
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    if (t < 14 || t >= 76) en_shield(o); else if (en_take_hits(o) == 2) return;
    o->timer = (t + 1) % 95;
    if (!t || t == 14) en_face_player(o);
    if (t == 25) { SOUND(0x25); fire(o, T_PELLET, -8, 2, -0x200, 0); fire(o, T_PELLET, -8, 2, -0x1A0, -0x120); fire(o, T_PELLET, -8, 2, -0x1A0, 0x120); }
    if (t >= 34 && t < 55 && en_solid(en_tile(o->stage, px(o->x) + (o->right ? 9 : -9), px(o->y) + 15)) && !en_solid(en_tile(o->stage, px(o->x) + (o->right ? 9 : -9), px(o->y)))) o->x += o->right ? 0x133 : -0x133;
    en_fall4(o, 11, -8, feet, 2);
    while (i < 19 && t >= k[i][1]) t -= k[i++][1];
    en_hold(o, k[i][0]);
}
/* The lift room: a Met on a propeller each 60 frames, at a place of its own; three at once, ten in all (the numbers are ours). After them the way out
 * opens (MM7: after 696 frames) */
static void ai_mets(Obj *o)
{
    static const uint8_t at[10] = {197, 204, 65, 117, 138, 132, 60, 170, 96, 190};
    o->hidden = 1; o->cls = 0;
    if (R(0x57) != J7_LIFT || R(0x56) || R(0x46F) != J7_LIFT) return;
    if (!o->phase) { o->phase = 1; mm6_crossover_unswitch_group(o->stage, M7_SW_OUT); }
    if (o->phase > 1 || ++o->timer < 60) return;
    o->timer = 0;
    if (o->aux < 10) { if (en_count(o->stage, T_PROP) < 3) { en_spawn(o->stage, T_PROP, (px(o->x) & ~255) + at[o->aux], 2, 0); ++o->aux; } return; }
    if (++o->aux < 12) return;
    SOUND(0x35); mm6_crossover_switch_group(o->stage, M7_SW_OUT); o->phase = 2;
}
/* Its shutters, each frame: the one to the left opens as he comes near and shuts behind him, the one to the right shuts behind him */
static void junk_shutters(int k)
{
    const int page = R(0x46F), x = R(0x486), in = page == J7_LIFT - 1 ? x >= 176 && R(0x4CB) > 120 : page == J7_LIFT && (x < 24 || R(0x56)), on = mm6x_group_on(k, M7_SW_IN);
    if (page > J7_LIFT || R(0x4B4)) return;
    if (in && !on) { SOUND(0x35); mm6_crossover_switch_group(k, M7_SW_IN); }
    if (!in && on) mm6_crossover_unswitch_group(k, M7_SW_IN);
}
/* Down 52 frames, still for 48, where it fires at him, and on down */
static void ai_prop(Obj *o)
{
    if (en_take_hits(o) == 2) return;
    const int t = o->timer;
    en_hold(o, t & 3);
    o->timer = t == 250 ? 103 : t + 1;
    if (t < 52 || t >= 100) o->y += 0x140;
    if (t == 76) {
        int dx = dist_x(o), dy = dist_y(o), n = 1;
        while (4 * n * n < dx * dx + dy * dy) ++n;
        const int s = en_spawn(o->stage, T_PELLET, px(o->x), px(o->y) + 8, 0);
        if (s >= 0) en_set_speed(s, dx * 256 / n, dy * 256 / n);
        SOUND(0x25);
    }
    if (o->y > 238 << 8) o->fate = 2;
}
/* A cockroach. It runs 40 frames at 1.5 px, stands 20, turns; at a wall it goes up that. Where he is near (how near is ours) it takes wing and
 * flies at him, faster and faster. phase: 0 not yet, 1 on the floor, 2 on a wall, 3 at a ceiling, 4 opens its wings, 5 flies, 6 from the floor onto a wall. aux, from the list: 0 floor,
 * 1 ceiling, 2 and 3 wall */
static void ai_roach(Obj *o)
{
    static const int8_t feet[2] = {-7, 7};
    static const uint8_t rest[4] = {0, 1, 0, 2}, turn[4] = {11, 12, 13, 14};
    #define S7(dx_, dy_) en_solid(en_tile(o->stage, px(o->x) + (dx_), px(o->y) + (dy_)))
    if (!o->phase) {
        o->phase = 1; o->timer = 0; o->vy = 0x100; o->right = 0;
        if (!S7(0, 14) && !S7(0, 26)) { if (S7(0, -14)) o->phase = 3; else if (S7(-14, 0)) { o->phase = 2; o->right = 0; } else if (S7(14, 0)) { o->phase = 2; o->right = 1; } }
    }
    if (en_take_hits(o) == 2) return;
    const int dx = dist_x(o), dy = dist_y(o), ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, t = o->timer++;
    if (o->phase && o->phase < 4 && t > 40 && ax < 88 && ay < 112) { o->phase = 4; o->timer = 0; en_face_player(o); }
    switch (o->phase) {
    case 1:
        if (t < 40) {
            en_hold(o, 6 + t / 2 % 5);
            o->x += o->right ? 0x180 : -0x180;
            if (S7(o->right ? 14 : -14, 0)) { o->phase = 6; o->timer = 0; break; }
            if (!S7(o->right ? 10 : -10, 14)) o->right ^= 1;
        } else { en_hold(o, rest[(t - 40) / 5 & 3]); if (t >= 59) { o->timer = 0; o->right ^= 1; } }
        en_fall4(o, 8, -8, feet, 2);
        break;
    case 2:
        en_hold(o, 23 + (t / 3 & 1));
        if (t % 80 < 20 && !S7(0, -22)) o->y -= 0x100;
        else if (t % 80 >= 40 && t % 80 < 60 && !S7(0, 22)) o->y += 0x100;
        if (t >= 239) o->timer = 80;
        break;
    case 3: en_hold(o, 5); if (t >= 239) o->timer = 80; break;
    case 6: en_hold(o, turn[t / 6 & 3]); if (t == 21) { o->y -= 8 << 8; o->phase = 2; o->timer = 0; } break;
    case 4: en_hold(o, 20 + (t & 7) / 4); if (t >= 12) { o->phase = 5; o->timer = 0; o->vx = o->vy = 0; } break;
    default:
        en_hold(o, 15 + t % 3);
        if (t > 200) { o->timer = 199; } else { en_face_player(o); o->vx += dx < 0 ? -0x12 : 0x12; o->vy += dy < 0 ? -0x10 : 0x10; }
        if (o->vx > 0x300) o->vx = 0x300;
        if (o->vx < -0x300) o->vx = -0x300;
        if (o->vy > 0x180) o->vy = 0x180;
        if (o->vy < -0x180) o->vy = -0x180;
        en_move_free(o);
    }
    #undef S7
}
/* The welder: he sits and makes cockroaches, two at once (how often is ours) */
static void ai_welder(Obj *o)
{
    static const int8_t feet[2] = {-8, 8};
    if (!o->phase) { o->phase = 1; o->timer = 60; o->vy = 0x100; }
    if (en_take_hits(o) == 2) return;
    en_face_player(o);
    en_hold(o, 0);
    en_fall4(o, 22, -16, feet, 2);
    if (++o->timer < 130) return;
    o->timer = 0;
    if (en_count(o->stage, T_ROACH) < 2 && en_spawn(o->stage, T_ROACH, px(o->x) + (o->right ? 20 : -20), px(o->y) + 12, o->right) >= 0) SOUND(0x3B);
}
/* The scrap snake: a leap of 91 px out of the scrap, 26 px high, 265 frames from one to the next, by turns to the left and to the right (MM7: from where
 * he stands). Its body goes the same way, 13 frames apart (five balls, at two thirds of their size: MM6 has 64 sprites). The head has its clock in vx, a ball the head's slot; vy: the middle */
enum { SNAKE_T = 265, SNAKE_GAP = 11 };
static void snake_at(Obj *o, int t, int mid)
{
    const int leap = (t + 2 * SNAKE_T) % SNAKE_T, left = ((t + 2 * SNAKE_T) / SNAKE_T) & 1;
    o->hidden = leap > 91;
    o->right = !left;
    if (o->hidden) { o->x = mid * 256; o->y = 210 << 8; return; }
    o->x = (mid + (left ? 45 - leap : leap - 45)) * 256;
    o->y = (210 << 8) - 30 * 256 * (45 * 45 - (leap - 45) * (leap - 45)) / (45 * 45);
}
static void ai_snake(Obj *o)
{
    if (!o->phase) {
        o->phase = 1; o->vy = px(o->x) - 5; o->vx = SNAKE_T - 30;
        for (int i = 1; i <= 5; ++i) { const int s = en_spawn(o->stage, T_LINK, o->vy, 210, 0); if (s >= 0) { W(O_AUX + s, i); en_set_speed(s, o->slot, o->vy); } }
    }
    snake_at(o, o->vx, o->vy);
    o->vx = (o->vx + 1) % (2 * SNAKE_T);
    en_hold(o, o->vx / 8 & 1);
    o->cls = (uint8_t)(o->hidden ? 0 : 0x10 | o->kd->contact);
    if (!o->hidden) en_take_hits(o);
}
static void ai_link(Obj *o)
{
    if (en_slot_kind(o->vx) != T_SNAKE) { o->fate = o->hidden ? 2 : 5; return; }
    snake_at(o, (R(O_VX + o->vx) << 8 | R(O_VXSUB + o->vx)) + 2 * SNAKE_T - SNAKE_GAP * o->aux, o->vy);
    o->cls = (uint8_t)(o->hidden ? 0 : 0xD0 | o->kd->contact);
    en_hold(o, 0);
}
/* where cup i is */
static void cup_at(int i, int *x, int *y)
{
    const int t = clock7() % 720, a = t < 232 ? 0 : t < 360 ? t - 232 : t < 592 ? 128 : 720 - t;
    *x = k_cup[i].x0 * 256 + (k_cup[i].x1 - k_cup[i].x0) * 2 * a; *y = k_cup[i].y0 * 256 + (k_cup[i].y1 - k_cup[i].y0) * 2 * a;
}
/* A heap of scrap with a robot in it falls on it once in its round, where he is about */
static void ai_cup(Obj *o)
{
    const int32_t x0 = o->x, y0 = o->y;
    int x, y;
    const int first = !o->phase;
    if (first) { o->phase = 1; o->aux = px(o->x) / 256 == 20 ? 0 : (px(o->x) & 255) < 100 ? 1 : 2; }
    const int ride = en_rider(o);
    cup_at(o->aux, &x, &y);
    o->x = x; o->y = y;
    en_oneway(o);
    if (!first) en_carry(o, ride, x0, y0);
    const int t = clock7() % 720;
    if (t == 380 + 40 * o->aux && !ride && dist_x(o) > -170 && dist_x(o) < 170) { const int s = en_spawn(o->stage, T_PILE, px(x), 2, 0); if (s >= 0) W(O_AUX + s, o->aux); }
    en_hold(o, clock7() / 2 % 7 + (en_count(o->stage, T_PILE) ? 7 : 0));
}
static void ai_pile(Obj *o)
{
    int x, y;
    if (en_take_hits(o) == 2) return;
    en_hold(o, 0);
    cup_at(o->aux, &x, &y);
    if (!o->phase) {
        o->y += o->vy; o->vy += 0x33;
        if (o->y < y - (31 << 8)) return;
        o->phase = 1; o->timer = 0; SOUND(0x35);
    }
    o->x = x; o->y = y - (31 << 8);
    if (++o->timer < 90) return;
    o->timer = 0;
    for (int i = 0; i < 2; ++i) { const int s = en_spawn(o->stage, T_HAND, px(o->x) + (i ? 14 : -14), px(o->y), i); if (s >= 0) en_set_speed(s, i ? 0x200 : -0x200, 0); }
    SOUND(0x25);
}

/* ---- Junk Man -------------------------------------------------------------- *
 * As measured in the original, over and over:
 *   he jumps and lands so hard that five boxes of scrap fall, 32 frames apart;
 *   he draws scrap to his magnet arm, 160 frames long, and throws the heap; it lies at the wall for some time;
 *   he leaps out at the top, turning, and comes down on the player;
 *   scrap goes round him; he jumps, and sends it off;
 *   he jumps at the player twice, and once more, throwing a box down at him; all that twice.
 * He is at three quarters of his size, his heap at two thirds (MM6 has 64 sprites). phase: what he does, timer: its frames, aux: how often. */
enum { JM_CALL, JM_RAIN, JM_DRAW, JM_HEAP, JM_LEAP, JM_SHIELD, JM_HOP, JM_SEND, JM_WAIT, JM_JUMPS, JM_TOSS };
enum { JM_FLOOR = 208 - 32, J_SENT = 7 };                 /* stage RAM: the scrap round him is sent off: 1 left, 2 right */
enum { S_FALL, S_THROWN, S_BIT, S_DRAWN, S_ROUND };        /* a piece of scrap: vx, vy its speed, aux: that and 8 * its number */
#define FRAME(...) do { static const uint8_t k[][2] = {__VA_ARGS__}; f = frame_at(k, sizeof k / sizeof k[0], t); } while (0)
static int scrap(const Obj *o, int how, int n, int x, int y, int vx, int vy)
{
    const int s = en_spawn(o->stage, T_SCRAP, x, y, 0);
    if (s >= 0) { W(O_AUX + s, how | n << 3); en_set_speed(s, vx, vy); }
    return s;
}
static int jm_flies(Obj *o)                                 /* 1: he has landed */
{
    const int x = px(o->x) & 255;
    o->x += o->vx; o->y += o->vy; o->vy += 0x3B;
    if ((x < 32 && o->vx < 0) || (x > 224 && o->vx > 0)) o->vx = -o->vx;
    if (o->vy <= 0 || o->y < JM_FLOOR << 8) return 0;
    o->y = JM_FLOOR << 8; o->vx = o->vy = 0; SOUND(0x35);
    return 1;
}
static void ai_junk(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (en_boss_hits(o) == 2) return;
    const int t = o->timer, page = px(o->x) & ~255;
    int f = 0, next = -1, then = t + 1;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    switch (o->phase) {
    case JM_CALL:
        FRAME({6, 7}, {5, 6}, {1, 2}, {0, 17}, {2, 14}, {4, 32}, {2, 6}, {0, 5}, {1, 6}, {0, 4}, {1, 4}, {0, 2}, {1, 2}, {0, 9});
        if (t == 32) { o->vy = -0x680; SOUND(0x25); }
        if (t >= 32 && t < 130 && (t == 32 || o->y < JM_FLOOR << 8)) jm_flies(o);
        if (t == 131) next = JM_RAIN;
        break;
    case JM_RAIN:
        if (t < 160 && t % 32 == 0) {
            static const uint8_t at[4] = {64, 128, 192, 224};
            const int x = t % 64 ? at[mm6_tanks_random() & 3] : px(o->x) - page + dist_x(o);   /* (every second one over him: ours) */
            scrap(o, S_FALL, 0, page + (x < 28 ? 28 : x > 228 ? 228 : x), 2, 0, 0);
        }
        if (t == 163) next = JM_DRAW;
        break;
    case JM_DRAW:
        if (!t) en_face_player(o);
        if (t < 32) f = 3; else f = 9 + (t - 32) / 5 % 8;
        if (t >= 76 && t < 190 && t % 12 == 4) {
            const int side = mm6_tanks_random() & 1, tx = px(o->x) + (o->right ? 36 : -36), x = side ? page + 240 : page + 16;
            scrap(o, S_DRAWN, t / 12 & 7, x, 200, (tx - x) * 256 / 32, -36 * 256 / 32);
        }
        if (t == 96) { const int s = en_spawn(o->stage, T_HEAP, px(o->x) + (o->right ? 36 : -36), px(o->y) - 6, o->right); if (s < 0) break; SOUND(0x3B); }
        if (t == 223) next = JM_HEAP;
        break;
    case JM_HEAP: FRAME({7, 6}, {9, 8}, {17, 16}, {18, 2}, {19, 1}, {20, 48}, {18, 2}, {17, 15}); if (t == 32) SOUND(0x25); if (t == 97) next = JM_LEAP; break;
    case JM_LEAP:
        if (t < 31) { f = t < 3; break; }
        f = 21 + (t - 31) / 2 % 8;
        if (t == 31) { o->vy = -0x900; SOUND(0x25); }
        if (t < 120) { if (o->y > -(48 << 8)) { o->y += o->vy; o->vy -= 0x2B; } else { o->hidden = 1; o->cls = 0; } break; }
        if (t < 172) { o->hidden = 1; o->cls = 0; if (t == 150) { const int x = px(o->x) - page + dist_x(o); o->x = (page + (x < 32 ? 32 : x > 224 ? 224 : x)) * 256; o->y = -(48 << 8); o->vy = 0; } break; }
        o->y += o->vy; o->vy += 0x90;
        if (o->y >= JM_FLOOR << 8) {
            o->y = JM_FLOOR << 8; o->vy = 0; SOUND(0x35); next = JM_SHIELD; f = 1;
            for (int i = 0; i < 4; ++i) scrap(o, S_BIT, i, px(o->x), JM_FLOOR + 16, (i - 2) * 0xC0 + 0x60, -0x300 - (i & 1) * 0x100);
        }
        break;
    case JM_SHIELD:
        f = 3; m[J_SENT] = 0;
        if (t == 20) { SOUND(0x3B); for (int i = 0; i < 6; ++i) scrap(o, S_ROUND, i, px(o->x), px(o->y), 0, 0); }
        if (t == 64) next = JM_HOP;
        break;
    case JM_HOP: case JM_JUMPS:
        f = t < 3 ? 1 : t < 16 ? 0 : 2;
        if (t == 15) { en_face_player(o); o->vx = o->right ? 0x200 : -0x200; o->vy = -0x5A4; SOUND(0x25); }
        if (t >= 16 && t < 100) { then = jm_flies(o) ? 100 : 16; break; }
        if (t >= 100) f = t >= 103;
        if (t == 116) next = o->phase == JM_HOP ? JM_SEND : ++o->aux % 3 == 2 ? JM_TOSS : JM_JUMPS;
        break;
    case JM_SEND:
        if (!t) en_face_player(o);
        FRAME({6, 9}, {5, 8}, {8, 5}, {9, 4}, {7, 38});
        if (t == 17) { m[J_SENT] = o->right ? 2 : 1; SOUND(0x25); }
        if (t == 63) { next = JM_WAIT; o->aux = 0; }
        break;
    case JM_WAIT: f = 3; if (t == (o->aux ? 15 : 31)) next = JM_JUMPS; break;
    case JM_TOSS:
        f = t < 3 ? 1 : 0;
        if (t < 15) break;
        if (t == 15) { en_face_player(o); o->vx = o->right ? 0x200 : -0x200; o->vy = -0x5A4; SOUND(0x25); f = 2; break; }
        if (t < 100) {
            const int a = t - 16;
            f = a < 8 ? 2 : a < 26 ? 29 : a < 28 ? 30 : a < 29 ? 31 : a < 31 ? 32 : a < 33 ? 33 : a < 45 ? 34 : 2;
            if (a == 20) en_face_player(o);
            if (a == 26) {
                int dx = dist_x(o), dy = dist_y(o), n = 1;
                while (60 * n * n < dx * dx + dy * dy) ++n;
                scrap(o, S_THROWN, 0, px(o->x), px(o->y) - 16, dx * 256 / n, (dy + 16) * 256 / n);
                SOUND(0x25);
            }
            if (jm_flies(o)) then = 100;
            break;
        }
        f = t >= 103;
        if (t == 116) { ++o->aux; next = o->aux == 6 ? JM_CALL : JM_WAIT; if (next == JM_CALL) o->aux = 0; }
        break;
    }
    if (px(o->x) < page + 28) o->x = (page + 28) * 256;
    if (px(o->x) > page + 228) o->x = (page + 228) * 256;
    en_hold(o, f);
    if (next >= 0) { o->phase = (uint8_t)next; o->timer = 0; } else o->timer = then;
}
#undef FRAME
static void ai_scrap(Obj *o)
{
    const int how = o->aux & 7, n = o->aux >> 3;
    if (en_slot_kind(FIRST_SLOT) != T_JUNK) { o->fate = 2; return; }
    const int t = o->timer++;
    en_hold(o, how == S_FALL || how == S_THROWN ? 8 : how == S_ROUND ? n % 4 : n % 8);
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    if (how == S_ROUND) {                                   /* 48 frames a round, 26 to 44 px from his middle */
        const uint8_t sent = en_stage_ram()[J_SENT];
        if (!o->phase) { o->phase = 1; o->vx = 0; }
        o->cls = (uint8_t)(0x10 | o->kd->contact);
        o->hitbox = (uint8_t)en_hitbox(10, 10);
        if (en_take_hits(o) == 2) return;
        if (sent) { o->vx += sent == 2 ? 0x34 : -0x34; if (o->vx > 300 * 16 || o->vx < -300 * 16) { o->fate = 2; return; } }   /* (vx: how far, 1/16 px) */
        const int r = t < 20 ? 6 + 2 * t : 44 - (t / 24 & 1 ? 24 - t % 24 : t % 24) / 2;
        if (!sent) { o->x = en_get_x(FIRST_SLOT); o->y = en_get_y(FIRST_SLOT); o->phase = 1; }
        const int a = t + n * 8;
        /* (its middle: his, until it is sent off; from then on it goes on from there) */
        if (sent && o->phase == 1) { o->phase = 2; o->hp = 1; en_stage_ram()[8 + n] = (uint8_t)(px(en_get_x(FIRST_SLOT)) & 255); en_stage_ram()[14 + n] = (uint8_t)px(en_get_y(FIRST_SLOT)); }
        if (sent) { o->x = ((px(en_get_x(FIRST_SLOT)) & ~255) + en_stage_ram()[8 + n]) * 256 + o->vx * 16; o->y = en_stage_ram()[14 + n] << 8; }
        o->x += r * sine(a % 48 + 12, 48); o->y += r * sine(a % 48, 48) * 3 / 4;
        if (t == 240) o->timer = 193;
        return;
    }
    en_move_free(o);
    if (how == S_FALL) o->vy += 0x46;
    if (how == S_BIT) { o->cls = 0; o->vy += 0x30; if (o->y > 210 << 8) o->fate = 2; return; }
    if (how == S_DRAWN) { o->cls = 0; if (t >= 31) o->fate = 2; return; }
    if (o->y < 198 << 8) return;
    o->fate = 2; SOUND(0x35);
    for (int i = 0; i < 3; ++i) scrap(o, S_BIT, (i + t) & 7, px(o->x), 196, (i - 1) * 0x90 + 0x20, -0x240 - i * 0x60);
}
/* The heap at his magnet: small, bigger, big after 32 frames each; thrown after 160; then it lies there 240 frames, or until it is shot */
static void ai_heap(Obj *o)
{
    if (en_slot_kind(FIRST_SLOT) != T_JUNK) { o->fate = 2; return; }
    const int t = o->timer++, page = px(o->x) & ~255;
    en_hold(o, o->phase ? (t & 4 && t < 100 ? 3 : 2) : t < 32 ? 0 : t < 64 ? 1 : t & 4 ? 3 : 2);
    if (t < 64 && !o->phase) o->hitbox = (uint8_t)en_hitbox(16, 16);
    if (en_take_hits(o) == 2) return;
    if (!o->phase) { if (t == 160) { o->phase = 1; o->timer = 0; o->vx = o->right ? 0x180 : -0x180; o->vy = 0; } return; }
    if (o->vx) o->vx += o->vx > 0 ? 0x10 : -0x10;
    o->x += o->vx; o->y += o->vy; o->vy += 0x30;
    if (o->y > 192 << 8) { o->y = 192 << 8; o->vy = 0; }
    if (px(o->x) < page + 36) { o->x = (page + 36) * 256; o->vx = 0; }
    if (px(o->x) > page + 220) { o->x = (page + 220) * 256; o->vx = 0; }
    if (t == 240) o->fate = 5;
}
