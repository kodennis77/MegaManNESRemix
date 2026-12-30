/* Mega Man 7's stages, read from the player's own ROM (--mm7-rom FILE). Nothing of the ROM is in this source: it holds offsets, the
 * decoded format and what is ours, the NES colours. tools/crossover/mm7/MM7_STAGES.md describes the format, mm7lib.py there reads it too.
 *
 * File offsets are the HiROM address & $3FFFFF. A stage's front map is a grid of rooms of 256 x 256 px; a room is 8 x 8 structures of 2 x 2
 * blocks; a block is four SNES tilemap words and one collision byte. Tiles and palettes: the stage's first set of each. */
#include "mm6_crossover7.h"
#include "mm6_net.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ROM_SIZE = 0x200000, MM7_FNV = 0x436C09AC, STAGES = 14, VRAM = 0x8000, BG_WORD = 0x1000, FIRST_SET = 0x10,
       PAL_SETS = 0x8456, ROOMS = 0x914F, ROOM_WORDS = 0x9179, FG_MAP = 0x9195, BG_MAP = 0x91B1, BLOCKS = 0x91CD, ATTRS = 0x91F7,
       PACKED = 0xE993, PACKED_COUNT = 184, TILE_SETS = 0xED2B, STAGE_PALS = 0xFB04, STRUCTS = 0xA5600 };

static uint8_t *s_rom;
static struct { int stage; uint32_t map, rooms, structs, blocks, attrs; unsigned nrooms, w, h; } S;
static uint8_t s_vram[VRAM], s_rgb[128 * 3];

/* (reads outside the ROM are 0: all offsets come from its own tables) */
static unsigned u8(uint32_t a) { return a < ROM_SIZE ? s_rom[a] : 0; }
static unsigned u16(uint32_t a) { return u8(a) | u8(a + 1) << 8; }
static uint32_t ptr(uint32_t a) { return (u16(a) | (uint32_t)u8(a + 2) << 16) & 0x3FFFFF; }

int mm6_crossover_set_mm7_rom(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    long n = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    const long head = n == ROM_SIZE + 512 ? 512 : 0;
    uint8_t *d = n == ROM_SIZE + head ? malloc(ROM_SIZE) : NULL;
    int ok = d && !fseek(f, head, SEEK_SET) && fread(d, 1, ROM_SIZE, f) == ROM_SIZE;
    fclose(f);
    uint32_t h = 2166136261u;
    for (int i = 0; ok && i < ROM_SIZE; ++i) h = (h ^ d[i]) * 16777619u;
    if (!ok || h != MM7_FNV) { free(d); fprintf(stderr, "[crossover] %s is not Mega Man 7 (USA)\n", path); return 0; }
    mm6_net_file(MM7_FNV);
    free(s_rom);
    s_rom = d;
    return 1;
}
int mm6_crossover_has_mm7(void) { return s_rom != NULL; }

