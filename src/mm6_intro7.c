/* [MM7] Mega Man 7's screen before a boss stage, in place of MM6's "boss show".
 *
 * MM7, measured in the running game, frames from the first of the band: the band comes in from the right, 8 px a frame, over the stage
 * select; the boss follows from the left, 8 px a frame, to x 192; when he stands the rest of the select goes white and fades to black in
 * 32 frames, his name comes in from the right, 16 px a frame, and streaks fly to the left, two lines each, at 2, 4, 6 or 8 px a frame;
 * 38 frames after he stood he turns to his pose. It fades out 346 frames after the start.
 *
 * Here the select is already gone, so the band comes over black. The band's border (one packed block, 12 tiles), the name (sprite set
 * $7F) and the boss (mm6_enemies7x.c) are read from the player's ROM; the streaks' places are made up. MM7's picture is 224 lines high:
 * 9 lines lower here, so that the borders start and end with an attribute row; the name is 1 line higher. */
#include "mm6_intro7.h"
#include "mm6_crossover7.h"
#include "mm6_enemies7x.h"
#include "mm6_crossover.h"
#include <string.h>

enum { TOP = 80, BOTTOM = 152, NAME_X = 31, NAME_Y = 96, BOSS_X = 192, BOSS_Y = 121 };
enum { T_BAND = 16, T_BOSS = T_BAND + 33, T_STAND = T_BAND + 60, T_TURN = T_STAND + 38, T_END = T_BAND + 346 };
enum { BLOCK = 26, TILE = 400, NTILE = 12 };             /* the border in the stage select's block */

static int name_dots(int stage, uint8_t (*px)[96])       /* our colours 0-3 */
{
    static uint8_t s_px[MM6X_MM7_STAGES][16][96];
    static int have[MM6X_MM7_STAGES];
    if (!have[stage]) have[stage] = mm6_en7x_name(stage, s_px[stage]) ? 1 : -1;
    if (have[stage] > 0) memcpy(px, s_px[stage], sizeof s_px[stage]);
    return have[stage] > 0;
}
static const uint8_t *border(void)                       /* 256 x 8 dots: the upper border */
{
    /* its tiles, from 400; turned round (1) */
    static const uint8_t cell[32] = {0, 1, 0, 2, 3, 4, 5, 5, 5, 6, 7, 8, 9, 10, 11, 11, 10, 9, 8, 3, 4, 5, 5, 5, 6, 7, 2, 0, 1, 0, 2, 0};
    static const uint8_t k_of[16] = {0, 0, 1, 2, 1, 2, 3, 2, 2, 3, 2, 2, 2, 3, 2, 2};
    static uint8_t dot[8 * 256], data[0x4000];
    static int have;
    if (have) return have > 0 ? dot : NULL;
    const unsigned len = mm6x7_unpack(BLOCK, data, sizeof data);
    if (len < (TILE + NTILE) * 32) { have = -1; return NULL; }
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 256; ++x) {
            const int c = cell[x / 8], upright = c == 0 || c == 2;
            const uint8_t *g = data + (TILE + c) * 32 + 2 * (upright ? y : 7 - y);
            const int b = x / 8 == 16 ? x & 7 : 7 - (x & 7);
            dot[y * 256 + x] = k_of[(g[0] >> b & 1) | (g[1] >> b & 1) << 1 | (g[16] >> b & 1) << 2 | (g[17] >> b & 1) << 3];
        }
    have = 1;
    return dot;
}
int mm6_intro7_ready(int stage)
{
    if (stage >= MM6X_MM7X_FIRST - MM6X_MM7_FIRST) return 0;   /* (no Robot Master to show) */
    uint8_t px[16][96];
    return stage >= 0 && stage < MM6X_MM7_STAGES && mm6_en7x_ready(MM6X_MM7_FIRST + stage) && name_dots(stage, px) && border();
}
int mm6_intro7_end(void) { return T_END; }

static void streaks(int t, uint8_t (*dot)[256])
{
    static const struct { uint8_t speed, len, tail, body, end; } k[4] = {{2, 8, 2, 1, 1}, {8, 28, 6, 3, 2}, {4, 12, 4, 2, 1}, {6, 12, 4, 2, 1}};
    for (int i = 0; i < 32; ++i) {                       /* (none across line 32: the picture changes while the screen is about there) */
        const int y = i < 16 ? 5 * i : BOTTOM + 9 + 5 * (i - 16), kind = (i * 7 + i / 5) & 3, n = 2 + (i * 5 >> 2 & 1) - (kind == 1);
        for (int s = 0; s < n; ++s) {
            const int x0 = (i * 11 + s * (5 + (i & 3))) % 16 * 16 - k[kind].speed * t;
            for (int x = 0; x < k[kind].len; ++x)
                for (int l = 0; l < 2; ++l) dot[y + l][(x0 + x) & 255] = x < k[kind].len - k[kind].tail ? k[kind].body : k[kind].end;
        }
    }
}
void mm6_intro7_picture(int stage, int t, uint8_t (*dot)[256], uint8_t band[15])
{
    const uint8_t *edge = border();
    const int left = t < T_BAND ? 256 : t < T_BAND + 32 ? 248 - 8 * (t - T_BAND) : 0;
    memset(dot, 0, 240 * 256);
    for (int r = 0; r < 15; ++r) band[r] = r == NAME_Y / 16 ? 2 : r >= TOP / 16 && r <= BOTTOM / 16 ? 1 : 0;
    if (t >= T_STAND + 8) streaks(t, dot);
    for (int y = TOP; y < BOTTOM + 8; ++y)
        for (int x = left; x < 256; ++x)
            dot[y][x] = !edge || (y >= TOP + 8 && y < BOTTOM) ? 1 : edge[(y < TOP + 8 ? y - TOP : BOTTOM + 7 - y) * 256 + x];
    uint8_t px[16][96];
    const int in = t < T_STAND ? 256 : t < T_STAND + 14 ? 224 - 16 * (t - T_STAND) : 0;
    if (in < 256 && name_dots(stage, px))
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 96; ++x) if (px[y][x] != 1 && NAME_X + in + x < 256) dot[NAME_Y + y][NAME_X + in + x] = px[y][x];
}
int mm6_intro7_bg_colors(int stage, int t, uint8_t out[16])
{
    static const uint8_t pal[3][3] = {{0x02, 0x1C, 0x3B}, {0x01, 0x1C, 0x3B}, {0x01, 0x27, 0x30}}, white[4] = {0x30, 0x10, 0x00, 0x0F};
    static const uint8_t k_name[MM6X_MM7_STAGES] = {0x27, 0x21, 0x2A, 0x16, 0x28, 0x16, 0x24, 0x13};   /* the name's colour: Cloud Man orange, Freeze Man ice, Slash Man green, Spring Man red, Junk Man yellow, Turbo Man red, Burst Man pink, Shade Man violet */
    const int f = t - T_STAND, n = f < 0 ? 3 : f < 10 ? 0 : f < 20 ? 1 : f < 30 ? 2 : 3;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) out[4 * r + c] = c ? r % 3 == 2 && c == 2 ? k_name[stage] : pal[r % 3][c - 1] : white[n];
    return f == 0 || f == 10 || f == 20 || f == 30;
}
int mm6_intro7_boss(int stage, int t, int *pose, int *x, int *y)
{
    (void)stage;
    if (t < T_BOSS) return 0;
    const int at = BOSS_X - 8 * (T_STAND - t);
    *x = at < BOSS_X ? at : BOSS_X; *y = BOSS_Y;
    *pose = t < T_TURN ? 0 : t < T_TURN + 3 ? 1 : 2;
    return 1;
}
