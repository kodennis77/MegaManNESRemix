/* Mega Man 7 (SNES, USA) for the crossover (mm6_crossover7.c): the player's own ROM and its stages' blocks, and what is ours of a stage: its
 * route and its NES colours. mm6_crossover9.c makes the MM6 pages of it. */
#ifndef MM6_CROSSOVER7_H
#define MM6_CROSSOVER7_H
#include <stdint.h>

/* --mm7-rom FILE: Mega Man 7 (USA), with or without a copier header, checked by FNV; 0 when it is not */
int mm6_crossover_set_mm7_rom(const char *path);
int mm6_crossover_has_mm7(void);

/* One of our stages, MM6X_MM7_FIRST + i */
enum { MM7_ZONES = 12 };                                 /* parts of a stage with colours of their own */
typedef struct {
    uint8_t stage;                                      /* MM7's number of it */
    struct { uint8_t page, zone; } run[MM7_ZONES];      /* zone from page on, in page order (after the last: page 0) */
    uint8_t back[MM7_ZONES];                            /* the colour shared by all four palettes: the sky, or black */
    uint8_t pal[MM7_ZONES][4][3];
    uint8_t sub[MM7_ZONES];                             /* which of MM7's own palettes the zone's blocks have */
    uint8_t wall[3];                                    /* the second palette as it is shown, if not as it is matched (a dim wall behind) */
    uint16_t wall_not, wall_air;                         /* bit z: not in zone z; only where nothing is solid */
    struct { uint8_t page, pack; uint16_t tile; } more;  /* from this page on, this packed block's tiles at that number */
    struct { uint8_t page, end, hx, hy; } far[12];       /* what is seen behind these pages: a room's size of the back map, its place in half rooms */
    uint8_t clean;                                      /* that is seen only where a tile of the front is empty, and gives its tiles up first */
    uint8_t dim[MM7_ZONES];                             /* and it is two colours in this zone: $0C from this brightness up, the shared one below */
    uint8_t tint;                                       /* $01 is shown as this (dark violet, which is nearest to the blue) */
} Mm7Look;
const Mm7Look *mm6x7_look(int i);
int mm6x7_zone(const Mm7Look *l, int page);
int mm6x7_behind(const Mm7Look *l, int page, uint16_t block[16][16]);   /* the room behind a page, 0: none */

/* A stage's data, by MM7's stage number; everything returns 0 when it is outside the ROM or the map */
int mm6x7_open(int stage);                              /* unpacks its tiles and palette for the calls below */
int mm6x7_more(unsigned pack, unsigned tile);           /* tiles loaded on the way */
int mm6x7_more_colours(unsigned set, uint8_t rgb[128 * 3]); /* a set's background colours over those there */
int mm6x7_back(int gx, int gy, uint16_t block[16][16]); /* the back map's room at (gx, gy) */
int mm6x7_room(int gx, int gy, uint16_t block[16][16]); /* the front map's room at (gx, gy) */
int mm6x7_room_at(unsigned n, uint16_t block[16][16]);   /* a room by its number, as MM7 has it (the back map's too) */
int mm6x7_attr(unsigned block);                         /* the block's collision: MM7_* */
int mm6x7_front(unsigned block);                        /* it is drawn in front of the sprites: clouds, windmills */
int mm6x7_block(unsigned block, uint8_t px[256]);       /* its 16 x 16 pixels: palette << 4 | colour, 0 transparent */
const uint8_t *mm6x7_rgb(int sub);                      /* the 128 colours, 3 bytes each; sub: the stage's palette after so many changes */
/* For its objects (mm6_enemies7x.c): the ROM by file offset (0 outside it), a packed block, a set of 16 colours, and how far each of n
 * colours (3 bytes) is from each NES colour (mm6_crossover9.c) */
unsigned mm6x7_u8(uint32_t a);
unsigned mm6x7_u16(uint32_t a);
uint32_t mm6x7_ptr(uint32_t a);
unsigned mm6x7_unpack(unsigned index, uint8_t *out, unsigned cap);   /* its length, 0: not good */
int mm6x7_colours(unsigned set, uint8_t rgb[16 * 3]);    /* + 0x100: the set's second row */
int mm6x7_portrait(int cell, uint8_t rgb[48][48][3]);   /* its stage select's picture in a cell (0-8, not the centre) */
void mm6x7_far(const uint8_t *rgb, int n, uint16_t (*dist)[64]);
enum { MM7_AIR = 0x00, MM7_LADDER = 0x0E, MM7_LTOP = 0x0F, MM7_HALF = 0x3C /* solid in its upper half */, MM7_WALL = 0x3D, MM7_SPIKE = 0x3F,
       MM7_SCRAP = 0x3B /* what bears him in the scrap of Junk Man's stage; over it 0x0D, which he sinks into */, MM7_SIDE = 0x39, MM7_SPRING = 0x3A /* Spring Man's springs: in a wall; in a floor or a ceiling */,
       MM7_SHELF = 0x32 /* Wily 1's ledges: he can jump up through them */, MM7_BELT_R = 0x36, MM7_BELT_L = 0x37 /* they carry him half a pixel a frame */, MM7_ICE_IN = 0x35, MM7_ICE = 0x38 /* slippery: indoors, in the snow; he slides the same on both */ };
enum { J7_LIFT = 5 };                                     /* that room's page */
enum { SH_GATE = 13, SH_PUMPKIN = 14, SH_DARK = 30, SH_SHAFT = 33 };                     /* pages of Shade Man's stage (mm6_shade7.h) */
enum { M7_SW_BRIDGE = 14, M7_SW_HOLE = 3, M7_SW_FLOOR = 12, M7_SW_IN = 1, M7_SW_OUT = 11 };            /* switch groups: Freeze Man's thin ice (mm6_enemies7x.c, ai_bridge), his room's floor when it is iced; the shutters of the lift room in Junk Man's stage (mm6_junk7.h; as MM10's EXIT and GOAL, whose like cells share an id) */
int mm6x7_spring(int page, int x16, int y16);           /* mm6_crossover9.c, Spring Man's stage: 1 a spring in the floor or the ceiling, 2 in a wall */
#endif