/* LZ: a control byte, high bit first; 1 = a copy (6 bits length, 10 bits distance), 0 = a byte. Its length, 0 when it is not good */
static unsigned unpack(unsigned index, uint8_t *out, unsigned cap)
{
    if (index >= PACKED_COUNT) return 0;
    uint32_t src = ptr(PACKED + 5 * index);
    const unsigned size = u16(PACKED + 5 * index + 3);
    if (size > cap) return 0;
    for (unsigned n = 0; n < size; ) {
        const unsigned ctrl = u8(src++);
        for (int bit = 7; bit >= 0 && n < size; --bit) {
            if (!(ctrl >> bit & 1)) { out[n++] = (uint8_t)u8(src++); continue; }
            unsigned len = u8(src) >> 2;
            const unsigned back = (u8(src) & 3) << 8 | u8(src + 1);
            src += 2;
            if (!len || !back || back > n || n + len > size) return 0;
            for (; len; --len, ++n) out[n] = out[n - back];
        }
    }
    return size;
}
static int load_tiles(int stage)
{
    static uint8_t data[0x10000];
    uint32_t a = u16(TILE_SETS + 2 * (FIRST_SET + (unsigned)stage));
    const unsigned len = unpack(u8(a++), data, sizeof data);
    unsigned at = 0;
    memset(s_vram, 0, sizeof s_vram);
    for (unsigned c = 1; c < 16; ++c)                   /* tiles 1-15 are in no set: MM7 makes them itself, each all of its colour (the insides of clouds and walls) */
        for (unsigned i = 0; i < 32; ++i) s_vram[32 * c + i] = c >> ((i >= 16) * 2 + (i & 1)) & 1 ? 0xFF : 0;
    for (; len && !(u8(a) & 1); a += 4) {
        const unsigned size = u16(a), word = u16(a + 2), to = (word - BG_WORD) * 2;
        if (word < BG_WORD || to + size > VRAM || at + size > len) return 0;
        memcpy(s_vram + to, data + at, size);
        at += size;
    }
    return at != 0;
}
static int add_colours(unsigned set, unsigned first, unsigned n, uint8_t *rgb)
{
    int any = 0;
    for (uint32_t p = u16(PAL_SETS + 2 * set); u8(p); p += 4)
        for (unsigned k = 0; k < u8(p); ++k) {
            const unsigned to = u8(p + 3) + k - first, c = u16((0x40000 | u16(p + 1)) + 2 * k);
            for (unsigned i = 0; to < n && i < 3; ++i) rgb[to * 3 + i] = (uint8_t)((c >> (5 * i) & 31) * 255 / 31);
            any |= to < n;
        }
    return any;
}
static int colours(unsigned set, unsigned first, unsigned n, uint8_t *rgb) { memset(rgb, 0, n * 3); return add_colours(set, first, n, rgb); }
unsigned mm6x7_u8(uint32_t a) { return s_rom ? u8(a) : 0; }
unsigned mm6x7_u16(uint32_t a) { return s_rom ? u16(a) : 0; }
uint32_t mm6x7_ptr(uint32_t a) { return s_rom ? ptr(a) : 0; }
unsigned mm6x7_unpack(unsigned index, uint8_t *out, unsigned cap) { return s_rom ? unpack(index, out, cap) : 0; }
int mm6x7_colours(unsigned set, uint8_t rgb[16 * 3]) { return s_rom && colours(set & 0xFF, 128 + 16 * (set >> 8), 16, rgb); }   /* (sprites: 128 up) */
int mm6x7_more_colours(unsigned set, uint8_t rgb[128 * 3]) { return s_rom && add_colours(set, 0, 128, rgb); }
/* The stage select's portraits: one packed block, 16 tiles a row; a picture is 6 x 6 tiles, its last two columns from a place of their own */
int mm6x7_portrait(int cell, uint8_t rgb[48][48][3])
{
    enum { BLOCK = 26, SET = 0x20 };
    static const struct { uint8_t left, right, pal; } k[9] = {{204, 104, 4}, {0, 4, 3}, {12, 96, 4}, {6, 10, 4}, {0, 0, 0}, {192, 196, 6}, {198, 202, 3}, {106, 110, 5}, {98, 102, 3}};
    static uint8_t data[0x4000], pal[128 * 3];
    if (!s_rom || cell < 0 || cell > 8 || cell == 4) return 0;
    const unsigned len = unpack(BLOCK, data, sizeof data);
    if (!len || !colours(SET, 0, 128, pal)) return 0;
    for (int y = 0; y < 48; ++y)
        for (int x = 0; x < 48; ++x) {
            const int c = x / 8;
            const unsigned at = 32u * (unsigned)((c < 4 ? k[cell].left + c : k[cell].right + c - 4) + 16 * (y / 8)) + 2u * (unsigned)(y & 7);
            if (at + 17 >= len) return 0;
            const int b = 7 - (x & 7);
            const int v = (data[at] >> b & 1) | (data[at + 1] >> b & 1) << 1 | (data[at + 16] >> b & 1) << 2 | (data[at + 17] >> b & 1) << 3;
            memcpy(rgb[y][x], pal + 3 * (16 * k[cell].pal + v), 3);
        }
    return 1;
}
int mm6x7_open(int stage)
{
    if (!s_rom || stage < 0 || stage >= STAGES) return 0;
    const unsigned s = (unsigned)stage;
    S.map = 0x10000 | u16(FG_MAP + 2 * s);
    S.w = u8(S.map); S.h = u8(S.map + 1);
    S.rooms = ptr(ROOMS + 3 * s); S.nrooms = u16(ROOM_WORDS + 2 * s) / 64;
    S.structs = STRUCTS + ptr(STRUCTS + 3 * s);
    S.blocks = ptr(BLOCKS + 3 * s); S.attrs = ptr(ATTRS + 3 * s);
    S.stage = stage;
    return S.w && S.h && load_tiles(stage);
}
/* Blocks we put elsewhere: w x h from (x, y) of the room go `right` columns to the right and leave air (or `fill`); 16: they go away */
static const struct { uint8_t stage, gx, gy, x, y, w, h, right; uint16_t fill; } k_edit[] = {
    /* Slash Man: the ladder of the left half goes to the right one (the camera must stand still there); the right ladder leads to a room we leave out */
    {5, 14, 5, 6, 0, 3, 3, 2, 0}, {5, 14, 4, 6, 10, 3, 6, 2, 0}, {5, 15, 4, 11, 11, 3, 5, 16, 0}, {5, 15, 4, 12, 10, 1, 1, 16, 0x12B},
    {5, 17, 3, 0, 0, 14, 3, 16, 0},                      /* the clouds where the big dinosaur is: it needs their colours */
    /* the opening stage: the darker strip of the sky */
    {0, 12, 2, 0, 0, 16, 2, 0, 0}, {0, 13, 2, 0, 0, 16, 2, 0, 0}, {0, 14, 2, 0, 0, 16, 2, 0, 0}, {0, 15, 2, 0, 0, 16, 2, 0, 0}, {0, 16, 2, 0, 0, 16, 2, 0, 0},
    /* Shade Man: the rooms on the right of the red halls are left out (the camera must stand still for the ladders) */
    {6, 12, 3, 15, 6, 1, 6, 16, 59}, {6, 12, 2, 15, 4, 1, 4, 16, 59},
};
/* Shade Man, the big hall's climb: the original goes on up by a jump out of the picture; here the ladder leads on into the room above, whose floor is level now */
static const struct { uint8_t stage, gx, gy, x, y, w; uint16_t t[8]; } k_put[] = {
    {6, 6, 6, 2, 0, 8, {72, 49, 50, 59, 121, 258, 65, 66}}, {6, 6, 6, 2, 1, 8, {72, 49, 50, 59, 116, 59, 58, 59}}, {6, 6, 6, 2, 2, 4, {72, 49, 50, 59}},
    {6, 6, 5, 2, 14, 8, {243, 42, 244, 221, 219, 220, 220, 221}}, {6, 6, 5, 2, 15, 8, {72, 49, 50, 59, 116, 59, 58, 59}},
};
static void edit(int gx, int gy, uint16_t block[16][16])
{
    for (unsigned i = 0; i < sizeof k_put / sizeof k_put[0]; ++i)
        if (k_put[i].stage == S.stage && k_put[i].gx == gx && k_put[i].gy == gy)
            for (int x = 0; x < k_put[i].w; ++x) block[k_put[i].y][k_put[i].x + x] = k_put[i].t[x];
    for (unsigned i = 0; i < sizeof k_edit / sizeof k_edit[0]; ++i) {
        if (k_edit[i].stage != S.stage || k_edit[i].gx != gx || k_edit[i].gy != gy) continue;
        for (int y = k_edit[i].y; y < k_edit[i].y + k_edit[i].h; ++y)
            for (int x = k_edit[i].x + k_edit[i].w - 1; x >= k_edit[i].x; --x) {
                if (x + k_edit[i].right < 16) block[y][x + k_edit[i].right] = block[y][x];
                block[y][x] = k_edit[i].fill;
            }
    }
}
int mm6x7_room_at(unsigned n, uint16_t block[16][16])
{
    if (n >= S.nrooms) return 0;
    for (unsigned i = 0; i < 64; ++i) {
        const uint32_t st = S.structs + u16(S.rooms + 128 * n + 2 * i);
        for (unsigned q = 0; q < 4; ++q) block[i / 8 * 2 + q / 2][i % 8 * 2 + q % 2] = (uint16_t)u16(st + 2 * q);
    }
    return 1;
}
int mm6x7_room(int gx, int gy, uint16_t block[16][16])
{
    if (gx < 0 || gy < 0 || (unsigned)gx >= S.w || (unsigned)gy >= S.h) return 0;
    if (!mm6x7_room_at(u8(S.map + 2 + S.w * (unsigned)gy + (unsigned)gx), block)) return 0;
    edit(gx, gy, block);
    return 1;
}
int mm6x7_back(int gx, int gy, uint16_t block[16][16])
{
    const uint32_t map = 0x10000 | u16(BG_MAP + 2 * (unsigned)S.stage);
    const unsigned w = u8(map), h = u8(map + 1);
    return gx >= 0 && gy >= 0 && (unsigned)gx < w && (unsigned)gy < h && mm6x7_room_at(u8(map + 2 + w * (unsigned)gy + (unsigned)gx), block);
}
int mm6x7_more(unsigned pack, unsigned tile)
{
    static uint8_t data[0x4000];
    const unsigned len = unpack(pack, data, sizeof data);
    if (!len || tile * 32 + len > VRAM) return 0;
    memcpy(s_vram + tile * 32, data, len);
    return 1;
}
int mm6x7_attr(unsigned block) { return (int)u8(S.attrs + block); }
int mm6x7_front(unsigned block)
{
    int front = 0, other = 0;
    for (unsigned q = 0; q < 4; ++q) {
        const unsigned w = u16(S.blocks + 8 * block + 2 * q);
        int any = 0;
        for (unsigned i = 0; i < 32; ++i) any |= s_vram[(w & 0x3FF) * 32 + i];
        if (any) *(w & 0x2000 ? &front : &other) += 1;
    }
    return front && front >= other;
}
int mm6x7_block(unsigned block, uint8_t px[256])
{
    int any = 0;
    for (unsigned q = 0; q < 4; ++q) {
        const unsigned w = u16(S.blocks + 8 * block + 2 * q);
        const uint8_t *t = s_vram + (w & 0x3FF) * 32;
        for (unsigned i = 0; i < 64; ++i) {
            const unsigned x = w & 0x4000 ? 7 - i % 8 : i % 8, y = w & 0x8000 ? 7 - i / 8 : i / 8, b = 7 - x;
            const unsigned c = (t[2 * y] >> b & 1) | (t[2 * y + 1] >> b & 1) << 1 | (t[16 + 2 * y] >> b & 1) << 2 | (t[17 + 2 * y] >> b & 1) << 3;
            px[((q >> 1) * 8 + i / 8) * 16 + (q & 1) * 8 + i % 8] = (uint8_t)(c ? (w >> 10 & 7) << 4 | c : 0);
            any |= c != 0;
        }
    }
    return any;
}
const uint8_t *mm6x7_rgb(int sub)
{
    memset(s_rgb, 0, sizeof s_rgb);                     /* (a later palette changes only some colours) */
    for (int i = 0; i <= sub; ++i) add_colours(u8(STAGE_PALS + u16(STAGE_PALS + 2 * (unsigned)S.stage) + 3 * (unsigned)i), 0, 128, s_rgb);
    return s_rgb;
}

/* ---- the stages --------------------------------------------------------------- */
/* MM7's palettes have 15 colours a block, the NES 3 and a shared one. These are chosen so that each zone needs four palettes in all: a row
 * never changes while two of its rooms are in view. (Found by trying colours over the zone's blocks; see MM7_STAGES.md.) */
static const Mm7Look k_look[] = {
    /* Cloud Man: the sky, the building (black behind it), the boss's gate and room */
    {2, {{0, 0}, {20, 1}, {25, 0}, {29, 2}}, {0x21, 0x0F, 0x21},
     {{{0x1B, 0x27, 0x30}, {0x1B, 0x30, 0x3A}, {0x00, 0x30, 0x31}, {0x07, 0x1B, 0x27}},
      {{0x17, 0x1B, 0x27}, {0x17, 0x27, 0x36}, {0x0C, 0x10, 0x17}, {0x00, 0x04, 0x05}},
      {{0x0F, 0x1B, 0x28}, {0x0F, 0x11, 0x3C}, {0x0C, 0x10, 0x17}, {0x00, 0x0F, 0x10}}}},
    /* Freeze Man: the snow at dusk and the first caves, the dark ones below them, the snow by day; at the boss the fossils are grey */
    {1, {{0, 0}, {15, 1}, {22, 2}, {27, 3}}, {0x33, 0x0C, 0x21, 0x21},
     {{{0x01, 0x13, 0x23}, {0x01, 0x21, 0x30}, {0x01, 0x1C, 0x3C}, {0x01, 0x23, 0x28}},
      {{0x01, 0x23, 0x33}, {0x01, 0x21, 0x30}, {0x01, 0x1C, 0x3C}, {0x01, 0x23, 0x28}},
      {{0x01, 0x22, 0x33}, {0x01, 0x21, 0x30}, {0x01, 0x1C, 0x3C}, {0x01, 0x23, 0x28}},
      {{0x01, 0x22, 0x33}, {0x01, 0x21, 0x30}, {0x01, 0x00, 0x10}, {0x01, 0x1C, 0x3C}}}},
    /* Slash Man: the jungle, the night sky above it, the trees, the laboratory */
    {5, {{0, 0}, {8, 1}, {22, 2}, {26, 3}}, {0x0A, 0x01, 0x01, 0x03},
     {{{0x0F, 0x19, 0x29}, {0x07, 0x17, 0x27}, {0x0F, 0x00, 0x10}, {0x01, 0x12, 0x32}},
      {{0x0F, 0x19, 0x29}, {0x07, 0x17, 0x27}, {0x0F, 0x00, 0x10}, {0x02, 0x11, 0x12}},
      {{0x0F, 0x19, 0x29}, {0x07, 0x17, 0x27}, {0x0F, 0x00, 0x10}, {0x0F, 0x1C, 0x3B}},
      {{0x0F, 0x1C, 0x3B}, {0x0F, 0x13, 0x23}, {0x0F, 0x1C, 0x28}, {0x0F, 0x07, 0x16}}}, {0, 0, 2, 2}},
    /* Spring Man: the toy factory, violet; its windows are the black of the night outside */
    {8, {{0, 0}}, {0x0F}, {{{0x03, 0x00, 0x10}, {0x15, 0x27, 0x37}, {0x03, 0x15, 0x35}, {0x03, 0x13, 0x33}}}},
    /* Junk Man: the scrap works, orange and green before dark blue; the glowing floors; the violet shaft; the halls of scrap */
    {3, {{0, 0}, {6, 1}, {10, 2}, {15, 3}}, {0x0F, 0x0F, 0x0F, 0x0F},
     {{{0x07, 0x16, 0x27}, {0x0C, 0x01, 0x11}, {0x0B, 0x1A, 0x3B}, {0x06, 0x16, 0x37}},
      {{0x07, 0x16, 0x27}, {0x0C, 0x01, 0x11}, {0x0B, 0x1A, 0x3B}, {0x15, 0x27, 0x37}},
      {{0x03, 0x13, 0x23}, {0x0C, 0x01, 0x11}, {0x0B, 0x1A, 0x3B}, {0x06, 0x15, 0x27}},
      {{0x07, 0x16, 0x27}, {0x0C, 0x01, 0x11}, {0x0B, 0x1A, 0x3B}, {0x16, 0x21, 0x37}}}, {0, 1, 2, 4}, {0x01, 0x0C, 0x1C}},
    /* Turbo Man: the yard by day, the tyre halls, the blue hall of the flames, the dark shaft, the road train before the hills, the way to him, his room */
    {4, {{0, 0}, {4, 6}, {6, 1}, {14, 2}, {18, 3}, {23, 4}, {31, 5}, {32, 7}}, {0x21, 0x0F, 0x0F, 0x0F, 0x21, 0x0F, 0x0F, 0x0C},
     {{{0x07, 0x17, 0x37}, {0x00, 0x07, 0x17}, {0x00, 0x0C, 0x10}, {0x09, 0x10, 0x31}},
      {{0x00, 0x1B, 0x3A}, {0x00, 0x0C, 0x10}, {0x00, 0x17, 0x27}, {0x00, 0x05, 0x21}},
      {{0x08, 0x1B, 0x3A}, {0x00, 0x0C, 0x10}, {0x00, 0x27, 0x38}, {0x0C, 0x1C, 0x31}},
      {{0x00, 0x1B, 0x3A}, {0x00, 0x0C, 0x10}, {0x00, 0x17, 0x27}, {0x0C, 0x1C, 0x31}},
      {{0x07, 0x17, 0x37}, {0x0F, 0x16, 0x27}, {0x00, 0x0F, 0x33}, {0x09, 0x1C, 0x0F}},
      {{0x08, 0x1B, 0x3A}, {0x00, 0x0C, 0x10}, {0x05, 0x15, 0x35}, {0x16, 0x22, 0x27}},
      {{0x10, 0x1B, 0x3A}, {0x00, 0x0C, 0x10}, {0x07, 0x17, 0x27}, {0x05, 0x10, 0x21}},
      {{0x0F, 0x1B, 0x3A}, {0x0F, 0x00, 0x10}, {0x0F, 0x05, 0x10}, {0x0F, 0x00, 0x1B}}}, {0, 0, 0, 0, 1, 0, 0, 0}, {0x0C, 0x0F, 0x00}, 1 << 0 | 1 << 1 | 1 << 4 | 1 << 7, 1 << 3,
     .more = {23, 100, 0x2D0}, .far = {{23, 31, 10, 18}, {32, 33, 22, 18}}},
    /* Burst Man: the laboratory over the spikes, the dark blue wall, the liquid's halls, below the liquid, the violet halls of the tide, the grid,
     * the glass towers, the grid behind them, his room */
    {7, {{0, 0}, {4, 1}, {6, 0}, {9, 2}, {15, 3}, {18, 4}, {22, 5}, {28, 6}, {30, 7}}, {0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F},
     {{{0x0B, 0x0C, 0x3A}, {0x07, 0x10, 0x39}, {0x10, 0x17, 0x27}, {0x01, 0x0C, 0x10}},
      {{0x10, 0x17, 0x27}, {0x07, 0x10, 0x39}, {0x01, 0x0C, 0x10}, {0x00, 0x01, 0x05}},
      {{0x0C, 0x10, 0x22}, {0x07, 0x10, 0x39}, {0x10, 0x17, 0x27}, {0x01, 0x07, 0x1C}},
      {{0x0C, 0x10, 0x22}, {0x10, 0x22, 0x3A}, {0x07, 0x10, 0x17}, {0x04, 0x22, 0x3A}},
      {{0x00, 0x0C, 0x10}, {0x10, 0x19, 0x29}, {0x04, 0x07, 0x22}, {0x10, 0x17, 0x3A}},
      {{0x0B, 0x0C, 0x3B}, {0x01, 0x05, 0x21}, {0x00, 0x10, 0x16}, {0x10, 0x19, 0x22}},
      {{0x0B, 0x0C, 0x3B}, {0x10, 0x19, 0x29}, {0x00, 0x01, 0x10}, {0x01, 0x03, 0x06}},
      {{0x0B, 0x0C, 0x3B}, {0x03, 0x13, 0x30}, {0x00, 0x10, 0x16}, {0x0B, 0x30, 0x3B}}}, {0, 0, 0, 1, 1, 2, 3, 3},
     .far = {{0, 3, 4, 2}, {6, 9, 8, 5}, {9, 15, 7, 7}, {15, 17, 8, 5}, {22, 28, 13, 5}, {29, 30, 19, 4}, {30, 31, 20, 4}}, .clean = 1, .dim = {80, 80, 80, 80, 80}},
    /* Shade Man: the graveyard at night, the cellars, the hall of the gates, the red halls, the windows, the roof, the way down from it, the violet rooms,
     * the lower halls, the dark one, the lift's shaft, the way to him, his room */
    {6, {{0, 0}, {4, 1}, {10, 2}, {15, 3}, {17, 4}, {19, 5}, {22, 6}, {23, 7}, {26, 8}, {33, 9}, {37, 10}, {41, 11}},
     {0x03, 0x0F, 0x0F, 0x0F, 0x0F, 0x03, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F},
     {{{0x0B, 0x0C, 0x1B}, {0x08, 0x18, 0x37}, {0x00, 0x35, 0x37}, {0x00, 0x0F, 0x10}},
      {{0x00, 0x10, 0x37}, {0x00, 0x09, 0x0C}, {0x00, 0x07, 0x27}, {0x03, 0x22, 0x36}},
      {{0x00, 0x10, 0x37}, {0x03, 0x22, 0x36}, {0x00, 0x17, 0x27}, {0x00, 0x01, 0x07}},
      {{0x00, 0x10, 0x37}, {0x00, 0x17, 0x27}, {0x00, 0x05, 0x36}, {0x01, 0x05, 0x0C}},
      {{0x00, 0x05, 0x36}, {0x00, 0x10, 0x37}, {0x0C, 0x10, 0x38}, {0x21, 0x25, 0x2A}},
      {{0x00, 0x0F, 0x10}, {0x00, 0x0C, 0x0F}, {0x00, 0x18, 0x37}, {0x07, 0x17, 0x37}},
      {{0x03, 0x22, 0x36}, {0x00, 0x05, 0x36}, {0x00, 0x10, 0x37}, {0x01, 0x05, 0x0C}},
      {{0x00, 0x10, 0x37}, {0x03, 0x0A, 0x16}, {0x00, 0x25, 0x38}, {0x01, 0x0A, 0x0C}},
      {{0x00, 0x10, 0x37}, {0x00, 0x17, 0x27}, {0x03, 0x22, 0x36}, {0x01, 0x05, 0x0C}},
      {{0x00, 0x10, 0x37}, {0x00, 0x25, 0x38}, {0x00, 0x04, 0x0C}, {0x00, 0x03, 0x04}},
      {{0x00, 0x10, 0x37}, {0x03, 0x0A, 0x16}, {0x00, 0x25, 0x38}, {0x01, 0x0A, 0x17}},
      {{0x00, 0x10, 0x37}, {0x00, 0x25, 0x38}, {0x05, 0x0C, 0x37}, {0x00, 0x18, 0x36}}}, {0, 1, 1, 1, 1, 1, 1, 2, 1, 5, 5, 5},
     .far = {{0, 1, 2, 10}, {1, 2, 4, 10}, {2, 3, 5, 10}, {3, 4, 4, 10}, {10, 11, 8, 9}, {11, 12, 10, 9}, {12, 13, 8, 9}, {13, 14, 10, 9}, {14, 15, 7, 9}, {19, 22, 6, 3}, {34, 36, 15, 10}},
     .clean = 1, .dim = {42, 0, 0, 0, 0, 42}, .tint = 0x03},
    /* the opening stage: the city's edge, the green house, the ruins, the wrecks before the skyline */
    {0, {{0, 0}, {3, 1}, {9, 2}}, {0x21, 0x21, 0x21},   /* (one long street: the rows are alike in all three, or a page would come in in wrong colours) */
     {{{0x00, 0x10, 0x3C}, {0x01, 0x10, 0x31}, {0x07, 0x0C, 0x27}, {0x0A, 0x19, 0x38}},
      {{0x00, 0x10, 0x3C}, {0x00, 0x0C, 0x1C}, {0x00, 0x27, 0x38}, {0x0A, 0x3C, 0x28}},
      {{0x00, 0x10, 0x3C}, {0x00, 0x0C, 0x1C}, {0x00, 0x27, 0x38}, {0x0A, 0x3C, 0x28}}}, {0, 1, 2},
     .far = {{0, 1, 8, 4}, {1, 2, 10, 4}, {2, 3, 12, 4}, {9, 10, 20, 4}, {10, 11, 22, 4}, {11, 12, 2, 4}}, .clean = 1},
    /* the Robot Museum: one set of colours for all of it, as he walks from the street right in. $01, the halls' dark, is shown violet, and
     * the building's teal, which is nearest to MM7's dull green, green */
    {9, {{0, 0}}, {0x0F}, {{{0x01, 0x11, 0x31}, {0x0C, 0x1C, 0x3B}, {0x00, 0x01, 0x10}, {0x05, 0x17, 0x28}}}, {0}, {0x0B, 0x1B, 0x3B},
     .far = {{0, 1, 2, 2}, {1, 2, 4, 2}, {2, 3, 4, 2}, {3, 4, 6, 2}, {5, 6, 4, 2}}, .clean = 1, .tint = 0x03},
    /* Wily 1: violet boxes, gold and grey machines; the halls behind them dim violet (they are matched as greys, and blue where the great shaft is seen) */
    {10, {{0, 0}, {15, 1}, {21, 0}}, {0x0F, 0x0F},
     {{{0x04, 0x24, 0x34}, {0x0C, 0x00, 0x10}, {0x07, 0x17, 0x38}, {0x00, 0x0B, 0x10}},
      {{0x04, 0x24, 0x34}, {0x0C, 0x01, 0x10}, {0x07, 0x17, 0x38}, {0x00, 0x0B, 0x10}}}, {0, 0}, {0x0C, 0x03, 0x10}, .wall_air = 1 << 0 | 1 << 1,
     .far = {{0, 1, 2, 2}, {1, 2, 3, 2}, {15, 16, 14, 2}, {16, 17, 16, 2}, {17, 18, 14, 2}, {18, 19, 16, 2}, {19, 21, 14, 2}}, .clean = 1},
    /* Wily 2: green machines before a wall that is dark blue, and green past the room of Bass and Treble (draw7 has more on it); the belts are violet */
    {11, {{0, 0}, {8, 1}, {9, 0}, {10, 2}, {11, 3}, {13, 4}, {14, 3}, {22, 5}}, {0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F},
     {{{0x0B, 0x1A, 0x29}, {0x0C, 0x01, 0x11}, {0x07, 0x16, 0x27}, {0x00, 0x10, 0x30}},
      {{0x0B, 0x1A, 0x29}, {0x0C, 0x14, 0x24}, {0x07, 0x16, 0x27}, {0x00, 0x10, 0x30}},
      {{0x0B, 0x1A, 0x29}, {0x0C, 0x01, 0x11}, {0x05, 0x14, 0x24}, {0x00, 0x10, 0x30}},
      {{0x0B, 0x1A, 0x29}, {0x0B, 0x0C, 0x01}, {0x07, 0x16, 0x27}, {0x00, 0x10, 0x30}},
      {{0x0B, 0x1A, 0x29}, {0x0B, 0x14, 0x24}, {0x07, 0x16, 0x27}, {0x00, 0x10, 0x30}},
      {{0x0B, 0x1A, 0x29}, {0x0B, 0x0C, 0x01}, {0x07, 0x16, 0x27}, {0x00, 0x10, 0x30}}}, {0, 0, 1, 2, 2, 3},
     .dim = {52, 0, 0, 70}, .far = {{0, 1, 2, 4}, {1, 2, 3, 4}, {2, 3, 4, 4}, {11, 12, 8, 2}}, .clean = 1},
    /* Wily 3: grey machines before dark violet, green pipes; the dark halls behind the spikes; the shaft of the liquid; the hall of the mask */
    {12, {{0, 0}, {4, 1}, {7, 0}, {13, 1}, {16, 0}, {24, 2}, {31, 0}, {35, 3}}, {0x0F, 0x0F, 0x0F, 0x0F},
     {{{0x00, 0x10, 0x30}, {0x03, 0x0C, 0x00}, {0x25, 0x10, 0x30}, {0x1A, 0x29, 0x30}},
      {{0x00, 0x10, 0x30}, {0x03, 0x0C, 0x00}, {0x25, 0x10, 0x30}, {0x0C, 0x07, 0x04}},
      {{0x00, 0x10, 0x30}, {0x0B, 0x0C, 0x01}, {0x25, 0x10, 0x30}, {0x07, 0x16, 0x27}},
      {{0x00, 0x10, 0x30}, {0x0C, 0x01, 0x07}, {0x16, 0x27, 0x30}, {0x0C, 0x07, 0x04}}}, {0, 0, 0, 0},
     .far = {{4, 5, 4, 12}, {5, 6, 6, 12}, {6, 7, 8, 12}, {13, 14, 4, 4}, {14, 15, 6, 4}, {15, 16, 8, 4}, {24, 25, 7, 6}, {25, 28, 7, 8}, {28, 30, 7, 8}, {30, 31, 7, 6}}, .clean = 1},
    /* Wily 4: violet machines before a dark wall, green glass; the skull machine's shaft; the lift with its red pipes; the capsule's room */
    {13, {{0, 0}, {7, 1}, {8, 2}, {9, 3}}, {0x0F, 0x0F, 0x0F, 0x0F},
     {{{0x04, 0x14, 0x24}, {0x03, 0x01, 0x00}, {0x00, 0x10, 0x30}, {0x1A, 0x29, 0x28}},
      {{0x04, 0x14, 0x24}, {0x03, 0x01, 0x00}, {0x00, 0x10, 0x30}, {0x16, 0x27, 0x30}},
      {{0x03, 0x00, 0x10}, {0x05, 0x15, 0x35}, {0x15, 0x1A, 0x35}, {0x16, 0x27, 0x11}},
      {{0x04, 0x14, 0x24}, {0x03, 0x01, 0x00}, {0x00, 0x10, 0x30}, {0x07, 0x17, 0x27}}}, {0, 0, 0, 0},
     .far = {{8, 9, 8, 4}}, .clean = 1},
};
const Mm7Look *mm6x7_look(int i) { return i >= 0 && i < (int)(sizeof k_look / sizeof k_look[0]) ? &k_look[i] : NULL; }
int mm6x7_behind(const Mm7Look *l, int page, uint16_t block[16][16])
{
    for (unsigned i = 0; i < sizeof l->far / sizeof l->far[0]; ++i) {
        if (page < l->far[i].page || page >= l->far[i].end) continue;
        for (int q = 0; q < 4; ++q) {
            const int hx = l->far[i].hx + q % 2, hy = l->far[i].hy + q / 2;
            uint16_t room[16][16];
            if (!mm6x7_back(hx / 2, hy / 2, room)) return 0;
            for (int y = 0; y < 8; ++y) memcpy(&block[q / 2 * 8 + y][q % 2 * 8], &room[hy % 2 * 8 + y][hx % 2 * 8], 16);
        }
        return 1;
    }
    return 0;
}
int mm6x7_zone(const Mm7Look *l, int page)
{
    int z = l->run[0].zone;
    for (unsigned i = 1; i < sizeof l->run / sizeof l->run[0] && l->run[i].page; ++i) if (page >= l->run[i].page) z = l->run[i].zone;
    return z;
}
