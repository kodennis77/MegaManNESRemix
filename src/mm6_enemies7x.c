/* [MM7] The objects of Mega Man 7's stages in the crossover. Their pictures come from the player's own ROM; this source holds where they are,
 * the format, our NES colours and the behaviour, measured in the running game.
 *
 * Pictures. A sprite set is a list of frames ($C7:3600, 3 bytes a frame); a frame is a count and that many sprites of x, y, tile, attributes
 * (bit 0: 16 x 16 px, bit 6 / 7: flipped in x / y). The tiles are one packed block of the ROM, which the block layouts ($C0:F6A1: tiles, page)
 * put into VRAM. Colours: 15 a set. A frame is drawn on a canvas and cut anew into the fewest 8 x 8 cells; each cell takes the nearer of the
 * page's two sprite palettes (rows 2 and 3, k_colour).
 *
 * Tiles are numbered from 256 in the stage and loaded as they are shown, as MM9's (mm6_en9x_send).
 *
 * Coordinates: a page is a room, 1 px = 1 px. An object's place is its middle, in both games. */
#include "mm6_enemies7x.h"
#include "mm6_enemies9x.h"
#include "mm6_crossover.h"
#include "mm6_crossover4.h"
#include "mm6_crossover7.h"
#include "mm6_crossover9.h"
#include "mm6_coop.h"
#include "mm6_tanks.h"
#include "mm6_shop.h"
#include "cyc_core.h"
#include "mm6_player7.h"
#include "mm6_wily7.h"
#include "mm6_boss2w.h"
#include "mm6_boss4w.h"
#include "mm6_liquid7.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FRAMES = 0x73600, LAYOUTS = 0xF6A1, VTILES = 512,
       CANVAS = 192, MID = CANVAS / 2,
       NST = MM6X_MM7_STAGES, MAXK = 320, MAXF = 4096, MAXS = 65536, MAXV = 1792, MAXO = 128, MAXR = 14 };
enum { T_CANNON = 3, T_JET = 5, T_WALKER = 6, T_FEET = 7, T_SHIELD = 14, T_LIFT = 18, T_FAN = 19, T_ITEM = 31, T_BIRD = 21, T_HELMET = 22, T_TOP = 26,
       T_RAIN = 75, T_SPINNER = 1, T_CRAWLER = 2, T_SLED = 12, T_HANGER = 20, T_BEAR = 25, T_FLYER = 33,
       T_SCOOT = 39, T_HOP = 17, T_RAPTOR = 24, T_SNAKE = 29, T_ROACH = 52, T_RIDE = 28, T_STEGO = 30, T_BELL = 56, T_REX = 50, T_EYES = 16, T_GUN = 35, T_WORM = 53,
       T_ENGINE = 9, T_CONE = 10, T_TOTEM = 13, T_TYRE = 63, T_TRUCK = 65, T_FACE = 69, T_BAT = 23, T_ARMOUR = 36, T_ZOMBIE = 54, T_PUMPKIN = 59, T_CROW = 62, T_CANDLE = 70, T_LANCER = 72, T_COUNT = 11, T_MINE = 15, T_DIVER = 27, T_CRAB = 38, T_FISH = 73,    /* MM7's own numbers */
       T_SHADE = 0xA0, T_STONE, T_STATUE, T_NOISE, T_CRUSH, T_COFFIN, T_CLOD, T_BLADE, T_WOLF, T_SEED, T_SLAB,
       T_FOAM = 0xB0, T_EMBER, T_RAFT, T_FLAK, T_BURST, T_SOAP, T_LIFTER, T_DANGER, T_SPIKED,
       T_LOG = 0xC0, T_CUTTER, T_MISSILE, T_BEE, T_SHELL, T_FLAME, T_RING, T_PAD, T_BOX, T_HEAD, T_BASEBALL,
       T_MET, T_PELLET, T_METS, T_PROP, T_WELDER, T_BARREL, T_MAGNET, T_LINK, T_CUP, T_PILE, T_HAND,
       T_KEG, T_VENT, T_BEAM, T_PLOW, T_ROCKET, T_FIRE,
       T_SHOT = 0xE0, T_BOMB, T_EGG, T_CHICK, T_BLAST, T_BOLT, T_BALL, T_ICICLE, T_FLAKE, T_ROLLER, T_SPARK, T_SHARD,
       T_BRIDGE,                                         /* (class 0, type 3 of MM7's list) */
       T_CLOUD = 0xF0, T_FREEZE, T_SNOW, T_DAGGER, T_BLOCK, T_SLASH, T_CLAW, T_GOO, T_SPRING, T_FIST, T_COIL,
       T_JUNK, T_SCRAP, T_HEAP, T_TURBO,
       T_GRINDER = 0x80, T_DRUM, T_MANE, T_WRECK, T_BASS, T_BASSHOT, T_CAPSULE, T_MASH, T_MASHHEAD, T_RAIL, T_BIGSHOT, T_GUTSG, T_BOULDER, T_RUBBLE, T_TOWER, T_LAMP, T_SUPERB, T_PUNCH, T_GAMER, T_TSHELL, T_TFIRE, T_TURTLE, T_MASK, T_MROCKET, T_SKULL, T_RAY, T_STRIDER, T_LITTLE, T_FOOT, T_WILYCAP, T_ORB, T_HELD };   /* what they fire: kinds of their own here; from T_CLOUD on, the Robot Masters' */

/* A kind's frame i is frame f[i] of its set over frame g[i] of it (g 0xFF: nothing under it). set, block and pal as in MM7's enemy table
 * (file $9489 + 5 * type: block, set, damage, -, energy). The boxes are by the pictures.
 * (The cloud hides MM7's player up to the hips. MM6's is smaller, so he stands 5 px higher in it: 34, not 24.) */
#define NO 0xFF
enum { BOLT = 5 };                                       /* a bolt's longest: so many pieces of 16 px and its tip */
static int intro_at(int type) { return type == T_CLOUD ? 9 : type == T_FREEZE ? 28 : type == T_SLASH ? 18 : type == T_SPRING ? 26 : type == T_JUNK ? 35 : type == T_TURBO ? 27 : type == T_BURST ? 30 : type == T_SHADE ? 32 : 0; }   /* where a Robot Master's intro starts in his frames */
static const struct { uint8_t type, set, block; uint16_t pal; const char *name; uint8_t w, h, hp, contact, n, f[48], g[24]; } k_kind[] = {
    {T_LIFT, 0x07, 0x0B, 0x0F, "Cloud lift", 48, 34, 0x7F, 0, 4, {4, 4, 4, 4}, {0, 1, 2, 3}},
    {T_JET, 0x06, 0x0A, 0x0E, "Purple jet", 24, 14, 1, 2, 7, {0, 1, 2, 3, 4, 5, 6}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_TOP, 0x1B, 0x29, 0x2B, "Top robot", 18, 28, 4, 2, 8, {0, 1, 2, 3, 4, 5, 6, 7}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_FEET, 0x0D, 0x10, 0x16, "Two-foot walker", 28, 26, 8, 2, 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_RAIN, 0x69, 0x69, 0x9E, "Weather robot", 18, 30, 0x7F, 1, 12, {0, 1, 2, 3, 4, 5, 11, 12, 13, 14, 15, 16}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_CANNON, 0x08, 0x0C, 0x10, "Cannon robot", 28, 34, 8, 2, 12, {0, 0, 0, 25, 25, 25, 2, 2, 2, 9, 9, 9}, {10, 11, 12, 10, 11, 12, 10, 11, 12, 10, 11, 12}},
    {T_BIRD, 0x22, 0x30, 0x32, "Egg bird", 30, 20, 4, 2, 7, {12, 13, 14, 11, 15, 16, 17}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_HELMET, 0x1F, 0x2D, 0x2F, "Helmet robot", 18, 24, 2, 2, 4, {0, 1, 2, 1}, {3, 4, 5, 7}},
    {T_SHIELD, 0x1A, 0x28, 0x2A, "Shield soldier", 28, 38, 8, 3, 9, {0, 11, 5, 7, 8, 1, 2, 3, 4}, {NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_WALKER, 0x0F, 0x12, 0x18, "Red walker", 26, 40, 8, 2, 3, {0, 1, 2}, {NO, NO, NO}},
    {T_FAN, 0x1E, 0x2C, 0x2E, "Fan robot", 36, 44, 16, 2, 8, {0, 1, 2, 3, 4, 5, 7, 8}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_SHOT, 0x08, 0x0C, 0x10, "Cannon shot", 6, 6, 1, 2, 1, {19}, {NO}},
    {T_BOMB, 0x08, 0x0C, 0x10, "Cannon bomb", 8, 10, 1, 2, 2, {20, 21}, {NO, NO}},
    {T_EGG, 0x22, 0x30, 0x32, "Egg", 24, 24, 4, 2, 1, {6}, {NO}},
    {T_CHICK, 0x22, 0x30, 0x32, "Chick", 10, 8, 1, 2, 3, {3, 4, 5}, {NO, NO, NO}},
    {T_BLAST, 0x1A, 0x28, 0x2A, "Soldier shot", 12, 8, 1, 3, 2, {12, 13}, {NO, NO}},
    {T_CRAWLER, 0x05, 0x09, 0x0D, "Crawler", 22, 16, 4, 2, 7, {0, 1, 2, 3, 4, 5, 6}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_SPINNER, 0x04, 0x08, 0x0C, "Ceiling spinner", 22, 20, 4, 3, 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_SPARK, 0x04, 0x08, 0x0C, "Spinner shot", 5, 5, 1, 2, 1, {12}, {NO}},
    {T_HANGER, 0x20, 0x2E, 0x30, "Icicle hanger", 26, 24, 4, 3, 21, {0, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 0, 0, 0},
     {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_ICICLE, 0x20, 0x2E, 0x30, "Icicle", 16, 20, 1, 3, 4, {23, 24, 25, 26}, {NO, NO, NO, NO}},
    /* its hind half (31) is an object of its own in MM7 */
    {T_BEAR, 0x25, 0x33, 0x37, "Polar bear", 44, 44, 32, 2, 10, {0, 4, 8, 11, 12, 13, 14, 15, 16, 17}, {31, 31, 31, 31, 31, 31, 31, 31, 31, 31}},
    {T_FLAKE, 0x25, 0x33, 0x137, "Snowflake", 18, 18, 1, 2, 4, {22, 23, 24, 25}, {NO, NO, NO, NO}},
    {T_FLYER, 0x2E, 0x3C, 0x46, "Shield flyer", 26, 34, 8, 2, 4, {10, 10, 1, 2}, {0, 0, 10, 10}},
    {T_SLED, 0x1C, 0x2A, 0x2C, "Bomb sled", 52, 22, 5, 2, 7, {0, 6, 7, 9, 10, 11, 12}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_ROLLER, 0x1C, 0x2A, 0x2C, "Rolling bomb", 14, 14, 1, 2, 11, {13, 14, 15, 16, 17, 18, 19, 20, 21, 24, 25}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_SHARD, 0x48, 0x4E, 0x66, "Ice", 8, 8, 1, 0, 3, {3, 4, 5}, {NO, NO, NO}},
    {T_BRIDGE, 0x48, 0x4E, 0x66, "Ice bridge", 8, 8, 0x7F, 0, 1, {5}, {NO}},
    /* Slash Man's stage. The two dinosaurs are put together from pieces, at two thirds of their size: MM6 has 64 sprites in all */
    {T_STEGO, 0x28, 0x36, 0x3A, "Stegosaurus", 52, 38, 32, 4, 11, {0}, {0}},
    {T_CUTTER, 0x28, 0x36, 0x3A, "Its back plate", 14, 14, 1, 3, 4, {64, 65, 66, 67}, {NO, NO, NO, NO}},
    {T_MISSILE, 0x28, 0x36, 0x3A, "Its missile", 10, 10, 1, 3, 5, {47, 49, 51, 53, 55}, {NO, NO, NO, NO, NO}},   /* up, up right, right ... down */
    {T_RIDE, 0x2B, 0x38, 0x3E, "Long-necked dinosaur", 32, 36, 0x7F, 0, 19, {0}, {0}},
    {T_LOG, 0x21, 0x2F, 0x31, "Log", 30, 16, 0x7F, 0, 7, {15, 16, 17, 0, 4, 8, 12}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_HOP, 0x1D, 0x2B, 0x2D, "Hopper", 24, 22, 6, 2, 8, {0, 1, 2, 3, 4, 5, 6, 7}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_BELL, 0x50, 0x54, 0x6E, "Bell", 28, 24, 8, 2, 1, {3}, {NO}},
    {T_BEE, 0x50, 0x54, 0x6E, "Bee", 12, 10, 1, 2, 4, {12, 13, 14, 15}, {NO, NO, NO, NO}},
    /* the egg (3), how it cracks (4), the raptor: hatched (3), leaps, runs (4) */
    {T_RAPTOR, 0x24, 0x32, 0x36, "Raptor", 22, 24, 4, 3, 15, {10, 11, 12, 13, 14, 15, 16, 7, 8, 0, 22, 3, 4, 5, 6},
     {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_SHELL, 0x24, 0x32, 0x36, "Eggshell", 8, 8, 1, 0, 5, {9, 18, 19, 20, 21}, {NO, NO, NO, NO, NO}},
    {T_REX, 0x4C, 0x50, 0x69, "Big dinosaur", 38, 30, 28, 4, 1, {41}, {NO}},   /* its head; it is drawn into the background (mm6_rex7.h) */
    {T_FLAME, 0x4C, 0x50, 0x69, "Its flame", 14, 14, 1, 3, 9, {25, 26, 27, 28, 29, 30, 31, 32, 33}, {NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_RING, 0x4C, 0x50, 0x69, "Its chest's ball", 10, 10, 1, 3, 3, {40, 39, 41}, {NO, NO, NO}},
    /* Spring Man's stage */
    {T_EYES, 0x18, 0x26, 0x28, "Spring eyes", 16, 34, 6, 2, 8, {0, 1, 2, 3, 4, 5, 6, 7}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_GUN, 0x34, 0x42, 0x4C, "Purple cannon", 28, 26, 8, 2, 6, {0, 2, 3, 10, 11, 12}, {NO, NO, NO, NO, NO, NO}},
    {T_BASEBALL, 0x34, 0x42, 0x4C, "Baseball", 8, 8, 1, 2, 1, {18}, {NO}},
    /* it walks (13), looks over an edge (10), steps down (17) */
    {T_WORM, 0x39, 0x47, 0x51, "Spring worm", 20, 34, 10, 4, 40, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
     54, 55, 56, 57, 58, 66, 67, 68, 69, 70, 82, 83, 84, 85, 86, 87, 88}, {0}},
    {T_PAD, 0x88, 0x91, 0x47, "Spring pad", 48, 16, 0x7F, 0, 6, {0, 1, 2, 3, 4, 5}, {NO, NO, NO, NO, NO, NO}},
    {T_BOX, 0x19, 0x27, 0x29, "Arrow box", 32, 32, 0x7F, 0, 11, {0, 11, 2, 13, 1, 16, 17, 18, 19, 20, 21}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_HEAD, 0x19, 0x27, 0x29, "Its head", 32, 32, 1, 2, 16, {29, 28, 22, 23, 24, 25, 26, 27, 37, 36, 30, 31, 32, 33, 34, 35}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    /* Junk Man's stage */
    {T_MET, 0x02, 0x06, 0x0B, "Met", 16, 18, 2, 2, 10, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_PELLET, 0x04, 0x08, 0x0C, "Met shot", 5, 5, 1, 2, 1, {12}, {NO}},
    {T_METS, 0x04, 0x08, 0x0C, "Mets' door", 8, 8, 0x7F, 0, 1, {12}, {NO}},
    {T_PROP, 0x03, 0x07, 0x0B, "Propeller Met", 18, 24, 2, 2, 4, {0, 1, 2, 3}, {NO, NO, NO, NO}},
    {T_ROACH, 0x52, 0x56, 0x26, "Cockroach", 26, 14, 2, 2, 30, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29}, {0}},
    {T_WELDER, 0x52, 0x56, 0x26, "Welder robot", 36, 38, 6, 2, 1, {30}, {NO}},
    {T_SNAKE, 0x13, 0x1F, 0x22, "Scrap snake", 22, 20, 8, 4, 2, {0, 1}, {NO, NO}},
    {T_LINK, 0x13, 0x1F, 0x22, "Its body", 12, 12, 0x7F, 4, 1, {2}, {NO}},
    {T_BARREL, 0x32, 0x40, 0x4A, "Barrel", 46, 40, 0x7F, 0, 1, {0}, {NO}},
    {T_MAGNET, 0x16, 0x24, 0x26, "Magnet", 20, 38, 0x7F, 0, 1, {8}, {NO}},
    /* a cup, its propeller under it; the second seven: angry */
    {T_CUP, 0x90, 0x99, 0x26, "Flying cup", 32, 30, 0x7F, 0, 14, {1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}, {5, 6, 7, 8, 9, 10, 11, 5, 6, 7, 8, 9, 10, 11}},
    {T_PILE, 0x87, 0x8D, 0x26, "Robot in a heap", 28, 28, 4, 2, 1, {0}, {NO}},
    {T_HAND, 0x16, 0x24, 0x26, "Its hand", 6, 6, 1, 2, 1, {11}, {NO}},
    /* Cloud Man: floating (3), charged (3), pointing down, arms up (2); from 9 on (intro_at): he comes down as a top and his cloud forms */
    {T_CLOUD, 0x6E, 0, 0xA1, "Cloud Man", 36, 52, 28, 4, 20, {0, 1, 2, 14, 15, 16, 17, 22, 23, 3, 5, 3, 5, 9, 10, 11, 12, 13, 17, 0},
     {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_BOLT, 0x6F, 0x6D, 0xA1, "Lightning", 10, 28, 1, 2, 2 * BOLT, {30, 30, 30, 30, 30, 30, 30, 30, 30, 30}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_BALL, 0x6F, 0x6D, 0xA1, "Lightning ball", 22, 18, 1, 2, 4, {15, 17, 16, 18}, {NO, NO, NO, NO}},
    /* Freeze Man: stands, "come on" (4), runs (8), crouches (3), in the air, throws (2), throws at the floor (4), at the ceiling (5); from 28 on:
     * he breaks out of his ice */
    {T_FREEZE, 0x55, 0, 0x77, "Freeze Man", 28, 52, 28, 4, 39, {0, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 24, 25, 26, 27, 33, 34, 37, 38, 39, 40, 28, 29, 30, 31, 32,
     17, 18, 19, 20, 21, 22, 23, 0, 4, 41, 42}, {0}},
    {T_SNOW, 0x56, 0x5B, 0x77, "Ice ball", 14, 14, 1, 0, 12, {0, 1, 2, 3, 6, 5, 7, 4, 23, 24, 9, 10}, {0}},   /* and its pieces (2), and what runs over the floor (2) */
    {T_DAGGER, 0x56, 0x5B, 0x77, "Ceiling icicle", 10, 26, 1, 3, 8, {11, 12, 13, 14, 15, 16, 17, 18}, {0}},
    {T_BLOCK, 0x56, 0x5B, 0x77, "Block of ice", 8, 8, 1, 0, 1, {25}, {0}},
    /* Slash Man: crouched (2), leaps (4: 2-5), on the wall (3), strikes (5: 9-13), dives (3), slides down the wall; from 18 on: he whets his claws */
    {T_SLASH, 0x60, 0, 0x8B, "Slash Man", 34, 36, 28, 4, 29, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 30, 16, 17, 18, 31, 0, 29, 22, 23, 24, 25, 26, 27, 28, 22, 0}, {0}},
    {T_CLAW, 0x61, 0x61, 0x8C, "Claw wave", 44, 40, 1, 2, 3, {10, 11, 11}, {0}},
    {T_GOO, 0x61, 0x61, 0x8C, "Egg of goo", 14, 14, 1, 0, 12, {0, 1, 2, 3, 6, 29, 30, 5, 7, 25, 26, 4}, {0}},   /* 4-8: around the player, 9, 10: drops */
    /* Spring Man: as in his set up to 22, throws (3); from 26 on: he bounces in, his head goes round, he waves */
    {T_SPRING, 0x58, 0, 0x7B, "Spring Man", 32, 52, 28, 4, 46, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 37, 38, 39,
     3, 4, 28, 4, 3, 4, 29, 30, 29, 31, 29, 30, 29, 32, 1, 33, 34, 35, 36, 0}, {0}},
    {T_FIST, 0x5A, 0x5D, 0x7F, "Fist on a spring", 14, 18, 1, 3, 2, {8, 7}, {0}},
    {T_COIL, 0x5A, 0x5D, 0x7F, "Wild coil", 10, 22, 2, 2, 6, {4, 5, 6, 0, 1, 2}, {0}},
    /* Junk Man: as in his set without 33; from 35 on: he comes as a whirlwind, stands up, his arm */
    {T_JUNK, 0x45, 0, 0x63, "Junk Man", 32, 46, 28, 4, 47, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 34, 35,
     27, 28, 27, 28, 27, 28, 0, 1, 3, 6, 5, 3}, {0}},
    {T_SCRAP, 0x46, 0x4C, 0x64, "Scrap", 20, 20, 1, 3, 9, {0, 1, 2, 3, 4, 5, 6, 7, 10}, {0}},
    {T_HEAP, 0x46, 0x4C, 0x64, "Heap of scrap", 30, 30, 8, 4, 4, {10, 8, 9, 23}, {0}},
    /* Turbo Man's stage. The truck's pictures: mm6_turbo7.h */
    {T_TRUCK, 0x67, 0x67, 0x9C, "Truck", 36, 30, 32, 3, 7, {0}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_PLOW, 0x7E, 0x83, 0xB9, "Its spikes", 60, 22, 0x7F, 4, 1, {6}, {NO}},
    {T_ENGINE, 0x11, 0x19, 0x1F, "Engine robot", 26, 28, 4, 3, 12, {0, 1, 2, 11, 12, 13, 15, 16, 17, 18, 22, 23}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_CONE, 0x12, 0x1E, 0x21, "Traffic cone", 20, 34, 5, 2, 5, {0, 1, 2, 3, 4}, {NO, NO, NO, NO, NO}},
    {T_TYRE, 0x0A, 0x0E, 0x12, "Hanging tyre", 24, 24, 0x7F, 0, 5, {0, 1, 2, 3, 4}, {NO, NO, NO, NO, NO}},
    /* three barrels (5), two (4), one (4), the head alone */
    {T_TOTEM, 0x17, 0x25, 0x27, "Barrel totem", 20, 50, 8, 2, 19, {3, 12, 13, 14, 25, 8, 9, 10, 23, 20, 21, 22, 24, 0, 1, 2, 4, 18, 19},
     {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_KEG, 0x17, 0x25, 0x27, "Its barrel", 34, 12, 0x7F, 2, 6, {15, 16, 17, 5, 6, 7}, {NO, NO, NO, NO, NO, NO}},
    {T_VENT, 0x30, 0x3E, 0x48, "Flame", 10, 20, 0x7F, 4, 1, {0}, {NO}},
    {T_BEAM, 0x30, 0x3E, 0x48, "Shaft's flame", 10, 20, 0x7F, 28, 1, {0}, {NO}},
    {T_FACE, 0x65, 0x65, 0x99, "Road train", 34, 28, 32, 2, 3, {21, 22, 23}, {NO, NO, NO}},
    {T_ROCKET, 0x65, 0x65, 0x99, "Its missile", 24, 10, 1, 2, 6, {14, 15, 16, 17, 18, 19}, {NO, NO, NO, NO, NO, NO}},
    /* Turbo Man: as in his set up to 22 without 10 (4 there), then 25, 26, 27, 28 (the car's other picture); from 27 on: he comes down, his engine, looks about */
    {T_TURBO, 0x2D, 0, 0x45, "Turbo Man", 34, 46, 28, 4, 45, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 25, 26, 27, 28,
     5, 0, 1, 2, 3, 5, 2, 11, 2, 11, 2, 11, 0, 6, 7, 6, 7, 6}, {0}},
    {T_FIRE, 0x38, 0x46, 0x50, "Flame of his wheel", 10, 14, 1, 2, 8, {8, 9, 10, 11, 4, 5, 6, 7}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    /* Burst Man's stage. The countdown: its valve on top (7), to the left (7), to the right (7) */
    {T_COUNT, 0x15, 0x23, 0x25, "Countdown", 28, 24, 0x7F, 4, 21, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20},
     {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_MINE, 0x14, 0x22, 0x24, "Mine in a bubble", 20, 20, 0x7F, 0, 8, {0, 1, 2, 1, 0, 3, 4, 3}, {12, 12, 12, 12, 12, 12, 12, 12}},
    {T_FLAK, 0x3E, 0x4B, 0x156, "Its pieces", 6, 6, 1, 2, 2, {32, 31}, {NO, NO}},
    {T_FISH, 0x80, 0x85, 0xC2, "Fish", 26, 20, 2, 2, 5, {0, 1, 2, 3, 4}, {NO, NO, NO, NO, NO}},
    {T_DIVER, 0x27, 0x35, 0x39, "Diving Met", 18, 18, 2, 2, 11, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_CRAB, 0x3E, 0x4B, 0x56, "Crab machine", 52, 44, 32, 3, 14, {0, 1, 2, 3, 7, 8, 9, 10, 14, 16, 18, 20, 22, 24}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_FOAM, 0x3E, 0x4B, 0x156, "Its bubble", 24, 24, 1, 2, 6, {29, 30, 37, 38, 100, 102}, {NO, NO, NO, NO, NO, NO}},   /* (100 on: the bubbles of the mines) */
    {T_EMBER, 0x3E, 0x4B, 0x156, "Its flame", 20, 10, 1, 3, 3, {26, 27, 28}, {NO, NO, NO}},
    {T_RAFT, 0x14, 0x22, 0x24, "The liquid's surface", 40, 16, 0x7F, 0, 1, {5}, {NO}},
    /* Burst Man: as in his set, without 21; from 30 on: he comes down, throws his hand up */
    {T_BURST, 0x0C, 0, 0x14, "Burst Man", 32, 46, 28, 4, 42, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 22, 23, 24, 25, 26, 27, 28, 29, 30,
     3, 3, 2, 0, 28, 28, 29, 30, 29, 30, 29, 0}, {0}},
    {T_SOAP, 0x0B, 0x0F, 0x13, "Soap bubble", 16, 16, 1, 2, 4, {0, 5, 6, 5}, {NO, NO, NO, NO}},
    {T_LIFTER, 0x0B, 0x0F, 0x13, "Bubble from the floor", 36, 26, 0x7F, 0, 6, {18, 19, 20, 16, 17, 23}, {NO, NO, NO, NO, NO, NO}},
    {T_DANGER, 0x0B, 0x0F, 0x13, "Mine that takes him along", 14, 14, 1, 4, 12, {25, 26, 27, 32, 30, 51, 52, 48, 49, 50, 28, 29}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_SPIKED, 0x14, 0x22, 0x24, "The ceiling's spikes", 16, 16, 0x7F, 28, 1, {5}, {NO}},
    /* Shade Man's stage */
    {T_CROW, 0x68, 0x68, 0x9D, "Crow", 28, 30, 16, 4, 11, {0, 1, 2, 3, 4, 8, 9, 10, 16, 17, 18}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    /* walks (6), stands, turns, in the air, crouches; sparks (3), falls to pieces (3); its coffin comes up (5), shut, opens (2), with it in it (3): k_zombie */
    {T_ZOMBIE, 0x37, 0x45, 0x4F, "Zombie", 20, 32, 8, 2, 27, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}},
    {T_COFFIN, 0x37, 0x45, 0x4F, "Its coffin", 24, 32, 0x7F, 0, 8, {0, 0, 0, 0, 0, 0, 0, 0}, {0}},
    {T_CLOD, 0x37, 0x45, 0x4F, "Earth", 6, 6, 1, 0, 1, {55}, {NO}},
    {T_ARMOUR, 0x33, 0x41, 0x4B, "Suit of armour", 24, 28, 8, 1, 22, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_BLADE, 0x33, 0x41, 0x4B, "Its helmet's crest", 12, 12, 1, 2, 8, {24, 25, 26, 27, 28, 29, 30, 31}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_BAT, 0x23, 0x31, 0x33, "Bat", 22, 16, 4, 2, 16, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_CANDLE, 0x26, 0x34, 0x38, "Candle", 14, 24, 9, 0, 6, {0, 1, 2, 3, 4, 5}, {NO, NO, NO, NO, NO, NO}},
    {T_LANCER, 0x81, 0x86, 0xC3, "Lancer", 26, 38, 4, 2, 8, {3, 4, 5, 6, 7, 8, 10, 11}, {NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_WOLF, 0x81, 0x86, 0xC3, "Wolf", 34, 22, 4, 2, 9, {16, 17, 18, 22, 23, 24, 19, 20, 21}, {NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    /* shut, its eyes light up, opens (4), spits: the small one inside turns (5) */
    {T_PUMPKIN, 0x53, 0x57, 0x70, "Pumpkin", 44, 44, 32, 4, 12, {0, 3, 4, 5, 7, 9, 10, 13, 14, 15, 16, 17}, {NO, NO, NO, NO, NO, NO, NO, 24, 25, 24, 25, 24}},
    {T_SEED, 0x53, 0x57, 0x70, "Its seed", 8, 8, 1, 2, 1, {22}, {NO}},
    {T_SLAB, 0x5E, 0x5F, 0x87, "Lift", 254, 16, 0x7F, 0, 1, {5}, {NO}},
    /* Shade Man: as in his set; from 32 on: he comes down, folds his wings, looks about */
    {T_SHADE, 0x49, 0x00, 0x67, "Shade Man", 30, 48, 28, 4, 48, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 12, 13, 12, 8, 0, 1, 2, 3, 4, 5, 6, 7, 6, 7, 4, 0}, {0}},
    {T_STONE, 0x4F, 0x53, 0x6B, "Ray that turns to stone", 12, 12, 1, 0, 14, {0, 2, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_STATUE, 0x4F, 0x53, 0x6B, "Mega Man in stone", 8, 8, 1, 0, 1, {0}, {NO}},
    {T_NOISE, 0x4F, 0x53, 0x6B, "Noise Crush", 16, 16, 1, 3, 3, {32, 33, 34}, {NO, NO, NO}},
    {T_CRUSH, 0x4F, 0x53, 0x6B, "Noise Crush, the big one", 22, 28, 1, 5, 3, {29, 30, 31}, {NO, NO, NO}},
    /* The opening stage. The Mad Grinder's pictures: mm6_open7.h */
    {T_GRINDER, 0x4E, 0x52, 106, "Mad Grinder", 56, 24, 16, 3, 12, {0}, {0}},   /* (a shot of MM7's takes 2 of its 32) */
    {T_DRUM, 0x4E, 0x52, 106, "Its drum", 64, 26, 0x7F, 3, 1, {47}, {NO}},
    {T_MANE, 0x4E, 0x52, 106, "Its mane", 16, 16, 1, 3, 4, {47, 48, 49, 50}, {NO, NO, NO, NO}},
    {T_WRECK, 0x4E, 0x52, 106, "A piece of it", 8, 8, 1, 0, 5, {51, 53, 55, 57, 59}, {NO, NO, NO, NO, NO}},
    /* Bass: stands (2), fires (2), jumps (4), fires in the air, has had enough (4), the beam (3) */
    {T_BASS, 0x4A, 0x00, 104, "Bass", 20, 34, 9, 4, 16, {5, 4, 10, 11, 35, 36, 37, 38, 9, 12, 13, 14, 15, 20, 21, 22}, {0}},
    {T_BASSHOT, 0x4B, 0x4F, 104, "His shot", 12, 8, 1, 3, 1, {6}, {NO}},
    /* The Robot Museum: mm6_museum7.h */
    {T_CAPSULE, 0x62, 0x62, 141, "Wily and Guts Man", 40, 40, 0x7F, 0, 19, {0}, {0}},
    {T_MASH, 0x6D, 0x6C, 160, "Mash", 44, 44, 0x1B, 6, 36, {0, 17, 18, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 19, 20, 21, 22, 23, 32, 24, 25, 33, 26, 27, 28, 29, 30, 35, 36, 37}, {0}},
    {T_MASHHEAD, 0x6D, 0x6C, 160, "Its head", 20, 16, 0x7F, 6, 8, {38, 39, 40, 41, 42, 43, 44, 45}, {0}},
    /* Wily's castle, stage 1: mm6_wily71.h */
    {T_RAIL, 0x3C, 0x49, 0x54, "Platform on a rail", 32, 26, 0x7F, 0, 11, {8, 9, 10, 11, 8, 9, 10, 11, 8, 9, 10}, {0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7}},
    {T_BIGSHOT, 0x4B, 0x4F, 104, "His big shot", 22, 22, 1, 6, 3, {7, 8, 9}, {NO, NO, NO}},
    {T_GUTSG, 0x66, 0x66, 155, "Guts Man G", 34, 48, 0x1B, 4, 27, {0}, {0}},
    {T_BOULDER, 0x66, 0x66, 155, "His boulder", 28, 28, 0x7F, 4, 1, {7}, {NO}},
    {T_RUBBLE, 0x66, 0x66, 155, "A piece of it", 14, 14, 1, 3, 2, {11, 12}, {NO, NO}},
    /* stage 2: mm6_wily72.h */
    {T_TOWER, 0x30, 0x3E, 0x48, "The tower's flames", 10, 20, 0x7F, 4, 1, {0}, {NO}},
    {T_LAMP, 0x30, 0x3E, 0x48, "A block's lamps", 8, 8, 0x7F, 0, 4, {0}, {NO}},
    /* Bass with Treble: stands (2), has landed, flies (2: with the flame), fires in the air (2), on the ground (2), hovers (3), jumps (4), beaten (2), the beam (3) */
    {T_SUPERB, 0x4A, 0x00, 115, "Bass with Treble", 22, 36, 0x1B, 4, 21, {39, 41, 49, 51, 52, 57, 58, 59, 60, 67, 68, 69, 70, 72, 74, 76, 81, 82, 20, 21, 22}, {0}},
    /* its last machine: mm6_turtle7.h */
    {T_GAMER, 0x79, 0x74, 0xA9, "The turtle machine", 26, 22, 0x1B, 2, 1, {36}, {NO}},
    {T_TSHELL, 0x79, 0x74, 0xA9, "Its shell", 58, 42, 0x7F, 2, 1, {36}, {NO}},
    {T_TFIRE, 0x79, 0x74, 0x1A9, "Its fire", 10, 14, 1, 4, 4, {13, 14, 15, 16}, {NO, NO, NO, NO}},
    {T_TURTLE, 0x79, 0x74, 0xA9, "A small turtle", 20, 14, 2, 3, 9, {22, 23, 24, 25, 30, 31, 32, 37, 38}, {NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_MASK, 0x7A, 0x75, 0xAA, "The demon mask", 46, 78, 0x1B, 2, 1, {40}, {NO}},   /* mm6_mask7.h */
    {T_MROCKET, 0x7A, 0x75, 0xAA, "Its rocket", 18, 8, 1, 3, 2, {33, 34}, {NO, NO}},
    {T_SKULL, 0x7A, 0x75, 0xAA, "Its bomb", 14, 14, 1, 4, 7, {26, 27, 28, 29, 30, 31, 32}, {NO, NO, NO, NO, NO, NO, NO}},
    {T_RAY, 0x7A, 0x75, 0xAA, "Its ray", 8, 16, 1, 4, 18, {40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_STRIDER, 0x6A, 0x6A, 0x9F, "The skull machine", 40, 64, 0x1B, 6, 1, {35}, {NO}},   /* mm6_skull7.h */
    {T_LITTLE, 0x6A, 0x6A, 0x9F, "A little skull", 22, 20, 3, 3, 10, {6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, {NO, NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_FOOT, 0x6A, 0x6A, 0x9F, "Its leg", 22, 28, 0x7F, 4, 1, {35}, {NO}},
    {T_WILYCAP, 0x9C, 0xAF, 0xC6, "Wily's capsule", 48, 48, 0x1B, 6, 1, {9}, {NO}},
    {T_ORB, 0x84, 0x89, 0xC6, "Its orb", 14, 14, 0x7F, 4, 9, {73, 75, 74, 76, 78, 77, 79, 81, 80}, {NO, NO, NO, NO, NO, NO, NO, NO, NO}},
    {T_HELD, 0x9C, 0xAF, 0xF1, "Ice around him", 8, 8, 0x7F, 0, 1, {19}, {NO}},
    {T_SCOOT, 0x3B, 0x48, 0x53, "Rocket platform", 34, 24, 0x7F, 0, 17, {16, 17, 18, 18, 18, 19, 19, 19, 20, 20, 20, 21, 21, 21, 22, 22, 22}, {NO, NO, NO, 29, 30, NO, 29, 30, NO, 29, 30, NO, 29, 30, NO, 29, 30}},   /* stage 3: mm6_wily73.h */
    {T_PUNCH, 0x4B, 0x4F, 104, "His rocket fist", 20, 10, 1, 6, 3, {3, 4, 5}, {NO, NO, NO}},
};
/* The frames of T_STEGO and T_RIDE: up to three of their set, the hindmost first, the first `dx` px to the right */
static const struct { uint8_t part[3]; int8_t dx; } k_stego[11] = {
    {{NO, 1, NO}, 0}, {{NO, 3, NO}, 0}, {{NO, 5, NO}, 0},      /* it walks */
    {{NO, 23, NO}, 0}, {{NO, 27, NO}, 0}, {{NO, 36, NO}, 0},   /* throws its plates */
    {{NO, 9, NO}, 0},                                          /* fires */
    {{18, 0, 11}, -28}, {{18, 0, 11}, 0}, {{20, 0, 11}, 0}, {{22, 0, 11}, 0},   /* its tail strikes */
}, k_ride[19] = {
    {{NO, 3, NO}, 0}, {{NO, 4, NO}, 0}, {{NO, 5, NO}, 0}, {{NO, 6, NO}, 0}, {{NO, 7, NO}, 0}, {{NO, 8, NO}, 0},   /* folded, wakes up */
    {{11, 9, 10}, 0}, {{13, 0, 12}, 0}, {{2, 0, 1}, 0}, {{2, 15, 1}, 0},        /* gets up, stands, nods */
    {{37, 32, 33}, 0}, {{42, 0, 38}, 0}, {{48, 43, 44}, 0}, {{52, 0, 49}, 0},   /* walks */
    {{11, 17, 10}, 0}, {{20, 18, 19}, 0}, {{45, 21, 28}, 0}, {{27, 25, 26}, 0}, /* crouches, jumps, falls */
    {{11, 29, 10}, 0},                                                          /* lands */
};
/* T_ZOMBIE's and T_COFFIN's likewise; up: of the shut coffin only so many px are out of the ground yet */
static const struct { uint8_t part[3], up; } k_zombie[27] = {
    {{0, 1, 2}, 0}, {{3, 4, 5}, 0}, {{6, 1, 7}, 0}, {{8, 9, 10}, 0}, {{11, 12, 13}, 0}, {{14, 9, 15}, 0}, {{16, NO, NO}, 0}, {{17, NO, NO}, 0}, {{18, NO, NO}, 0}, {{21, NO, NO}, 0},
    {{30, 31, 32}, 0}, {{33, 38, 42}, 0}, {{39, 31, 44}, 0}, {{50, 48, 47}, 0}, {{52, 51, 49}, 0}, {{54, 53, 49}, 0},
    {{25, NO, NO}, 6}, {{25, NO, NO}, 12}, {{25, NO, NO}, 18}, {{25, NO, NO}, 24}, {{25, NO, NO}, 30}, {{25, NO, NO}, 0}, {{24, 16, 26}, 0}, {{24, 16, 27}, 0}, {{24, 16, NO}, 0}, {{24, 17, NO}, 0}, {{24, 21, NO}, 0},
}, k_coffin[8] = {{{24, NO, NO}, 0}, {{24, 27, NO}, 0}, {{25, NO, NO}, 0}, {{25, NO, NO}, 6}, {{25, NO, NO}, 12}, {{25, NO, NO}, 18}, {{25, NO, NO}, 24}, {{25, NO, NO}, 30}};
#undef NO
enum { NKIND = sizeof k_kind / sizeof k_kind[0] };
/* Robot Masters (block 0) and weapons have their tiles raw in the ROM, some pieces for each frame: from this table of bank $81 on a pointer a frame, to
 * pieces of u8 rows of 16 bytes, u24 address, u8 place in VRAM (rows of 8 tiles; bit 7: the last) */
static const struct { uint8_t set; uint16_t table; } k_raw[] = {{0x6E, 0xCF9D}, {0x7D, 0xD1CB}, {0x5C, 0xC09C}, {0x55, 0xC8C5}, {0x40, 0xBFEB}, {0x60, 0xCD27}, {0x64, 0xC132}, {0x58, 0xC9AD}, {0x5D, 0xC114}, {0x45, 0xC481}, {0x43, 0xC069}, {0x2D, 0xC3B5}, {0x3F, 0xBFC9}, {0x0C, 0xC318}, {0x42, 0xC025}, {0x41, 0xC00D}, {0x49, 0xC5F0}, {0x4A, 0xC77F}, {0x6C, 0xCE0C}};
/* what a kind brings along: loaded with it */
static const uint8_t k_child[][2] = {{T_CANNON, T_SHOT}, {T_CANNON, T_BOMB}, {T_BIRD, T_EGG}, {T_BIRD, T_CHICK}, {T_SHIELD, T_BLAST}, {T_SPINNER, T_SPARK}, {T_HANGER, T_ICICLE},
                                      {T_BEAR, T_FLAKE}, {T_SLED, T_ROLLER}, {T_BRIDGE, T_SHARD},
                                      {T_STEGO, T_CUTTER}, {T_STEGO, T_MISSILE}, {T_BELL, T_BEE}, {T_RAPTOR, T_SHELL}, {T_REX, T_FLAME}, {T_REX, T_RING},
                                      {T_CLOUD, T_BOLT}, {T_CLOUD, T_BALL},
                                      {T_FREEZE, T_SNOW}, {T_FREEZE, T_DAGGER}, {T_FREEZE, T_BLOCK}, {T_SLASH, T_CLAW}, {T_SLASH, T_GOO}, {T_GUN, T_BASEBALL}, {T_BOX, T_HEAD}, {T_SPRING, T_FIST}, {T_SPRING, T_COIL},
                                      {T_MET, T_PELLET}, {T_METS, T_PROP}, {T_PROP, T_PELLET}, {T_WELDER, T_ROACH}, {T_SNAKE, T_LINK}, {T_CUP, T_PILE}, {T_PILE, T_HAND}, {T_JUNK, T_SCRAP}, {T_JUNK, T_HEAP},
                                      {T_TRUCK, T_PLOW}, {T_CONE, T_PELLET}, {T_TOTEM, T_KEG}, {T_FACE, T_ROCKET}, {T_TURBO, T_FIRE},
                                      {T_MINE, T_FLAK}, {T_DIVER, T_PELLET}, {T_CRAB, T_FOAM}, {T_CRAB, T_EMBER}, {T_BURST, T_SOAP}, {T_BURST, T_LIFTER}, {T_BURST, T_DANGER}, {T_BURST, T_SPIKED},
                                      {T_ZOMBIE, T_COFFIN}, {T_ZOMBIE, T_CLOD}, {T_ARMOUR, T_BLADE}, {T_PUMPKIN, T_SEED}, {T_SHADE, T_STONE}, {T_SHADE, T_STATUE}, {T_SHADE, T_NOISE}, {T_SHADE, T_CRUSH},
                                      {T_GRINDER, T_DRUM}, {T_GRINDER, T_MANE}, {T_GRINDER, T_WRECK}, {T_GRINDER, T_MET}, {T_BASS, T_BASSHOT}, {T_MASH, T_MASHHEAD}, {T_GUTSG, T_BOULDER}, {T_GUTSG, T_RUBBLE}, {T_TOWER, T_LAMP}, {T_SUPERB, T_BASSHOT}, {T_SUPERB, T_PUNCH}, {T_GAMER, T_TSHELL}, {T_GAMER, T_TFIRE}, {T_GAMER, T_TURTLE}, {T_MASK, T_MROCKET}, {T_MASK, T_SKULL}, {T_MASK, T_RAY}, {T_STRIDER, T_LITTLE}, {T_STRIDER, T_FOOT}, {T_WILYCAP, T_ORB}, {T_WILYCAP, T_HELD}};
/* the Robot Master of a stage: he waits in its last room */
static const uint8_t k_master[NST] = {T_CLOUD, T_FREEZE, T_SLASH, T_SPRING, T_JUNK, T_TURBO, T_BURST, T_SHADE};
/* The sprite colours of the pages from `page` on; a stage's last row is the Robot Master's room. A kind takes those of the first page it stands on, so a kind's pages must have the same */
static const struct { uint8_t stage, page, pal[2][3]; } k_colour[] = {
    {0, 0, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},
    {0, 12, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x27}}},   /* the clouds */
    {0, 17, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},
    {0, 20, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},   /* the soldier */
    {0, 21, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},
    {0, 30, {{0x0F, 0x22, 0x30}, {0x0F, 0x27, 0x30}}},   /* Cloud Man */
    {1, 0, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x37}}},    /* polar bear, flyer, crawler */
    {1, 7, {{0x0F, 0x21, 0x30}, {0x0F, 0x16, 0x27}}},    /* the icicle hangers */
    {1, 11, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x37}}},
    {1, 13, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},   /* the soldier */
    {1, 17, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x37}}},   /* the spinner */
    {1, 20, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x37}}},   /* the second bear */
    {1, 22, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},   /* the sleds */
    {1, 28, {{0x0F, 0x21, 0x30}, {0x0F, 0x13, 0x30}}},   /* Freeze Man */
    {2, 0, {{0x0F, 0x2B, 0x30}, {0x0F, 0x17, 0x27}}},    /* the stegosaurus */
    {2, 2, {{0x0F, 0x11, 0x30}, {0x0F, 0x17, 0x27}}},    /* the logs */
    {2, 5, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},    /* the jets */
    {2, 6, {{0x0F, 0x2B, 0x30}, {0x0F, 0x16, 0x27}}},
    {2, 8, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},    /* the long neck, the soldier, the hoppers */
    {2, 26, {{0x0F, 0x1A, 0x30}, {0x0F, 0x12, 0x27}}},   /* the raptors and their eggs */
    {2, 30, {{0x0F, 0x1C, 0x30}, {0x0F, 0x16, 0x27}}},   /* Slash Man */
    {3, 0, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},    /* the purple cannons */
    {3, 8, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},    /* the spring worms */
    {3, 16, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x27}}},   /* the cannon robots, the pads */
    {3, 24, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},   /* the soldiers */
    {3, 27, {{0x0F, 0x00, 0x30}, {0x0F, 0x16, 0x28}}},   /* Spring Man */
    {4, 0, {{0x0F, 0x1A, 0x30}, {0x0F, 0x17, 0x27}}},    /* Mets, cockroaches */
    {4, 10, {{0x0F, 0x10, 0x30}, {0x0F, 0x16, 0x27}}},   /* the barrels */
    {4, 15, {{0x0F, 0x2C, 0x30}, {0x0F, 0x14, 0x27}}},   /* the scrap snakes, the magnets */
    {4, 19, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},   /* the cups */
    {4, 23, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},   /* the purple cannons */
    {4, 26, {{0x0F, 0x00, 0x10}, {0x0F, 0x16, 0x27}}},   /* Junk Man */
    {5, 0, {{0x0F, 0x00, 0x30}, {0x0F, 0x1A, 0x27}}},    /* the truck, the engines */
    {5, 4, {{0x00, 0x10, 0x30}, {0x0F, 0x16, 0x27}}},    /* cones, tyres, barrels */
    {5, 5, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},    /* the soldier */
    {5, 6, {{0x00, 0x10, 0x30}, {0x0F, 0x16, 0x27}}},
    {5, 23, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},   /* the road train */
    {5, 28, {{0x0F, 0x00, 0x30}, {0x0F, 0x1A, 0x27}}},   /* engines */
    {5, 31, {{0x0F, 0x21, 0x30}, {0x0F, 0x16, 0x27}}},   /* Turbo Man */
    {6, 0, {{0x0F, 0x21, 0x30}, {0x0F, 0x16, 0x27}}},
    {6, 13, {{0x0F, 0x13, 0x30}, {0x0F, 0x16, 0x27}}},   /* the crab machine */
    {6, 14, {{0x0F, 0x21, 0x30}, {0x0F, 0x16, 0x27}}},
    {6, 30, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x27}}},   /* Burst Man */
    {7, 0, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {7, 14, {{0x0F, 0x13, 0x30}, {0x0F, 0x16, 0x27}}},   /* the pumpkin */
    {7, 15, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},

    {7, 41, {{0x0F, 0x14, 0x30}, {0x0F, 0x1A, 0x27}}},   /* Shade Man */
    {8, 0, {{0x0F, 0x10, 0x30}, {0x0F, 0x16, 0x27}}},    /* Mets, walkers */
    {8, 8, {{0x0F, 0x10, 0x30}, {0x0F, 0x14, 0x27}}},    /* the Mad Grinder */
    {8, 9, {{0x0F, 0x10, 0x30}, {0x0F, 0x16, 0x27}}},
    {8, 11, {{0x0F, 0x10, 0x30}, {0x0F, 0x00, 0x27}}},   /* Bass */
    {9, 0, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x27}}},
    {9, 5, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x27}}},    /* Mash */
    {10, 0, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {10, 13, {{0x0F, 0x00, 0x30}, {0x0F, 0x16, 0x27}}},  /* the totem's iron */
    {10, 14, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {10, 22, {{0x0F, 0x10, 0x30}, {0x0F, 0x00, 0x27}}},  /* Bass */
    {10, 23, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {10, 27, {{0x0F, 0x10, 0x30}, {0x0F, 0x16, 0x27}}},  /* Guts Man */
    {11, 0, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {11, 10, {{0x0F, 0x13, 0x30}, {0x0F, 0x00, 0x27}}},  /* Bass with Treble */
    {11, 11, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {11, 12, {{0x0F, 0x00, 0x30}, {0x0F, 0x16, 0x27}}},  /* the totem's iron */
    {11, 13, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {11, 14, {{0x0F, 0x00, 0x30}, {0x0F, 0x16, 0x27}}},
    {11, 15, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {11, 23, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},  /* the last machine */
    {12, 0, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},   /* the purple cannons */
    {12, 3, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},   /* the soldier */
    {12, 4, {{0x0F, 0x14, 0x30}, {0x0F, 0x16, 0x27}}},   /* Mets, jets */
    {12, 7, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x27}}},
    {12, 12, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},  /* the soldier */
    {12, 13, {{0x0F, 0x00, 0x30}, {0x0F, 0x16, 0x27}}},  /* the rocket platforms */
    {12, 16, {{0x0F, 0x1A, 0x30}, {0x0F, 0x16, 0x27}}},
    {12, 22, {{0x0F, 0x2B, 0x30}, {0x0F, 0x17, 0x27}}},  /* the stegosaurus */
    {12, 23, {{0x0F, 0x21, 0x30}, {0x0F, 0x16, 0x27}}},  /* the diving Mets */
    {12, 28, {{0x0F, 0x13, 0x30}, {0x0F, 0x16, 0x27}}},  /* the crab machine */
    {12, 29, {{0x0F, 0x12, 0x30}, {0x0F, 0x16, 0x27}}},
    {12, 35, {{0x0F, 0x10, 0x30}, {0x0F, 0x16, 0x27}}},  /* the mask */
    {13, 0, {{0x0F, 0x00, 0x30}, {0x0F, 0x16, 0x27}}},
    {13, 7, {{0x0F, 0x10, 0x30}, {0x0F, 0x16, 0x27}}},   /* the skull machine */
    {13, 8, {{0x0F, 0x00, 0x30}, {0x0F, 0x16, 0x27}}},
    {13, 9, {{0x0F, 0x21, 0x30}, {0x0F, 0x16, 0x27}}},   /* the capsule */
};
/* Objects that a stage controller of MM7 makes, not its list: the clouds of Cloud Man's stage go round, clockwise, around x, y. `at`: where
 * on its way each is at clock 0. The last two go side by side, 144 px apart. */
static const struct { uint8_t stage, page, x, y, r; uint16_t period, at; } k_lift[] = {
    {0, 13, 96, 144, 32, 180, 0}, {0, 14, 80, 128, 64, 480, 0}, {0, 14, 224, 96, 64, 480, 0},
};
enum { NLIFT = sizeof k_lift / sizeof k_lift[0] };
/* Slash Man's logs, also a controller's: x, and frames ahead of the clock */
static const struct { uint8_t page, x, at; } k_log[] = {{2, 128, 0}, {3, 112, 100}, {4, 36, 0}};

static Mm2Kind s_kind[MAXK];
static Mm2Frame s_frame[MAXF];
static Mm2Spr s_spr[MAXS];
static Mm2Anim s_anim[2 * MAXK];                         /* a kind's: all its frames; a Robot Master's intro */
static uint8_t s_chr[NST][2][MAXV * 16];                 /* [stage][1: the last room, the Robot Master's]: his tiles would not fit in with the rest */
static uint16_t s_num[MAXV];                             /* a stage's tile n is tile n of that */
enum { RX_PAGE = 20 };                                   /* mm6_rex7.h */
static int s_last;                                       /* building: which of the two */
static unsigned s_nk, s_nf, s_ns;
static struct { int ok; Mm2Stage def; Mm2Obj obj[MAXO]; Mm2Room room[MAXR]; uint16_t kind[MAXK]; uint16_t nvt[2]; } s_st[NST];

static int idx(int k) { return k - MM6X_MM7_FIRST; }
int mm6_en7x_ready(int k) { return mm6x_is_mm7(k) && s_st[idx(k)].ok; }
const Mm2Stage *mm6_en7x_stage(int k) { return &s_st[idx(k)].def; }
const Mm2Obj *mm6_en7x_obj(int k, unsigned i) { return &s_st[idx(k)].obj[i]; }
const Mm2Room *mm6_en7x_room(int k, unsigned r) { return &s_st[idx(k)].room[r]; }
unsigned mm6_en7x_stage_kind(int k, unsigned i) { return s_st[idx(k)].kind[i]; }
const Mm2Kind *mm6_en7x_kind(unsigned i) { return i - MM6_EN7X_KBASE < s_nk ? &s_kind[i - MM6_EN7X_KBASE] : NULL; }
const Mm2Frame *mm6_en7x_frame(unsigned i) { return i - MM6_EN7X_FBASE < s_nf ? &s_frame[i - MM6_EN7X_FBASE] : NULL; }
const Mm2Spr *mm6_en7x_spr(unsigned i) { return i - MM6_EN7X_SBASE < s_ns ? &s_spr[i - MM6_EN7X_SBASE] : NULL; }
const Mm2Anim *mm6_en7x_anim(unsigned i) { return i - MM6_EN7X_ABASE < 2 * s_nk ? &s_anim[i - MM6_EN7X_ABASE] : NULL; }

/* ---- pictures ------------------------------------------------------------ */
static uint8_t s_vram[VTILES * 32];
static uint16_t s_far[48][64];                           /* [colour of the set][NES colour] */

/* a packed block into VRAM as its layout says; block 0: nothing */
static int load_block(unsigned block)
{
    static uint8_t data[0x10000];
    const unsigned len = block ? mm6x7_unpack(block, data, sizeof data) : 0;
    uint32_t a = LAYOUTS + mm6x7_u16(LAYOUTS + 2u * block);
    memset(s_vram, 0, sizeof s_vram);
    if (!len) return !block;
    if (!mm6x7_u8(a)) memcpy(s_vram, data, len < sizeof s_vram ? len : sizeof s_vram);
    else for (unsigned at = 0, last = 0; !last; a += 2) {
        unsigned n = mm6x7_u8(a) * 16u;
        const unsigned f = mm6x7_u8(a + 1), to = (f & 0x3F) * 512u;
        if (at + n > len) n = len - at;                  /* (some layouts ask for more than the block has) */
        if (to + n > sizeof s_vram) return 0;
        memcpy(s_vram + to, data + at, n);
        at += n; last = f & 0x80;
    }
    return 1;
}
static int load_set(int t)
{
    uint8_t rgb[16 * 3];
    if (!load_block(k_kind[t].block) || !mm6x7_colours(k_kind[t].pal, rgb)) return 0;
    mm6x7_far(rgb, 16, s_far);
    return 1;
}
/* the tiles of frame f of a set of k_raw[] (a frame may leave some of the ones before it); other sets have theirs already */
static void raw_tiles(unsigned set, unsigned f)
{
    unsigned i = 0;
    while (k_raw[i].set != set) if (++i == sizeof k_raw / sizeof k_raw[0]) return;
    if (set == 0x41) f = 0;                              /* (its table ends at 6, all alike) */
    for (unsigned g = 0; g <= f; ++g)
        for (uint32_t a = 0x10000u + mm6x7_u16(0x10000u + k_raw[i].table + 2 * g); mm6x7_u8(a); a += 5) {
            const uint32_t n = mm6x7_u8(a) * 16u, from = mm6x7_ptr(a + 1), to = (mm6x7_u8(a + 4) & 0x7F) * 512u;
            for (uint32_t j = 0; j < n && to + j < sizeof s_vram; ++j) s_vram[to + j] = mm6x7_u8(from + j);
            if (mm6x7_u8(a + 4) & 0x80) break;
        }
}
/* Frame f of the set onto the canvas: its colours, 0 nothing. The first sprite of a frame is in front. */
static int draw_set(unsigned set, unsigned f, int dy, uint8_t c[CANVAS][CANVAS])
{
    const uint32_t a = mm6x7_ptr((FRAMES & 0x70000u) + mm6x7_u16(FRAMES + 2u * set) + 3 * f);
    raw_tiles(set, f);
    for (unsigned i = mm6x7_u8(a); i--; ) {
        const uint32_t p = a + 1 + 4 * i;
        const int x0 = MID + (int8_t)mm6x7_u8(p), y0 = MID + dy + (int8_t)mm6x7_u8(p + 1), size = mm6x7_u8(p + 3) & 1 ? 16 : 8;
        const unsigned tile = mm6x7_u8(p + 2), at = mm6x7_u8(p + 3);
        if (x0 < 0 || y0 < 0 || x0 + size > CANVAS || y0 + size > CANVAS) return 0;
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                const int sx = at & 0x40 ? size - 1 - x : x, sy = at & 0x80 ? size - 1 - y : y;
                const uint8_t *g = s_vram + ((tile + 16u * (unsigned)(sy >> 3) & 0xF0) | (tile + (unsigned)(sx >> 3) & 15)) * 32u + 2 * (sy & 7);
                const int b = 7 - (sx & 7), v = (g[0] >> b & 1) | (g[1] >> b & 1) << 1 | (g[16] >> b & 1) << 2 | (g[17] >> b & 1) << 3;
                if (v) c[y0 + y][x0 + x] = (uint8_t)v;
            }
    }
    return 1;
}
static int draw_at(int t, unsigned f, int dy, uint8_t c[CANVAS][CANVAS]) { return draw_set(k_kind[t].set, f, dy, c); }
static int draw(int t, unsigned f, uint8_t c[CANVAS][CANVAS]) { return draw_at(t, f, 0, c); }
/* Thunder Bolt, weapon 69 (sprite set $5C, colours 1-6 the ball from white to dark, 11-13 its sparks), as 28 tiles of MM6's: the order
 * is gen_weapon_data.py's. The light ones become MM6's colour 2, the dark ones 3, the edge 1; the sparks are 2 alone. NULL: no ROM */
const uint8_t *mm6_en7x_weapon_chr(void)
{
    enum { BALL, RING, SPARK, FLASH };
    /* a run of tiles n from t on, w a row: frame f from x, y on; past `fold` pixels (0: none) it goes back, its halves are alike */
    static const struct { uint8_t t, n, w, f, how, fold; int8_t x, y; } k[] = {
        {0, 1, 1, 0, BALL, 12, -22, -12}, {1, 1, 1, 0, BALL, 12, -14, -12}, {2, 1, 1, 0, BALL, 12, -22, -4}, {3, 1, 1, 0, BALL, 12, -14, -4},
        {4, 1, 1, 0, SPARK, 0, 3, -11}, {5, 1, 1, 0, SPARK, 0, -8, -16}, {6, 1, 1, 0, SPARK, 0, 5, 3}, {7, 1, 1, 0, SPARK, 0, -6, 8}, {8, 1, 1, 0, SPARK, 0, 18, -9},
        {9, 1, 1, 2, SPARK, 0, -19, -16}, {10, 1, 1, 2, SPARK, 0, 16, 2}, {11, 1, 1, 2, SPARK, 0, -9, 11}, {12, 1, 1, 2, SPARK, 0, -11, -15}, {13, 1, 1, 2, SPARK, 0, -23, 5},
        {14, 1, 1, 8, BALL, 0, -8, -8}, {15, 4, 2, 17, FLASH, 0, -16, -16}, {19, 3, 1, 18, RING, 0, -8, -24}, {22, 4, 1, 19, RING, 0, -8, -32},
        {26, 1, 1, 14, SPARK, 0, -4, -4}, {27, 1, 1, 15, SPARK, 0, -4, -4},
    };
    static const uint8_t k_ice[16] = {0, 2, 2, 3, 3, 1, 1};
    static const uint8_t k_of[2][16] = {{0, 2, 2, 2, 3, 1, 1}, {0, 2, 2, 3, 3, 1, 1, 0, 0, 0, 0, 2, 2}};
    /* Freeze Cracker's, from 28 on, sprite set $40; all but the last two mirrored at 0, 0 */
    static const struct { uint8_t n, w, f, fold; int8_t x, y; } ice[] = {
        {4, 2, 3, 1, -12, -12}, {4, 2, 4, 1, -12, -12}, {1, 1, 8, 1, -8, -8}, {1, 1, 5, 0, 1, -7}, {1, 1, 7, 0, -5, -5},
        {1, 1, 0, 1, -8, -8}, {4, 2, 1, 1, -12, -12}, {1, 1, 2, 0, -8, -16}, {1, 1, 2, 0, -16, -8},
    };
    /* Slash Claw's, from 46 on, set $64, frames 8-12: the tiles of its wave at three quarters of the size */
    static const uint8_t k_wave[16] = {0, 2, 2, 3, 3, 3, 3, 3, 3, 3, 2, 3, 3, 3, 3, 1};
    static const struct { uint8_t f; int8_t x, y; } claw[] = {
        {8, -5, -7}, {8, 3, -7}, {8, -13, 1}, {9, -39, -15}, {9, -39, -7}, {9, -31, -7}, {9, -23, -7}, {9, -15, -7}, {9, -7, -7}, {9, 1, -7},
        {10, -40, -15}, {10, -32, -15}, {10, -40, -7}, {10, -32, -7}, {10, -24, -7}, {10, -16, -7}, {10, -8, -7}, {10, 0, -7},
        {11, -37, -16}, {11, -29, -16}, {11, -37, -8}, {11, -29, -8}, {11, -21, -8}, {11, -21, 0},
        {12, -37, -16}, {12, -29, -16}, {12, -21, -16}, {12, -37, -8}, {12, -29, -8},
    };
    enum { BOLT = 28, ICE = 18, CLAW = sizeof claw / sizeof claw[0], COIL = 9, JUNK = 6, FIRE = 8, WRAP = 25, RINGS = 16 };
    static uint8_t chr[(BOLT + ICE + CLAW + COIL + JUNK + FIRE + WRAP + RINGS) * 16];
    static int done;
    if (done) return chr;
    if (!mm6_crossover_has_mm7()) return NULL;
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i) {
        uint8_t c[CANVAS][CANVAS] = {{0}};
        memset(s_vram, 0, sizeof s_vram);
        if (!draw_set(0x5C, k[i].f, 0, c)) return NULL;
        for (int p = 0; p < k[i].n * 64; ++p) {
            int x = MID + k[i].x + p / 64 % k[i].w * 8 + p % 8, y = MID + k[i].y + p / 64 / k[i].w * 8 + p / 8 % 8;
            const int x0 = MID - 22, y0 = MID - 12;      /* (the big ball's box) */
            if (k[i].fold && x - x0 >= k[i].fold) x = 2 * (x0 + k[i].fold) - 1 - x;
            if (k[i].fold && y - y0 >= k[i].fold) y = 2 * (y0 + k[i].fold) - 1 - y;
            const int v = c[y][x], on_ball = (2 * (x - MID) + 21) * (2 * (x - MID) + 21) + (2 * (y - MID) + 1) * (2 * (y - MID) + 1) < 23 * 23;
            const unsigned q = k[i].how <= RING ? k_of[k[i].how][v] : k[i].how == FLASH ? (v ? 2 : 0) : (v == 1 || v == 11 || v == 12) && (k[i].f > 2 || !on_ball) ? 2 : 0;
            chr[(k[i].t + p / 64) * 16 + p / 8 % 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[(k[i].t + p / 64) * 16 + 8 + p / 8 % 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    unsigned t = BOLT;
    for (unsigned i = 0; i < sizeof ice / sizeof ice[0]; t += ice[i++].n) {
        uint8_t c[CANVAS][CANVAS] = {{0}};
        memset(s_vram, 0, sizeof s_vram);
        if (!draw_set(0x40, ice[i].f, 0, c)) return NULL;
        for (int p = 0; p < ice[i].n * 64; ++p) {
            int x = ice[i].x + p / 64 % ice[i].w * 8 + p % 8, y = ice[i].y + p / 64 / ice[i].w * 8 + p / 8 % 8;
            if (ice[i].fold && x >= 0) x = -1 - x;
            if (ice[i].fold && y >= 0) y = -1 - y;
            const unsigned q = k_ice[c[MID + y][MID + x]];
            chr[(t + p / 64) * 16 + p / 8 % 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[(t + p / 64) * 16 + 8 + p / 8 % 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    for (unsigned i = 0; i < CLAW; ++i, ++t) {
        static uint8_t c[CANVAS][CANVAS];
        if (!i || claw[i].f != claw[i - 1].f) {
            memset(s_vram, 0, sizeof s_vram); memset(c, 0, sizeof c);
            if (!draw_set(0x64, claw[i].f, 0, c)) return NULL;
        }
        for (int p = 0; p < 64; ++p) {
            const int x = 4 * (claw[i].x + p % 8 + 64) + 2, y = 4 * (claw[i].y + p / 8 + 64) + 2;    /* (64 more: both positive) */
            const unsigned q = k_wave[c[MID + y / 3 - 85][MID + x / 3 - 85]];
            chr[t * 16 + p / 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[t * 16 + 8 + p / 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    /* Wild Coil's, sprite set $5D, frames 0, 2, 4: the left halves */
    static const uint8_t k_coil[16] = {0, 2, 2, 2, 3, 3, 3, 0, 0, 0, 2, 3, 1, 2, 3, 1};
    static const struct { uint8_t f, n; int8_t y; } coil[3] = {{0, 2, -8}, {2, 3, -12}, {4, 4, -16}};
    for (int i = 0; i < 3; t += coil[i++].n) {
        static uint8_t c[CANVAS][CANVAS];
        memset(s_vram, 0, sizeof s_vram); memset(c, 0, sizeof c);
        if (!draw_set(0x5D, coil[i].f, 0, c)) return NULL;
        for (int p = 0; p < coil[i].n * 64; ++p) {
            const unsigned q = k_coil[c[MID + coil[i].y + p / 8][MID - 8 + p % 8]];
            chr[(t + p / 64) * 16 + p / 8 % 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[(t + p / 64) * 16 + 8 + p / 8 % 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    /* Junk Shield's, sprite set $43, colours $5B: the big piece (frame 6), two small ones (3, 5); light, middle, dark by how bright it is */
    static const struct { uint8_t f; int8_t x, y; } junk[JUNK] = {{6, -7, -8}, {6, 1, -8}, {6, -7, 0}, {6, 1, 0}, {3, -3, -3}, {5, -3, -3}};
    uint8_t rgb[16 * 3];
    if (!mm6x7_colours(0x5B, rgb)) return NULL;
    for (int i = 0; i < JUNK; ++i, ++t) {
        static uint8_t c[CANVAS][CANVAS];
        memset(s_vram, 0, sizeof s_vram); memset(c, 0, sizeof c);
        if (!draw_set(0x43, junk[i].f, 0, c)) return NULL;
        for (int p = 0; p < 64; ++p) {
            const unsigned v = c[MID + junk[i].y + p / 8][MID + junk[i].x + p % 8], g = rgb[3 * v + 1], q = !v ? 0 : g > 150 ? 2 : g > 70 ? 3 : 1;
            chr[t * 16 + p / 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[t * 16 + 8 + p / 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    /* Scorch Wheel's, sprite set $3F, colours $57: the first two pictures of a ball of fire (the others are these turned over), light, dark, line */
    if (!mm6x7_colours(0x57, rgb)) return NULL;
    for (int i = 0; i < FIRE; ++i, ++t) {
        static uint8_t c[CANVAS][CANVAS];
        const int x0 = MID - 8 + i % 2 * 8, y0 = MID - 9 + i / 2 % 2 * 8;
        memset(s_vram, 0, sizeof s_vram); memset(c, 0, sizeof c);
        if (!draw_set(0x3F, i / 4, 0, c)) return NULL;
        for (int p = 0; p < 64; ++p) {
            const unsigned v = c[y0 + p / 8][x0 + p % 8], g = rgb[3 * v + 1], q = !v ? 0 : g > 150 ? 2 : g > 40 ? 3 : 1;
            chr[t * 16 + p / 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[t * 16 + 8 + p / 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    /* Danger Wrap's, set $42, colours $5A: a bubble at three quarters (frames 4, 5, 6: corner, bottom, side of its lower right, and its gleam),
     * the mine's left half falling (9), how it grows (0, 1, 2 at two thirds), the mine's left half open (11) and lit (13) */
    static const struct { uint8_t f, how; int8_t x, y; } wrap[WRAP] = {
        {4, 1, 4, 4}, {4, 1, -4, 4}, {4, 1, 4, -4}, {4, 2, -6, -11}, {5, 1, 4, 4}, {5, 1, -4, 4}, {5, 1, 4, -4}, {5, 2, -8, -10},
        {6, 1, 4, 4}, {6, 1, -4, 4}, {6, 1, 4, -4}, {6, 2, -9, -10}, {9, 0, -8, -5}, {9, 0, -8, 3}, {0, 0, -4, -4}, {1, 0, 0, 0}, {2, 3, 0, 0},
        {11, 0, -12, -7}, {11, 0, -4, -7}, {11, 0, -12, 1}, {11, 0, -4, 1}, {13, 0, -12, -7}, {13, 0, -4, -7}, {13, 0, -12, 1}, {13, 0, -4, 1}};
    if (!mm6x7_colours(0x5A, rgb)) return NULL;
    for (int i = 0; i < WRAP; ++i, ++t) {
        static uint8_t c[CANVAS][CANVAS];
        memset(s_vram, 0, sizeof s_vram); memset(c, 0, sizeof c);
        if (!draw_set(0x42, wrap[i].f, 0, c)) return NULL;
        const int a = wrap[i].how == 0 ? 1 : wrap[i].how == 3 ? 3 : 4, b = wrap[i].how == 0 ? 1 : wrap[i].how == 3 ? 2 : 3;
        for (int p = 0; p < 64; ++p) {
            const int x = 2 * (wrap[i].x + p % 8) + 1, y = 2 * (wrap[i].y + p / 8) + 1;
            const int gleam = x * x + y * y <= 18 * 18;
            const unsigned v = c[MID - 64 + (y * a + 128 * b) / (2 * b)][MID - 64 + (x * a + 128 * b) / (2 * b)];
            unsigned q = !v ? 0 : rgb[3 * v + 1] > 150 ? 2 : rgb[3 * v] > 90 ? 3 : 1;
            if ((wrap[i].how == 1 && gleam) || (wrap[i].how == 2 && (!gleam || q != 2))) q = 0;
            chr[t * 16 + p / 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[t * 16 + 8 + p / 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    /* Noise Crush's, set $41: the upper halves of the rings 0, 1, 2, 9 and of the big ones 4, 6, 12 */
    static const uint8_t k_ring[16] = {0, 2, 0, 0, 0, 3, 2, 0, 0, 0, 0, 3, 2, 2};
    for (int i = 0; i < RINGS; ++i, ++t) {
        static const uint8_t f[7] = {0, 1, 2, 9, 4, 6, 12};
        const int big = i > 3 ? (i - 4) / 4 : -1, c0 = (i - 4) & 3;
        const int x0 = big < 0 ? i - 4 : (big ? -6 : -8) + (c0 & 1) * 8, y0 = big < 0 ? -8 : c0 < 2 ? -16 : -8;
        static uint8_t c[CANVAS][CANVAS];
        memset(s_vram, 0, sizeof s_vram); memset(c, 0, sizeof c);
        if (!draw_set(0x41, f[big < 0 ? i : 4 + big], 0, c)) return NULL;
        for (int p = 0; p < 64; ++p) {
            const unsigned q = k_ring[c[MID + y0 + p / 8][MID + x0 + p % 8] & 15];
            chr[t * 16 + p / 8] |= (uint8_t)((q & 1) << (7 - p % 8));
            chr[t * 16 + 8 + p / 8] |= (uint8_t)((q >> 1) << (7 - p % 8));
        }
    }
    done = 1;
    return chr;
}
/* The canvas as the next frame, in the colours pal. Cells with fewer pixels than `least` go: MM6 has 64 sprites in all */
static int cut(int s, uint8_t c[CANVAS][CANVAS], const uint8_t pal[2][3], int least)
{
    int best = 1 << 30, bx = 0, by = 0;
    if (s_nf == MAXF) return 0;
    static int sum[CANVAS + 1][CANVAS + 1];              /* the pixels over and left of a point */
    for (int y = 0; y < CANVAS; ++y) for (int x = 0, row = 0; x < CANVAS; ++x) sum[y + 1][x + 1] = sum[y][x + 1] + (row += c[y][x] != 0);
    for (int o = 0; o < 64; ++o) {                       /* the grid with the fewest cells */
        int n = 0;
        for (int y = o >> 3; y + 8 <= CANVAS; y += 8)
            for (int x = o & 7; x + 8 <= CANVAS; x += 8) {
                n += sum[y + 8][x + 8] - sum[y][x + 8] - sum[y + 8][x] + sum[y][x] >= least;
            }
        if (n < best) { best = n; bx = o & 7; by = o >> 3; }
    }
    Mm2Frame *fr = &s_frame[s_nf++];
    fr->spr = MM6_EN7X_SBASE + s_ns; fr->n = 0; fr->dur = 8;
    for (int y = by; y + 8 <= CANVAS; y += 8)
        for (int x = bx; x + 8 <= CANVAS; x += 8) {
            uint8_t b[2][16] = {{0}};
            long err[2] = {0, 0};
            int any = 0;
            for (int r = 0; r < 2; ++r)
                for (int i = 0; i < 64; ++i) {
                    const uint8_t v = c[y + i / 8][x + i % 8];
                    int k = 0;
                    if (!v) continue;
                    ++any;
                    for (int j = 1; j < 3; ++j) if (s_far[v][pal[r][j]] < s_far[v][pal[r][k]]) k = j;
                    err[r] += s_far[v][pal[r][k]];
                    b[r][i / 8] |= (uint8_t)((k + 1 & 1) << (7 - i % 8)); b[r][8 + i / 8] |= (uint8_t)((k + 1 >> 1) << (7 - i % 8));
                }
            if (any < least) continue;
            const int r = err[1] < err[0];
            unsigned v = 0;
            while (v < s_st[s].nvt[s_last] && memcmp(s_chr[s][s_last] + v * 16, b[r], 16)) ++v;
            if (v == MAXV || s_ns == MAXS) return 0;
            if (v == s_st[s].nvt[s_last]) memcpy(s_chr[s][s_last] + 16 * s_st[s].nvt[s_last]++, b[r], 16);
            Mm2Spr *o = &s_spr[s_ns++];
            o->x = (int8_t)(x - MID); o->y = (int8_t)(y - MID);
            o->chr = (uint8_t)(256 + v); o->attr = (uint8_t)(2 + r | (256 + v) >> 8 << 2);
            fr->n++;
        }
    return 1;
}
static const uint8_t (*colours(int s, int page))[3]
{
    unsigned at = 0;
    for (unsigned i = 0; i < sizeof k_colour / sizeof k_colour[0]; ++i) if (k_colour[i].stage == s && k_colour[i].page <= page) at = i;
    return k_colour[at].pal;
}
/* The polar bear is 71 x 67 px, 71 cells: more than MM6's 64 sprites. Here three quarters of that, 43 cells. Its feet stay 33 px below MID, its
 * middle goes 8 px down (enemies()) */
static void smaller(uint8_t c[CANVAS][CANVAS])
{
    static uint8_t was[CANVAS][CANVAS];
    memcpy(was, c, sizeof was); memset(c, 0, sizeof was);
    for (int y = -96; y < 25; ++y)
        for (int x = -64; x < 64; ++x) {
            const int from = MID + 32 - ((24 - y) * 4 + 2) / 3, at = MID + (x * 4 + 2 + 3 * 96) / 3 - 96;
            if (from >= 0 && from < CANVAS && at >= 0 && at < CANVAS) c[MID + y][MID + x] = was[from][at];
        }
}
/* c at two thirds, row MID + pivot stays */
static void two_thirds(uint8_t c[CANVAS][CANVAS], int pivot)
{
    static uint8_t was[CANVAS][CANVAS];
    memcpy(was, c, sizeof was); memset(c, 0, sizeof was);
    for (int y = 0; y < CANVAS; ++y)
        for (int x = 0; x < CANVAS; ++x) {
            const int from = MID + pivot + ((y - MID - pivot) * 3 + 1 + 2 * 200) / 2 - 200, at = MID + ((x - MID) * 3 + 1 + 2 * 200) / 2 - 200;
            if (from >= 0 && from < CANVAS && at >= 0 && at < CANVAS) c[y][x] = was[from][at];
        }
}
static int draw_parts(int t, const uint8_t part[3], int dx, uint8_t c[CANVAS][CANVAS])
{
    for (int i = 0; i < 3; ++i) {
        if (part[i] == 0xFF) continue;
        if (!draw(t, part[i], c)) return 0;
        if (i || !dx) continue;
        for (int y = 0; y < CANVAS; ++y) { memmove(c[y], c[y] - dx, (size_t)(CANVAS + dx)); memset(c[y] + CANVAS + dx, 0, (size_t)-dx); }   /* (to the left) */
    }
    return 1;
}
static int rex_build(void);
static int springs_build(int s);
static int junk_build(int s);
static int turbo_build(int s);
static int burst_build(int s);
static int shade_build(int s);
static int opening_build(int s);
static int wily71_build(int s);
static void wily71_tick(int k);
static int wily72_build(int s);
static int wily73_build(int s);
static int wily74_build(int s);
static void wily74_tick(int k);
static void mask_draw(int k);
static void wily72_tick(int k);
static int lamp_draw(int i, uint8_t c[CANVAS][CANVAS]);
static int gutsg_draw(int type, int i, uint8_t c[CANVAS][CANVAS]);
static int museum_build(int s);
static int museum_draw(int type, int i, uint8_t c[CANVAS][CANVAS]);
static int grinder_draw(int i, uint8_t c[CANVAS][CANVAS]);
static int kind_of(int type);
static int truck_draw(int i, uint8_t c[CANVAS][CANVAS]);
static void tyre_draw(uint8_t c[CANVAS][CANVAS]);
/* c at three quarters, row MID + pivot stays */
static void three_quarters(uint8_t c[CANVAS][CANVAS], int pivot)
{
    static uint8_t was[CANVAS][CANVAS];
    memcpy(was, c, sizeof was); memset(c, 0, sizeof was);
    for (int y = 0; y < CANVAS; ++y)
        for (int x = 0; x < CANVAS; ++x) {
            const int from = MID + pivot + ((y - MID - pivot) * 4 + 2 + 3 * 200) / 3 - 200, at = MID + ((x - MID) * 4 + 2 + 3 * 200) / 3 - 200;
            if (from >= 0 && from < CANVAS && at >= 0 && at < CANVAS) c[y][x] = was[from][at];
        }
}
/* The zombies and their coffins: three quarters, the ground 16 px below MID */
static int zombie_draw(int t, int i, uint8_t c[CANVAS][CANVAS])
{
    const int z = k_kind[t].type == T_ZOMBIE, up = z ? k_zombie[i].up : k_coffin[i].up;
    if (!draw_parts(t, z ? k_zombie[i].part : k_coffin[i].part, 0, c)) return 0;
    three_quarters(c, -8);
    for (int y = CANVAS - 1; up && y >= 0; --y) {        /* (it goes down by 36 - up px) */
        const int from = y - 36 + up;
        if (from < 0 || y >= MID + 17) memset(c[y], 0, CANVAS); else memcpy(c[y], c[from], CANVAS);
    }
    return 1;
}
/* c at three fifths */
static void three_fifths(uint8_t c[CANVAS][CANVAS])
{
    static uint8_t was[CANVAS][CANVAS];
    memcpy(was, c, sizeof was); memset(c, 0, sizeof was);
    for (int y = 0; y < CANVAS; ++y) for (int x = 0; x < CANVAS; ++x) {
        const int fy = MID + ((y - MID) * 5 + 2 + 3 * 200) / 3 - 200, fx = MID + ((x - MID) * 5 + 2 + 3 * 200) / 3 - 200;
        if (fy >= 0 && fy < CANVAS && fx >= 0 && fx < CANVAS) c[y][x] = was[fy][fx];
    }
}
static void half(uint8_t c[CANVAS][CANVAS])
{
    static uint8_t was[CANVAS][CANVAS];
    memcpy(was, c, sizeof was); memset(c, 0, sizeof was);
    for (int y = -MID / 2; y < MID / 2; ++y) for (int x = -MID / 2; x < MID / 2; ++x) c[MID + y][MID + x] = was[MID + 2 * y][MID + 2 * x];
}
static void superb_draw(int i, uint8_t c[CANVAS][CANVAS]);   /* mm6_wily72.h */
static void ray_draw(int i, uint8_t c[CANVAS][CANVAS]);   /* mm6_mask7.h */
static int make_kind(int s, int t, int page)
{
    static uint8_t c[CANVAS][CANVAS];
    if (s_nk == MAXK || !load_set(t)) return 0;
    Mm2Kind *kd = &s_kind[s_nk];
    memset(kd, 0, sizeof *kd);
    kd->type = k_kind[t].type; kd->game = 7; kd->name = k_kind[t].name; kd->hp = k_kind[t].hp; kd->contact = k_kind[t].contact; kd->buster = 1;
    kd->hit_w = k_kind[t].w; kd->hit_h = k_kind[t].h;
    kd->frame = (uint16_t)(MM6_EN7X_FBASE + s_nf); kd->anim = (uint16_t)(MM6_EN7X_ABASE + 2 * s_nk); kd->nanims = 2;
    const int n = k_kind[t].n;
    for (int i = 0; i < n; ++i) {
        memset(c, 0, sizeof c);
        if (kd->type == T_GRINDER) { if (!grinder_draw(i, c) || !cut(s, c, colours(s, page), 12)) return 0; continue; }
        if (kd->type >= T_CAPSULE && kd->type <= T_MASHHEAD) { if (!museum_draw(kd->type, i, c) || !cut(s, c, colours(s, page), kd->type == T_MASHHEAD ? 4 : 10)) return 0; continue; }
        if (kd->type >= T_GUTSG && kd->type <= T_RUBBLE) { if (!gutsg_draw(kd->type, i, c) || !cut(s, c, colours(s, page), kd->type == T_GUTSG ? 9 : 5)) return 0; continue; }
        if (kd->type == T_LAMP) { if (!lamp_draw(i, c) || !cut(s, c, colours(s, page), 1)) return 0; continue; }
        if (kd->type == T_TRUCK) { if (!truck_draw(i, c) || !cut(s, c, colours(s, page), 8)) return 0; continue; }
        if (kd->type == T_STEGO || kd->type == T_RIDE) {
            const int st = kd->type == T_STEGO;
            if (!draw_parts(t, st ? k_stego[i].part : k_ride[i].part, st ? k_stego[i].dx : k_ride[i].dx, c)) return 0;
            two_thirds(c, st ? 25 : -18);            /* its feet; the other's saddle */
            if (!cut(s, c, colours(s, page), 8)) return 0;
            continue;
        }
        if (kd->type == T_ZOMBIE || kd->type == T_COFFIN) { if (!zombie_draw(t, i, c) || !cut(s, c, colours(s, page), 5)) return 0; continue; }
        if (kd->type < T_CLOUD && kd->type != T_BURST && kd->type != T_SHADE && kd->type != T_BASS && kd->type != T_SUPERB && kd->type != T_WORM && kd->type != T_ROACH && k_kind[t].g[i] != 0xFF && !draw(t, k_kind[t].g[i], c)) return 0;
        if (kd->type == T_BOLT) {                        /* its tip is the object's place; the second half: the pieces' other look */
            for (int j = 0; j <= i % BOLT; ++j) if (!draw_at(t, (i / BOLT + j) % 2 ? 31 : 12, -18 - 16 * j, c)) return 0;
            if (!draw_at(t, 30, -7, c)) return 0;
        } else if (k_kind[t].f[i] >= 100 ? !load_block(0x22) || !draw_set(0x14, k_kind[t].f[i] - 100u, 0, c) || !load_block(k_kind[t].block) : !draw(t, k_kind[t].f[i], c)) return 0;
        if (kd->type == T_FLYER && i < 2 && !draw(t, i ? 7 : 5, c)) return 0;   /* its flame */
        if (kd->type == T_BEAR) smaller(c);
        if (kd->type == T_JUNK) three_quarters(c, 0);
        if (kd->type == T_LINK || kd->type == T_HEAP) two_thirds(c, 0);
        if (kd->type == T_TURBO) three_quarters(c, 0);
        if (kd->type == T_CRAB) three_quarters(c, 28);
        if (kd->type == T_BURST) three_quarters(c, 32);
        if (kd->type == T_SHADE) three_quarters(c, 32);
        if (kd->type == T_STONE || kd->type == T_NOISE || kd->type == T_CRUSH) three_quarters(c, 0);
        if (kd->type == T_MANE || kd->type == T_WRECK) half(c);
        if (kd->type == T_BASS) three_quarters(c, 24);
        if (kd->type == T_SUPERB) superb_draw(i, c);
        if (kd->type == T_PUNCH || kd->type == T_TFIRE || kd->type == T_TURTLE) three_quarters(c, 0);
        if (kd->type == T_MROCKET || kd->type == T_SKULL) three_quarters(c, 0);
        if (kd->type == T_RAY) ray_draw(i, c);
        if (kd->type == T_LITTLE || kd->type == T_HELD) two_thirds(c, 0);
        if (kd->type == T_ORB) three_quarters(c, 0);
        if (kd->type == T_BASSHOT || kd->type == T_BIGSHOT) three_quarters(c, 0);
        if (kd->type == T_BAT) three_quarters(c, -12);
        if (kd->type == T_LANCER) three_quarters(c, -16);
        if (kd->type == T_WOLF) three_quarters(c, -56);
        if (kd->type == T_PUMPKIN) three_fifths(c);
        if (kd->type == T_DANGER || kd->type == T_SOAP) three_quarters(c, 0);
        if (kd->type == T_TOTEM) three_quarters(c, i > 12 ? 8 : 25);
        if (kd->type == T_KEG) three_quarters(c, 9);
        if (kd->type == T_TYRE) tyre_draw(c);
        if (kd->type == T_ROCKET || kd->type == T_FIRE) two_thirds(c, i > 3 && kd->type == T_FIRE ? 8 : 0);
        if (kd->type == T_CLAW && !i) two_thirds(c, 0);  /* (he, the player and both bars leave no more sprites) */
        if (kd->type == T_SOAP) {                        /* (all of it in the warm colours) */
            const uint8_t (*w)[3] = colours(s, page), only[2][3] = {{0x0F, 0x0F, 0x0F}, {w[1][0], w[1][1], w[1][2]}};
            if (!cut(s, c, only, 1)) return 0;
            continue;
        }
        if (!cut(s, c, colours(s, page), kd->type == T_CLOUD || kd->type == T_FREEZE || kd->type == T_BLOCK || kd->type == T_SLASH || kd->type == T_SPRING || kd->type == T_JUNK || kd->type == T_TURBO || kd->type == T_BURST || kd->type == T_CRAB || kd->type == T_SHADE || kd->type == T_PUMPKIN ? 9 : kd->type == T_LANCER || kd->type == T_WOLF || kd->type == T_CROW ? 5 : kd->type == T_TOTEM || kd->type == T_TYRE ? 4 : 1)) return 0;
    }
    kd->frames = (uint8_t)n;
    if (getenv("MM6X_DEBUG")) for (int i = 0; i < n; ++i) fprintf(stderr, " %u", s_frame[s_nf - (unsigned)(n - i)].n);
    Mm2Anim *a = &s_anim[2 * s_nk];
    a[0].id = 0; a[0].first = 0; a[0].n = kd->frames;
    a[1].id = 1; a[1].first = (uint8_t)intro_at(kd->type); a[1].n = (uint8_t)(kd->frames - a[1].first);
    s_st[s].kind[s_st[s].def.nkinds++] = (uint16_t)(MM6_EN7X_KBASE + s_nk++);
    return 1;
}

/* MM6's item for an item of MM7: 1 the large energy, 22 the extra life; 3 the large weapon energy, 39 an E-tank;
 * 5 is a large bolt, money for MM7's shop: weapon energy here */
/* An item's sub-type: low four bits the kind, the high ones MM7's number of it (taken once a game). Small and large life, weapon energy and bolt (the
 * shop's screws; without a shop weapon energy), 1-UP, E-tank, W-tank, S-tank (fills life and all weapons: an M-tank here). */
int mm6_en7x_item(uint8_t type, uint8_t sub)
{
    static const uint8_t k[10] = {0x38, 0x39, 0x49, 0x4A, 0x49, 0x4A, 0x37, 0x1D, 0x1D, 0x1D};
    if (type != T_ITEM || (sub & 15) > 9) return -1;
    return mm6_en7x_tank(sub) >= MM6_TANK_SCREW_S ? 0x1D : k[sub & 15];
}
int mm6_en7x_tank(uint8_t sub)   /* mm6_tanks.c's kind */
{
    static const uint8_t k[10] = {0, 0, 0, 0, MM6_TANK_SCREW_S, MM6_TANK_SCREW_L, 0, 0, 1, 2};
    const int n = (sub & 15) > 9 ? 0 : k[sub & 15];
    return n >= MM6_TANK_SCREW_S && !mm6_shop_loaded() ? 0 : n;
}

/* ---- the stages ----------------------------------------------------------- */
static int kind_of(int type) { int t = 0; while (t < NKIND && k_kind[t].type != type) ++t; return t < NKIND ? t : -1; }
static int need(int s, int type, int page)
{
    const int t = kind_of(type);
    for (int i = 0; i < s_st[s].def.nkinds; ++i) if (s_kind[s_st[s].kind[i] - MM6_EN7X_KBASE].type == type) return 1;
    const unsigned had = s_st[s].nvt[s_last];
    if (t < 0 || !make_kind(s, t, page)) { fprintf(stderr, "[enemies7x] type %d: not decoded (%u tiles, %u sprites, %u frames)\n", type, s_st[s].nvt[s_last], s_ns, s_nf); return 0; }
    if (getenv("MM6X_DEBUG")) fprintf(stderr, "[enemies7x] %s: %u tiles\n", k_kind[t].name, s_st[s].nvt[s_last] - had);
    for (unsigned i = 0; i < sizeof k_child / sizeof k_child[0]; ++i) if (k_child[i][0] == type && !need(s, k_child[i][1], page)) return 0;
    return 1;
}
static int place(int s, int type, int sub, int page, int x, int y)
{
    Mm2Stage *g = &s_st[s].def;
    if (g->nobj == MAXO || (type != T_ITEM && !need(s, type, page))) return 0;
    s_st[s].obj[g->nobj++] = (Mm2Obj){(uint8_t)page, (uint8_t)x, (uint8_t)y, (uint8_t)type, (uint8_t)sub};
    return 1;
}
/* The stage's own list ($C1:D2F5: u8 class, u8 type, u8 sub-type, u16 x, u16 y), as far as the route and the kinds here have it. An enemy just below
 * a room of the route comes up into it: it waits at the bottom. */
static int enemies(int s)
{
    const Mm7Look *l = mm6x7_look(s);
    if (!l) return 0;
    for (uint32_t a = 0x10000u + mm6x7_u16(0x1D2F5u + 2u * l->stage); !(mm6x7_u8(a) & 0x80); a += 7) {
        const int bridge = !mm6x7_u8(a) && mm6x7_u8(a + 1) == 3;
        int type = bridge ? T_BRIDGE : mm6x7_u8(a + 1);
        if (type == T_ROACH && mm6x7_u8(a + 2) & 0x80) type = T_WELDER;
        if (!type) type = T_MET;
        if (type == T_LANCER && !mm6x7_u8(a + 2)) type = T_WOLF;
        if (((type == T_BAT && s != 11) || type == T_ARMOUR || type == T_ZOMBIE || type == T_PUMPKIN || type == T_CROW || type == T_CANDLE || type == T_LANCER || type == T_WOLF) && s != 7) continue;
        int x = mm6x7_u16(a + 3), y = mm6x7_u16(a + 5), p = mm6x9_page_of(MM6X_X9_MM7 + s, x >> 8, y >> 8);
        if ((mm6x7_u8(a) != 3 && !bridge) || (type == T_ITEM ? (mm6x7_u8(a + 2) & 15) > 9 : kind_of(type) < 0)) continue;
        if (p < 0 && (y & 255) < 16 && y >= 256) { p = mm6x9_page_of(MM6X_X9_MM7 + s, x >> 8, (y >> 8) - 1); y = 239; }
        if (p < 0 || (l->stage == 1 && type == T_CRAWLER && p == 2)) continue;   /* (one crawler is inside the rock: MM7 never shows it) */
        y = (y & 255) + (type == T_BEAR ? 8 : 0);
        if (type == T_ITEM && !(y & 15)) y -= 8;             /* on the floor's edge: MM7 puts it on the floor, MM6 hides an item in a wall */
        if (type == T_REX) { p = RX_PAGE; x = 128; y = 120; }   /* it waits where it fights */
        if (!place(s, type, mm6x7_u8(a + 2), p, x & 255, y > 239 ? 239 : y)) return 0;
    }
    return 1;
}
static int build(int s)
{
    static const char *const names[NST] = {"cloud", "freeze", "slash", "spring", "junk", "turbo", "burst", "shade", "opening", "museum", "wily71", "wily72", "wily73", "wily74"};
    const M4Layout *L = mm6x9_layout(MM6X_X9_MM7 + s);
    Mm2Stage *g = &s_st[s].def;
    memset(&s_st[s], 0, sizeof s_st[s]);
    s_last = 0;
    g->name = names[s];
    if (!L) return 0;
    for (int i = 0; i < NLIFT; ++i) if (k_lift[i].stage == s && !place(s, T_LIFT, 0, k_lift[i].page, k_lift[i].x, k_lift[i].y)) return 0;
    for (unsigned i = 0; s == 2 && i < sizeof k_log / sizeof k_log[0]; ++i) if (!place(s, T_LOG, (int)i, k_log[i].page, k_log[i].x, 136)) return 0;
    if (!enemies(s) || (s == 2 && !rex_build()) || (s == 3 && !springs_build(s)) || (s == 4 && !junk_build(s)) || (s == 5 && !turbo_build(s)) || (s == 6 && !burst_build(s)) || (s == 7 && !shade_build(s)) || (s == 8 && !opening_build(s)) || (s == 9 && !museum_build(s)) || (s == 10 && !wily71_build(s)) || (s == 11 && !wily72_build(s)) || (s == 12 && !wily73_build(s)) || (s == 13 && !wily74_build(s))) return 0;
    s_last = 1;
    if (k_master[s] && !need(s, k_master[s], L->pages - 1)) return 0;
    for (unsigned i = 0; i < sizeof k_colour / sizeof k_colour[0]; ++i) {
        if (k_colour[i].stage != s) continue;
        if (g->nrooms) s_st[s].room[g->nrooms - 1].last = (uint8_t)(k_colour[i].page - 1);
        Mm2Room *rm = &s_st[s].room[g->nrooms++];
        rm->first = k_colour[i].page; rm->last = (uint8_t)(L->pages - 1);
        memcpy(rm->pal, k_colour[i].pal, sizeof rm->pal);
    }
    if (getenv("MM6X_DEBUG")) fprintf(stderr, "[enemies7x] %s: %u objects, %u kinds, %u + %u tiles\n", g->name, g->nobj, g->nkinds, s_st[s].nvt[0], s_st[s].nvt[1]);
    return 1;
}
int mm6_en7x_build(void)
{
    int n = 0;
    s_nk = s_nf = s_ns = 0;
    for (unsigned i = 0; i < MAXV; ++i) s_num[i] = (uint16_t)i;
    for (int s = 0; s < NST; ++s) {
        s_st[s].ok = 0;
        if (!mm6_crossover_has_mm7() || !mm6x9_layout(MM6X_X9_MM7 + s)) continue;
        s_st[s].ok = build(s);
        if (s_st[s].ok) ++n; else fprintf(stderr, "[enemies7x] MM7 stage %d: objects not decoded\n", s);
    }
    return n;
}
int mm6_en7x_boss(int k, Mm2Boss *b)
{
    if (!mm6_en7x_ready(k) || !k_master[idx(k)]) return 0;
    const int s = idx(k), t = kind_of(k_master[s]);
    memset(b, 0, sizeof *b);
    b->body = k_master[s]; b->intro = 1; b->pose = (uint8_t)(k_kind[t].n - intro_at(b->body) - 1);
    b->probe_x = 11; b->probe_y = b->body == T_CLOUD ? 37 : b->body == T_SLASH ? 22 : 32; b->iframes = 60;
    memcpy(b->pal, colours(s, 255), sizeof b->pal);
    return 1;
}
/* ---- his stage's intro ------------------------------------------------------ */
int mm6_en7x_name(int s, uint8_t px[16][96])
{
    enum { SET = 0x7F, BLOCK_NAMES = 132, X = -32, Y = -8 };
    static const uint8_t frame[NST] = {0, 14, 6, 12, 2, 10, 8, 4}, k_of[16] = {1, 3, 3, 3, 2, 2, 2};   /* (colours 1-6 from white down, 15 the edge) */
    static uint8_t c[CANVAS][CANVAS];
    memset(c, 0, sizeof c);
    if (s < 0 || s >= NST || !load_block(BLOCK_NAMES) || !draw_set(SET, frame[s], 0, c)) return 0;
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 96; ++x) px[y][x] = k_of[c[MID + Y + y][MID + X + x]];
    return 1;
}
int mm6_en7x_intro(int k, int pose, int8_t oam[64][4], uint8_t chr[64][16], uint8_t pal[2][3])
{
    static const uint8_t k_pose[NST][3] = {{0, 1, 6}, {0, 2, 38}, {0, 2, 20}, {0, 2, 44}, {0, 6, 46}, {0, 2, 44}, {0, 2, 41}, {12, 3, 47}};  /* frames of his kind */
    if (!mm6_en7x_ready(k) || pose < 0 || pose > 2) return 0;
    const int s = idx(k);
    int i = 0;
    while (i < s_st[s].def.nkinds && s_kind[s_st[s].kind[i] - MM6_EN7X_KBASE].type != k_master[s]) ++i;
    if (i == s_st[s].def.nkinds) return 0;
    const Mm2Frame *f = mm6_en7x_frame((unsigned)s_kind[s_st[s].kind[i] - MM6_EN7X_KBASE].frame + k_pose[s][pose]);
    memcpy(pal, colours(s, 255), 6);
    int n = 0;
    for (; f && n < f->n && n < 64; ++n) {
        const Mm2Spr *p = mm6_en7x_spr(f->spr + (unsigned)n);
        const unsigned v = (unsigned)(p->attr >> 2 & 7) << 8 | p->chr;
        oam[n][0] = p->y; oam[n][1] = (int8_t)n; oam[n][2] = (int8_t)(p->attr & 3); oam[n][3] = p->x;
        memcpy(chr[n], s_chr[s][1] + (v - 256) * 16, 16);
    }
    return n;
}
static int last_room(int s) { return mm6_enemies_room() == s_st[s].def.nrooms - 1; }
void mm6_en7x_dma(int k)
{
    if (!mm6_en7x_ready(k)) return;
    const int s = idx(k), l = last_room(s);
    mm6_en9x_send(s_chr[s][l], s_num, s_st[s].nvt[l], NULL);
}
const uint8_t *mm6_en7x_vtile(int k, int attr, int tile)
{
    const unsigned v = (unsigned)(attr >> 2 & 7) << 8 | (unsigned)tile;
    if (!mm6_en7x_ready(k) || v < 256) return NULL;
    const int s = idx(k), l = last_room(s);
    return v - 256 >= s_st[s].nvt[l] ? NULL : s_chr[s][l] + (v - 256) * 16;
}

/* ---- behaviour ------------------------------------------------------------ */
/* Measured frame by frame in the running original. What is ours is said where it is.
 * stage RAM: 0-1 the frames since the stage was entered, modulo CLOCK (every lift's period divides it); 2-3 where the jets of a group turn */
enum { CLOCK = 1440 };
static void rex_draw(int k);
static void junk_shutters(int k);
static void turbo_tick(int k);
static void burst_tick(int k);
static void shade_tick(int k);
static void opening_tick(int k);
static void museum_tick(int k);
static int clock7(void) { const uint8_t *m = en_stage_ram(); return m[0] | m[1] << 8; }
void mm6_en7x_tick(int k)
{
    if (!mm6_en7x_ready(k)) return;
    const int t = (clock7() + 1) % CLOCK;
    en_stage_ram()[0] = (uint8_t)t; en_stage_ram()[1] = (uint8_t)(t >> 8);
    if (idx(k) == 2) rex_draw(k);
    if (idx(k) == 3 || idx(k) == 11) mm6_player7_springs();
    if (idx(k) == 4) junk_shutters(k);
    if (idx(k) == 5) turbo_tick(k);
    if (idx(k) == 7) shade_tick(k);
    if (idx(k) == 8) opening_tick(k);
    if (idx(k) == 9) museum_tick(k);
    if (idx(k) == 10) wily71_tick(k);
    if (idx(k) == 11) wily72_tick(k);
    if (idx(k) == 12) mask_draw(k);
    if (idx(k) == 13) wily74_tick(k);
    if (idx(k) == 6 || idx(k) == 12) burst_tick(k); else mm6_liquid7_tick(0);
}
int mm6_en7x_margin(uint8_t type) { return type == T_LIFT ? 96 : type == T_RAIL ? 216 : type == T_GRINDER || type == T_DRUM || type == T_MANE || type == T_WRECK ? 128 : type == T_REX ? 200 : type == T_TRUCK || type == T_PLOW ? 250 : type == T_VENT || type == T_BEAM || type == T_TOWER || type == T_ROCKET || type == T_RAFT || type == T_SLAB ? 128 : type == T_JET ? 160 : type == T_CUP || type == T_LINK || type == T_SCRAP ? 64 : type == T_CHICK ? 32 : type == T_RIDE ? 128 : type == T_STEGO || type == T_MISSILE || type == T_BEE ? 64 : 0; }

/* sin of n / d of a turn, * 256 (Bhaskara's formula: within 0.2 %, and the same on every machine) */
static int sine(int n, int d)
{
    n %= d;
    const int neg = 2 * n >= d;
    const int32_t a = (neg ? 2 * n - d : 2 * n) * 1800 / d, p = a * (1800 - a) / 100;      /* a: tenths of a degree, 0-1799 */
    const int v = (int)(4 * p * 256 / (40500 - p));
    return neg ? -v : v;
}
static void ai_lift(Obj *o)
{
    const int32_t x0 = o->x, y0 = o->y;
    const int s = idx(o->stage);
    int t = clock7();
    if (!o->phase) {                                     /* which one: by where the list has it */
        for (int i = 0; i < NLIFT; ++i)
            if (k_lift[i].stage == s && px(o->x) == k_lift[i].page * 256 + k_lift[i].x && px(o->y) == k_lift[i].y) o->phase = i + 1;
        if (!o->phase) { o->fate = 2; return; }
    }
    const int i = o->phase - 1, d = k_lift[i].period;
    const int ride = en_rider(o);
    en_hold(o, t / 4 % 4);
    t += k_lift[i].at;
    o->x = (k_lift[i].page * 256 + k_lift[i].x) * 256 + k_lift[i].r * sine(t % d + d / 4, d);
    o->y = k_lift[i].y * 256 + k_lift[i].r * sine(t % d, d);
    o->right = 0;
    en_oneway(o);
    en_carry(o, ride, x0, y0);
}

static int dist_x(const Obj *o) { int x, y; en_player_pos(&x, &y); return x - px(o->x); }
static int dist_y(const Obj *o) { int x, y; en_player_pos(&x, &y); return y - px(o->y); }
static int fire(const Obj *o, uint8_t type, int dx, int dy, int vx, int vy)
{
    const int s = en_spawn(o->stage, type, px(o->x) + (o->right ? -dx : dx), px(o->y) + dy, o->right);
    if (s >= 0) en_set_speed(s, o->right ? -vx : vx, vy);
    return s;
}
/* what flies on and hurts: no shot stops it */
static void ai_shot(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer / 3 % o->kd->frames);
    o->timer = (o->timer + 1) & 255;
    en_move_free(o);
}
static void ai_bomb(Obj *o)
{
    ai_shot(o);
    en_gravity4(o);
    if (en_solid(en_tile(o->stage, px(o->x), px(o->y) + 6))) { SOUND(0x35); o->fate = 5; }
}

/* Four in a row, 32 px apart, 2 px a frame. The first turns when it is 32 px from the player, dives until it is at his height and flies on; the
 * others turn at the same place. */
static void ai_jet(Obj *o)
{
    uint8_t *m = en_stage_ram();
    if (!o->phase) {
        o->phase = 1; o->right = 0;
        if (!o->aux) {
            m[2] = m[3] = 0;
            for (int i = 1; i < 4; ++i) { const int s = en_spawn(o->stage, T_JET, px(o->x) + 32 * i, px(o->y), 0); if (s >= 0) W(O_AUX + s, i); }
        }
    }
    if (en_take_hits(o) == 2) return;
    const int turn = m[2] | m[3] << 8;
    ++o->timer;
    if (o->phase == 1 && (turn ? px(o->x) <= turn : dist_x(o) >= -32 && dist_x(o) < 64)) {
        if (!turn) { m[2] = (uint8_t)px(o->x); m[3] = (uint8_t)(px(o->x) >> 8); }
        o->phase = 2; o->timer = 0;
    }
    if (o->phase == 2 && dist_y(o) <= 8) o->phase = 3;
    if (o->phase == 2) { o->vx = 0xE4; o->vy = 0x1C9; en_hold(o, o->timer < 4 ? 3 : o->timer < 8 ? 4 : o->timer < 12 ? 5 : 6); }
    else { o->vx = -0x200; o->vy = 0; en_hold(o, o->timer / 2 % 3); }
    if (o->timer > 239) o->timer = 200;
    en_move_free(o);
}
/* It waits below the screen until the player is within 64 px, comes up 3 px a frame to his height, then sinks swinging to and fro. */
static void ai_top(Obj *o)
{
    o->timer = (o->timer + 1) & 255;
    en_hold(o, o->timer / 4 % 8);
    if (!o->phase) { o->phase = 1; o->y = 239 << 8; o->right = 0; }
    if (o->phase == 1) {
        o->hidden = 1; o->cls = 0;
        if (dist_x(o) < -62 || dist_x(o) > 62) return;
        o->phase = 2; o->hidden = 0; o->cls = (uint8_t)(0x10 | o->kd->contact);
    }
    if (en_take_hits(o) == 2) return;
    if (o->phase == 2) {
        o->vx = 0; o->vy = -0x300;
        if (dist_y(o) >= 0 || px(o->y) < 24) { o->phase = 3; o->aux = 1; o->vy = 0x140; }
    } else {
        o->vx += o->aux ? 0x40 : -0x40;
        if (o->vx >= 0x300 || o->vx <= -0x300) o->aux ^= 1;
    }
    en_move_free(o);
}
/* Steps of 36 px, swinging one foot over the other; back again where there is no more floor. aux: 0 to the left. */
static void ai_feet(Obj *o)
{
    static const uint8_t step[10] = {1, 2, 4, 6, 5, 5, 6, 4, 2, 1};
    if (en_take_hits(o) == 2) return;
    o->right = 0;
    if (!o->phase) { o->phase = 2; o->timer = 0; }
    if (o->phase == 2) {                                 /* on both feet */
        static const uint8_t blink[5] = {2, 1, 0, 1, 2};
        en_hold(o, blink[o->timer / 2 % 5]);
        if (++o->timer < 10) return;
        o->timer = 0;
        for (int i = 0; i < 2; ++i, o->aux ^= 1) {
            const int x = px(o->x) + (o->aux ? 36 + 24 : -36 - 24), y = px(o->y);
            if (en_solid(en_tile(o->stage, x, y + 20)) && !en_solid(en_tile(o->stage, x, y + 8))) { o->phase = 1; break; }
        }
        return;
    }
    const int k = o->timer / 2;
    en_hold(o, k == 9 ? 2 : o->aux ? 11 - k : 3 + k);
    if (!(o->timer & 1)) o->x += (o->aux ? 1 : -1) * step[k] * 256;
    if (++o->timer == 20) { o->phase = 2; o->timer = 0; }
}
/* Nothing hurts it. In MM7 a hit turns it over and the weather with it; here it only hangs in the air (upside down where it rains in MM7). */
static void ai_rain(Obj *o)
{
    static const uint8_t look[12] = {2, 3, 3, 2, 1, 0, 4, 5, 5, 4, 0, 1};
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); o->right = 0; }
    en_shield(o); en_take_hits(o);
    o->timer = (o->timer + 1) % 195;
    o->y = (o->aux - 6) * 256 + 16 * sine(o->timer % 65, 65);
    en_hold(o, look[o->timer * 12 / 195] + (px(o->x) >> 8 > 6 ? 6 : 0));
}
/* Up and down 20 px. Every 96 frames it fires three shots; when the player is right below or above it drops two bombs instead.
 * vx: frames to the next attack, vy: frames of the attack */
static void ai_cannon(Obj *o)
{
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); o->timer = 86; o->vx = 92; }
    if (en_take_hits(o) == 2) return;
    const int prop = R(0xF3) / 2 % 3;
    int body = 0;
    if (o->phase == 1) {
        en_face_player(o);
        o->timer = (o->timer + 1) % 172;
        o->y = o->aux * 256 + 20 * sine(o->timer, 172);
        body = o->vx > 60 && o->vx < 72;
        if (--o->vx <= 0) { const int d = dist_x(o); o->phase = d > -24 && d < 24 ? 3 : 2; o->vy = 0; }
    } else if (o->phase == 2) {
        const int k = o->vy % 18;
        if (k == 4) { SOUND(0x25); fire(o, T_SHOT, -20, 0, -0x200, 0); }
        body = k > 3 && k < 13 ? 2 : 0;
        if (++o->vy == 54) { o->phase = 1; o->vx = 96; }
    } else {
        if (o->vy == 31 || o->vy == 52) fire(o, T_BOMB, o->vy == 31 ? 10 : -10, 12, 0, 0);
        body = o->vy > 8 && o->vy < 60 ? 3 : 0;
        if (++o->vy == 72) { o->phase = 1; o->vx = 32; }
    }
    en_hold(o, body * 3 + prop);
}
/* Left at 2 px a frame; above the player it lets its egg go. */
static void ai_bird(Obj *o)
{
    if (en_take_hits(o) == 2) return;
    o->right = 0; o->vx = -0x200; o->vy = 0;
    o->timer = (o->timer + 1) & 255;
    if (!o->phase) {
        en_hold(o, o->timer / 3 % 3);
        if (dist_x(o) >= 0) { o->phase = 1; o->timer = 0; fire(o, T_EGG, 0, 23, 0, 0); }
    } else { en_hold(o, o->timer < 4 && o->phase == 1 ? 3 : 4 + o->timer / 4 % 3); if (o->timer > 8) o->phase = 2; }
    en_move_free(o);
}
/* It falls for 18 frames and breaks. MM7 has eight chicks in it, all in one go; MM6 has not the objects and sprites for them: five here. */
static void ai_egg(Obj *o)
{
    if (en_take_hits(o) == 2) return;
    en_hold(o, 0);
    en_gravity4(o); en_move_free(o);
    if (++o->timer < 18) return;
    for (int i = 0; i < 5; ++i) { const int s = en_spawn(o->stage, T_CHICK, px(o->x), px(o->y), 0); if (s >= 0) W(O_AUX + s, i); }
    o->fate = 5;
}
static void ai_chick(Obj *o)
{
    static const int8_t way[5][2] = {{0, 0}, {-1, -1}, {-1, 1}, {1, 1}, {1, -1}};
    if (en_take_hits(o) == 2) return;
    en_hold(o, o->timer / 3 % 3);
    if (o->phase) { en_move_free(o); o->timer = (o->timer + 1) & 255; return; }
    if (++o->timer < 10) return;
    if (o->timer < 40) { o->x += way[o->aux % 5][0] * 256; o->y += way[o->aux % 5][1] * 256; }
    if (o->timer < 88) return;
    const int dx = dist_x(o), dy = dist_y(o);
    int n = 1;
    while (n * n < dx * dx + dy * dy) ++n;
    o->vx = dx * 0x200 / n; o->vy = dy * 0x200 / n; o->right = dx > 0; o->phase = 1;
}
/* To the player in waves of 32 px, 1 px a frame; it turns when it is well past him. vy: where in its wave it is */
static void ai_helmet(Obj *o)
{
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); en_face_player(o); }
    if (en_take_hits(o) == 2) return;
    o->timer = (o->timer + 1) & 255;
    en_hold(o, o->timer / 3 % 4);
    if (dist_x(o) > 64) o->right = 1;
    if (dist_x(o) < -64) o->right = 0;
    o->vy = (o->vy + 1) % 264;
    o->x += o->right ? 0x100 : -0x100;
    o->y = o->aux * 256 - 32 * sine(o->vy, 264);
}
/* Behind his shield shots bounce off. He shoots, or jumps when the player is close; both leave him open. */
static void ai_soldier(Obj *o)
{
    const uint8_t hurts = o->kd->contact;
    if (!o->phase) { o->phase = 1; o->aux = px(o->y); en_face_player(o); }
    ++o->timer;
    o->cls = (uint8_t)(0x30 | hurts);
    switch (o->phase) {
    case 1:
        en_hold(o, 0);
        if (o->timer < 32) break;
        en_face_player(o); o->timer = 0;
        o->phase = dist_x(o) > -56 && dist_x(o) < 56 ? 3 : 2;
        break;
    case 2:
        en_hold(o, o->timer < 17 ? 1 : o->timer < 35 ? 0 : o->timer < 38 ? 2 : o->timer < 46 ? 4 : 3);
        if (o->timer >= 35) o->cls = (uint8_t)(0x10 | hurts);
        if (o->timer == 39) { SOUND(0x25); fire(o, T_BLAST, -26, 3, -0x400, 0); }
        if (o->timer == 100) { o->phase = 1; o->timer = 0; }
        break;
    case 3:
        en_hold(o, o->timer < 4 ? 5 : 6); o->cls = (uint8_t)(0x10 | hurts);
        if (o->timer == 10) { o->phase = 4; o->vx = 0; o->vy = -0x49A; }
        break;
    case 4:
        en_hold(o, o->vy < 0 ? 7 : 8); o->cls = (uint8_t)(0x10 | hurts);
        o->y += o->vy; o->vy += 0x3B;
        if (o->y >= o->aux * 256) { o->y = o->aux * 256; o->phase = 5; o->timer = 0; }
        break;
    default:
        en_hold(o, 6); o->cls = (uint8_t)(0x10 | hurts);
        if (o->timer == 10) { o->phase = 1; o->timer = 0; }
    }
    en_take_hits(o);
}
/* To and fro on its floor, 32 frames of rest at each end. (In MM7 its upper half flies off when it is hit.) */
static void ai_walker(Obj *o)
{
    if (!o->phase) { o->phase = 1; o->y -= 8 << 8; o->right = 0; }
    if (en_take_hits(o) == 2) return;
    if (o->phase == 2) { if (++o->timer < 32) return; o->phase = 1; o->timer = 0; o->right ^= 1; }
    const int x = px(o->x) + (o->right ? 17 : -17), y = px(o->y);
    if (!en_solid(en_tile(o->stage, x, y + 28)) || en_solid(en_tile(o->stage, x, y + 12))) { o->phase = 2; o->timer = 0; return; }
    en_hold(o, o->timer / 3 % 3);
    o->timer = (o->timer + 1) % 9;
    o->x += o->right ? 0x100 : -0x100;
}
/* It draws the player in for 131 frames, 1 px a frame, turns its fan over (92 frames) and blows him away for as long. vy: the clock, aux: 1 blows.
 * How far it reaches is ours: 128 px to its front. */
static void ai_fan(Obj *o)
{
    static const uint8_t turn[23] = {0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 3, 3, 4, 4, 5, 5, 2, 2, 2, 1, 1, 0};
    o->right = 0;
    if (en_take_hits(o) == 2) return;
    if (o->vy < 131) {
        const int dx = dist_x(o), dy = dist_y(o);
        en_hold(o, 6 + (o->vy >> 1 & 1));
        if (dx > -128 && dx < -20 && dy > -40 && dy < 40) en_push_player(o->stage, o->aux ? -0x100 : 0x100);
    } else en_hold(o, turn[(o->vy - 131) / 4]);
    if (++o->vy == 223) { o->vy = 0; o->aux ^= 1; }
}
/* Cloud Man, as MM7 has him, 28 energy. He hovers 37 px above his feet's floor.
 *   Storm: he waits 48 frames, a bolt comes down on him (19), it charges him (42), he raises his arms (11) and strikes: two balls run off to
 *   each side, the second pair 9 frames after the first (20); 64 frames of rest. Three times in a row.
 *   Flight: up 20 px, over the player and back 2 px a frame, then to him, slower, and down on him.
 *   Strike: up 92 px, a bolt charges him there, he points and sends it down below him, and comes down.
 * In MM7 the storm pushes nobody, but darkens the picture: not here. MM7 has pits at the room's sides, here there is floor.
 * phase: what he does, timer: its frames, aux: which attack is next (low three bits), the way he flies (bit 3), the passes (from bit 4) */
enum { B_WAIT, B_IDLE, B_CALL, B_CHARGE, B_ARMS, B_STRIKE, B_REST, B_UP, B_FLY, B_BRAKE, B_DOWN,
       B_RISE, B_HOVER, B_CALL2, B_CHARGE2, B_AIM, B_SHOOT, B_LAND };
static void ai_cloud(Obj *o)
{
    enum { HOME = 192 - 37, HIGH = HOME - 92, FAST = 0x220, SLOW = 0x130 };
    static const uint8_t spark[14] = {3, 4, 4, 5, 5, 4, 4, 3, 4, 4, 5, 5, 4, 4}, sway[4] = {0, 1, 2, 1};
    if (en_boss_hits(o) == 2) return;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    const int t = o->timer, dx = dist_x(o), x = px(o->x) & 255;
    int f = sway[t / 8 % 4], next = -1;
    switch (o->phase) {
    case B_WAIT:
        en_face_player(o);
        if (t == 31) next = (o->aux & 7) < 3 ? B_IDLE : (o->aux & 7) == 3 ? B_UP : B_RISE;
        break;
    case B_IDLE: if (t == 47) next = B_CALL; break;
    case B_CALL:
    case B_CALL2:                                        /* the bolt goes as far as his top */
        if (!t) { const int s = fire(o, T_BOLT, 0, 0, 0, 0); if (s >= 0) { W(O_Y + s, 8); W(O_AUX + s, px(o->y) - 28); W(O_PHASE + s, 1); } }
        if (t == (o->phase == B_CALL ? 18 : 8)) next = o->phase + 1;
        break;
    case B_CHARGE:
    case B_CHARGE2:
        if (!t) SOUND(0x35);
        f = spark[t / 3 % 14];
        if (t == 41) next = o->phase + 1;
        break;
    case B_ARMS: f = t < 7 ? sway[t / 2 % 4] : 7; if (t == 10) next = B_STRIKE; break;
    case B_STRIKE:
        f = 8;
        if (!t || t == 9) {
            SOUND(0x25);
            for (int r = 0; r < 2; ++r) { const int s = en_spawn(o->stage, T_BALL, px(o->x), px(o->y) + 31, r); if (s >= 0) en_set_speed(s, r ? 0x200 : -0x200, 0); }
        }
        if (t == 19) next = B_REST;
        break;
    case B_REST: if (t == 63) { ++o->aux; next = (o->aux & 7) < 3 ? B_IDLE : B_WAIT; } break;
    case B_UP:
        o->y -= 0x100;
        if (t == 19) { o->aux = (uint8_t)((o->aux & 7) | (dx > 0 ? 8 : 0)); o->right = dx > 0; next = B_FLY; }
        break;
    case B_FLY: {
        const int way = o->aux & 8 ? 1 : -1, pass = o->aux >> 4, top = pass < 2 ? FAST : SLOW;
        o->vx += way * 0x20;
        if (o->vx * way > top) o->vx = way * top;
        o->x += o->vx;
        if (dx * way <= (pass < 2 ? -72 : 12) || (way > 0 ? x >= 206 : x < 58)) next = B_BRAKE;
        break;
    }
    case B_BRAKE:
        o->vx -= o->vx / 8;
        if (x > 40 && x < 216) o->x += o->vx;
        if (t == 15) {
            o->vx = 0; o->right = dx > 0;
            if (o->aux >> 4 == 2) next = B_DOWN;
            else { o->aux = (uint8_t)((o->aux & 7) + (o->aux >> 4 << 4) + 16 + (dx > 0 ? 8 : 0)); next = B_FLY; }
        }
        break;
    case B_DOWN: o->y += 0x100; if (t == 19) { o->aux = 4; next = B_WAIT; } break;
    case B_RISE:
        o->vy = -0x100 - 0x20 * t;
        o->y += o->vy;
        if (px(o->y) <= HIGH) { o->y = HIGH * 256; next = B_HOVER; }
        break;
    case B_HOVER: if (t == 47) next = B_CALL2; break;
    case B_AIM: f = t < 7 ? sway[t / 2 % 4] : 6; if (t == 7) next = B_SHOOT; break;
    case B_SHOOT:
        f = 6;
        if (!t) { SOUND(0x25); const int s = fire(o, T_BOLT, 0, 32, 0, 0); if (s >= 0) { W(O_AUX + s, px(o->y) + 32); W(O_PHASE + s, 2); } }
        if (t == 15) next = B_LAND;
        break;
    case B_LAND:
        o->y += 0x200;
        if (px(o->y) >= HOME) { o->y = HOME * 256; o->aux = 0; next = B_WAIT; }
        break;
    }
    en_hold(o, f);
    if (next < 0) o->timer = t + 1; else { o->phase = next; o->timer = 0; }
}
/* Its tip falls 11 px a frame, then the rest of it follows into what it met. phase 1: from the top of the screen down to y = aux (Cloud Man);
 * 2: out of his cloud at y = aux down to the floor; 3: it has met it. vx: frames since */
static void ai_bolt(Obj *o)
{
    enum { V = 11, FLOOR = 192 };
    const int from = o->phase == 2 ? o->aux : 0;
    int len;
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    o->timer = (o->timer + 1) & 255;
    if (o->phase < 3) {
        const int to = o->phase == 1 ? o->aux : FLOOR;
        o->y += V << 8;
        len = px(o->y) - from;
        if (px(o->y) >= to) { len = to - from; o->y = to << 8; o->phase = 3; o->vy = len > 16 * BOLT + 10 ? 16 * BOLT + 10 : len; }
    } else { o->vy -= V; len = o->vy; }
    int n = (len - 10) / 16;
    if (n > BOLT) n = BOLT;
    if (o->phase == 3 && n < 1) { o->fate = 2; return; }
    if (n < 1) { o->hidden = 1; n = 1; }
    en_hold(o, n - 1 + (o->timer / 2 & 1 ? BOLT : 0));
}
/* 2 px a frame at first, faster by 36 / 256 each frame, along the floor to the wall */
static void ai_ball(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, o->timer / 2 % 4);
    o->timer = (o->timer + 1) & 7;
    o->vx += o->vx > 0 ? 36 : -36;
    en_move_free(o);
    if (en_solid(en_tile(o->stage, px(o->x) + (o->vx > 0 ? 10 : -10), px(o->y)))) o->fate = 5;
}
/* ---- Freeze Man's stage ---- */
/* To and fro on its floor 0.77 px a frame, 25 frames of rest at each end; when the player is at its height it dashes, 2.5 px. */
/* What MM7's stage controllers place, not its list: the barrels of the shaft with a crawler on each, the magnets under the ceiling (without power, as
 * they are when he comes), and the lift room's Mets, which one object here lets in. */
static const struct { uint8_t type, sub, page, x, y; } k_junk[] = {
    {T_METS, 0, 5, 128, 8}, {T_BARREL, 0, 10, 156, 87}, {T_CRAWLER, 0, 10, 156, 54}, {T_BARREL, 0, 11, 100, 118}, {T_CRAWLER, 0, 11, 100, 85},
    {T_BARREL, 0, 12, 156, 184}, {T_CRAWLER, 0, 12, 156, 151}, {T_MAGNET, 0, 16, 72, 57}, {T_MAGNET, 0, 16, 232, 57}, {T_MAGNET, 0, 17, 152, 57},
    {T_CUP, 0, 20, 64, 219}, {T_CUP, 0, 21, 32, 107}, {T_CUP, 0, 21, 224, 139},
};
static int on_barrel(const Obj *o)                       /* the crawlers of the shaft: 1 + the row of the barrel */
{
    for (unsigned i = 0; i < sizeof k_junk / sizeof k_junk[0]; ++i)
        if (k_junk[i].type == T_BARREL && px(o->x) / 256 == k_junk[i].page && px(o->y) == k_junk[i].y - 33) return (int)i + 1;
    return 0;
}
static void ai_crawler(Obj *o)
{
    static const uint8_t rest[5] = {0, 4, 5, 6, 0};
    if (en_take_hits(o) == 2) return;
    const int dy = dist_y(o), dash = dy > -14 && dy < 14;
    if (!o->phase) { o->phase = 1; o->right = 0; o->aux = on_barrel(o); }
    if (o->phase == 2) {
        en_hold(o, dash ? 0 : rest[o->timer / 5]);
        if (++o->timer < (dash ? 3 : 25)) return;
        o->phase = 1; o->timer = 0; o->right ^= 1;
        return;
    }
    const int x = px(o->x) + (o->right ? 13 : -13), y = px(o->y);
    if (o->aux ? (o->right ? (px(o->x) & 255) >= k_junk[o->aux - 1].x + 17 : (px(o->x) & 255) <= k_junk[o->aux - 1].x - 17) : !en_solid(en_tile(o->stage, x, y + 12)) || en_solid(en_tile(o->stage, x, y))) { o->phase = 2; o->timer = 0; return; }
    en_hold(o, 3 - o->timer / 2 % 3);
    o->timer = (o->timer + 1) % 6;
    o->x += (o->right ? 1 : -1) * (dash ? 0x280 : 0xC5);
}
/* It hangs still until the player is near (how near is ours), then turns twice, waits, and shoots to its left below and, 46 frames later, its right. */
static void ai_spinner(Obj *o)
{
    static const uint8_t turn[5] = {4, 5, 0, 4, 5};
    if (en_take_hits(o) == 2) return;
    const int dx = dist_x(o), t = o->timer;
    if (!o->phase) { en_hold(o, 2); if (dx > -112 && dx < 112) { o->phase = 1; o->timer = 0; } return; }
    int f = 0;
    if (t < 25) f = turn[t / 5];
    else if (t >= 73 && t < 87) f = t < 76 ? 6 : t < 81 ? 8 : 9;
    else if (t >= 119 && t < 133) f = t < 122 ? 7 : t < 127 ? 10 : 11;
    en_hold(o, f);
    if (t == 76 || t == 122) { SOUND(0x25); const int s = fire(o, T_SPARK, t == 76 ? -16 : 16, 3, t == 76 ? -0x16A : 0x16A, 0x16A); (void)s; }
    if (++o->timer < 145) return;
    o->timer = 0;
    if (dx < -112 || dx > 112) o->phase = 0;
}
/* Along the ceiling to the left, 16 px in 99 frames; when the player is within 64 px it stays and drops an icicle instead. It has one ready at all
 * times. phase 1: it walks, 2: it lets go. aux: 1 it needs a new one */
static void ai_hanger(Obj *o)
{
    /* frames of k_kind[] and how long each */
    static const uint8_t walk[14][2] = {{3, 6}, {0, 4}, {4, 4}, {5, 4}, {6, 3}, {7, 5}, {6, 5}, {7, 7}, {6, 3}, {8, 4}, {9, 4}, {10, 4}, {11, 4}, {10, 42}};
    static const uint8_t drop[17][2] = {{1, 2}, {2, 4}, {1, 2}, {0, 6}, {2, 2}, {0, 21}, {12, 4}, {13, 4}, {14, 4}, {15, 35}, {16, 2}, {17, 4}, {16, 2}, {15, 6}, {17, 2},
                                        {15, 40}, {14, 34}};
    if (!o->phase) { o->phase = 1; o->aux = 1; o->right = 0; }
    if (en_take_hits(o) == 2) return;
    if (o->aux) { const int s = fire(o, T_ICICLE, 0, 15, 0, 0); if (s >= 0) { W(O_AUX + s, o->slot); W(O_PHASE + s, 0); o->aux = 0; } }
    const int dx = dist_x(o);
    if (!o->timer) o->phase = dx > -64 && dx < 64 ? 2 : 1;
    int t = o->timer, i = 0;
    const uint8_t (*k)[2] = o->phase == 1 ? walk : drop;
    while (t >= k[i][1]) t -= k[i++][1];
    en_hold(o, k[i][0]);
    if (o->phase == 1 && !t) o->x -= i == 2 || i == 4 || i == 9 || i == 11 ? 0x200 : i == 3 || i == 10 ? 0x400 : 0;
    if (++o->timer == (o->phase == 1 ? 99 : 174)) { if (o->phase == 2) o->aux = 1; o->timer = 0; }
}
/* phase 0: it hangs below its hanger (slot aux), 1: it falls and breaks on the player, 2: it stands in the floor or between the spikes for 160
 * frames, a step to stand on */
static void ai_icicle(Obj *o)
{
    const int up = o->aux;
    en_hold(o, 0);
    if (!o->phase) {
        o->cls = 0;
        if (up < FIRST_SLOT || en_slot_kind(up) != T_HANGER) { o->phase = 1; o->vy = 0; }
        else if (R(O_PHASE + up) == 2 && R(O_TIMER + up) >= 45 && R(O_TIMER + up) < 60) { o->phase = 1; o->vy = 0; }
        else { o->x = en_get_x(up); o->y = en_get_y(up) + (15 << 8); return; }
    }
    if (o->phase == 1) {
        const int dx = dist_x(o), dy = dist_y(o);
        o->cls = (uint8_t)(0xD0 | o->kd->contact);
        if (o->timer) { SOUND(0x35); o->fate = 5; return; }
        o->timer = dx > -12 && dx < 12 && dy > -4 && dy < 22;
        en_gravity4(o); en_move_free(o);
        const int t = en_tile(o->stage, px(o->x), px(o->y) + 4);
        if (en_solid(t) || t == 15) { o->phase = 2; o->timer = 0; o->vy = 0; o->y = ((px(o->y) + 4 & ~15) - 4) * 256; }
        return;
    }
    en_oneway(o);
    if (o->timer >= 160) en_hold(o, 1 + o->timer / 2 % 3);
    if (++o->timer == 184) o->fate = 2;
}
/* It breathes a snowflake and strikes it to the left. It does not walk. In MM7 it has 64 energy: half of that here. */
static void ai_bear(Obj *o)
{
    static const uint8_t swing[6][2] = {{5, 5}, {6, 7}, {5, 5}, {7, 3}, {9, 2}, {8, 10}};
    o->right = 0;
    if (en_take_hits(o) == 2) return;
    int t = o->timer, f = 0;
    if (t < 55) f = t < 32 ? 1 : t < 48 ? 2 : 0;
    else if (t < 87) f = t % 6 < 2 ? 3 : 4;
    else if (t < 127) { t -= 87; for (int i = 0; i < 6; ++i) { if (t < swing[i][1]) { f = swing[i][0]; break; } t -= swing[i][1]; f = 9; } }
    en_hold(o, f);
    if (o->timer == 55) fire(o, T_FLAKE, -39, -4, 0, 0);
    if (o->timer == 109) SOUND(0x25);
    if (++o->timer == 169) o->timer = 0;
}
static void ai_flake(Obj *o)
{
    const int t = o->timer;
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    en_hold(o, t < 6 ? 0 : t < 12 ? 1 : t < 18 ? 2 : 3);
    if (t < 55) ++o->timer;
    if (t < 20) return;
    if (t >= 54) { o->vx -= 0xCD; if (o->vx < -0x400) o->vx = -0x400; }
    en_gravity4(o);
    if (en_solid(en_tile(o->stage, px(o->x) - 9, px(o->y)))) { SOUND(0x35); o->fate = 5; return; }
    en_move_terrain(o, 0, 11);
}
/* To and fro about its place, its shield in front: it stands 36 frames and turns, flies faster, 2.5 px a frame at most, and slower again. The sub-type
 * says how long. aux: the clock */
static void ai_flyer(Obj *o)
{
    const int n = o->phase == 2 ? 135 : 111;
    if (!o->phase) {
        o->phase = 1; o->right = 0;
        for (unsigned i = 0; i < s_st[idx(o->stage)].def.nobj; ++i) {
            const Mm2Obj *l = &s_st[idx(o->stage)].obj[i];
            if (l->type == T_FLYER && l->secondary && l->screen * 256 + l->x == px(o->x)) o->phase = 2;
        }
        o->aux = o->phase == 2 ? 85 : 73;
    }
    o->cls = (uint8_t)(0x30 | o->kd->contact);
    if (en_take_hits(o) == 2) return;
    const int t = o->aux, end = n - 1 - t;
    if (t == 10) o->right ^= 1;
    en_hold(o, t < 7 || (t >= 14 && t < 21) ? 2 : t < 14 ? 3 : t >> 1 & 1);
    const int from = t - 36 < end ? t - 36 : end, v = from < 0 ? 0 : from < 11 ? 0x19A : from < 20 ? 0x200 : 0x280;
    o->x += o->right ? v : -v;
    if (++o->aux == n) o->aux = 0;
}
/* Down the slope of ledges, 2.5 px a frame, and three bombs go overboard. */
static void ai_sled(Obj *o)
{
    static const int8_t feet[3] = {-20, 0, 20};
    if (en_take_hits(o) == 2) return;
    const int t = o->timer;
    o->right = 0; o->vx = -0x280;
    en_hold(o, t < 4 ? 0 : t < 10 ? 1 : t < 20 ? 2 : t < 26 ? 3 : t < 36 ? 4 : t < 42 ? 5 : 6);
    if (t == 10 || t == 26 || t == 42) { const int s = en_spawn(o->stage, T_ROLLER, px(o->x) + 4, px(o->y) - 10, 0); if (s >= 0) en_set_speed(s, 0x133, -0x700); }
    if (t < 60) ++o->timer;
    if (en_solid(en_tile(o->stage, px(o->x) - 32, px(o->y)))) { o->fate = 1; return; }
    o->x += o->vx;
    en_fall4(o, 15, -10, feet, 3);
}
static void ai_roller(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    const int t = o->timer;
    en_hold(o, t < 175 ? t / 3 % 9 : 9 + (t / 3 & 1));
    if (++o->timer == 190) { SOUND(0x35); o->fate = 5; return; }
    if (en_solid(en_tile(o->stage, px(o->x) + (o->vx > 0 ? 8 : -8), px(o->y)))) o->vx = -o->vx;
    const int down = o->vy > 0x100;
    en_gravity4(o);
    if (o->vy > 0x500) o->vy = 0x500;
    if (en_move_terrain(o, 0, 7)) o->vy = down ? -0x300 : 0;
}
/* Thin ice, four cells wide: when the player has stood on it for 30 frames it starts to crumble, and 93 frames after his first step it is gone.
 * It comes back with the object. The cells are the stage's (build_stage7), M7_SW_BRIDGE. */
static void bridge(const Obj *o, int gone)
{
    const int x0 = px(o->x) - 32 & ~15;
    for (int i = 0; i < 4; ++i) {
        int on = 0;
        const int c = mm6_crossover_cell_at(o->stage, x0 + 16 * i, px(o->y), M7_SW_BRIDGE, &on);
        if (c >= 0 && on != gone) { if (gone) mm6_crossover_switch(o->stage, c); else mm6_crossover_unswitch(o->stage, c); }
    }
}
static void ai_bridge(Obj *o)
{
    o->cls = 0; o->hidden = 1;
    en_hold(o, 0);
    if (!o->phase) { bridge(o, 0); o->phase = 1; }
    int x, y;
    const int x0 = px(o->x) - 32 & ~15, top = px(o->y) & ~15;
    en_player_pos(&x, &y);
    if (o->phase == 1) {
        if (x < x0 - 6 || x > x0 + 70 || y + PLAYER_FEET < top - 1 || y + PLAYER_FEET > top + 1 || R(0x94) == 7) return;
        o->phase = 2; o->timer = 0;
    }
    if (o->phase == 3) return;
    const int t = ++o->timer;
    if (t >= 30 && t < 93 && t % 8 == 6) en_spawn(o->stage, T_SHARD, x0 + 4 + (t * 37 & 63) % 56, top + 12, 0);
    if (t < 93) return;
    SOUND(0x35);
    bridge(o, 1);
    for (int i = 0; i < 4; ++i) { const int s = en_spawn(o->stage, T_SHARD, x0 + 8 + 16 * i, top + 8, 0); if (s >= 0) en_set_speed(s, i < 2 ? -0x80 : 0x80, -0x180); }
    o->phase = 3;
}
static void ai_shard(Obj *o)
{
    o->cls = 0;
    en_hold(o, o->slot % 3);
    en_gravity4(o); en_move_free(o);
    if (o->y >= 236 << 8 || ++o->timer > 60) o->fate = 2;
}
/* Freeze Man, 28 energy, on the floor at 32 px above it. He waits and beckons until the player shoots; then, over and over:
 *   Throw: a jump straight up (6 frames to crouch, 65 in the air, 123 px high); as he lands an ball of ice flies off, 4 px a frame. Whom it hits is
 *     frozen for 90 frames, or until something hurts him.
 *   Run: 2 px a frame towards the player, to the wall.
 *   Floor: he jumps to the player's side and throws a ball down, which freezes the floor from there to both walls, 3 px a frame: it is slippery then.
 *   Ceiling: he throws one up (31 frames to gather it, 32 of rest). Icicles grow from there outwards, a pair every 32 frames, for 48 frames, and
 *     fall; where one hits the floor its ice breaks.
 *   Run again.
 * phase: what he does, timer: its frames, aux: 1 the next run ends in the floor. stage RAM 4: how long the player is still frozen */
enum { Z_WAIT, Z_CROUCH, Z_AIR, Z_REST, Z_RUN, Z_CROUCH2, Z_AIR2, Z_REST2, Z_GATHER, Z_THROW, Z_REST3 };
enum { S_LEVEL = 1, S_DOWN, S_UP, S_WAVE, S_GROW, S_PIECE };    /* what an ice ball is; S_GROW: nothing to see, it makes the icicles */
enum { M_HELD = 4 };
static void pieces(const Obj *o, int x, int y, int n)
{
    static const int16_t v[4][2] = {{-0x100, -0x280}, {0x100, -0x280}, {-0x180, -0x120}, {0x180, -0x120}};
    SOUND(0x35);
    for (int i = 0; i < n; ++i) { const int s = en_spawn(o->stage, T_SNOW, x, y, 0); if (s >= 0) { W(O_PHASE + s, S_PIECE); en_set_speed(s, v[i][0], v[i][1]); } }
}
static void ice_floor(const Obj *o, int x, int on)
{
    int is = 0;
    const int c = mm6_crossover_cell_at(o->stage, x, 13 * 16 + 8, M7_SW_FLOOR, &is);
    if (c >= 0 && is != on) { if (on) mm6_crossover_switch(o->stage, c); else mm6_crossover_unswitch(o->stage, c); }
}
static void throw_snow(const Obj *o, int how, int dx, int dy, int vx, int vy)
{
    const int s = en_spawn(o->stage, T_SNOW, px(o->x) + (o->right ? dx : -dx), px(o->y) + dy, o->right);
    SOUND(0x25);
    if (s >= 0) { W(O_PHASE + s, how); en_set_speed(s, o->right ? vx : -vx, vy); }
}
static void ai_freeze(Obj *o)
{
    enum { HOME = 208 - 32, UP = 0x792, G = 0x3C, LEFT = 36, RIGHT = 219 };
    static const uint8_t come[6][2] = {{1, 4}, {4, 20}, {3, 8}, {2, 8}, {4, 8}, {3, 8}}, run[8] = {2, 6, 10, 14, 17, 21, 25, 29};
    if (en_boss_hits(o) == 2) return;
    o->cls = (uint8_t)(0x10 | o->kd->contact);
    const int t = o->timer, x = px(o->x) & 255, page = px(o->x) & ~255;
    int f = 0, next = -1;
    switch (o->phase) {
    case Z_WAIT:
        en_face_player(o);
        if (t == 0) o->aux = 0;
        if (t >= 127) { int k = t - 127; f = 2; for (int i = 0; i < 6; ++i) { if (k < come[i][1]) { f = come[i][0]; break; } k -= come[i][1]; } }
        if (R(0x42) & 0x40 || o->hp < 27) next = Z_CROUCH;
        else if (t == 206) { o->timer = 1; en_hold(o, 2); return; }
        break;
    case Z_CROUCH:
    case Z_CROUCH2:
        if (!t) en_face_player(o);
        f = 13 + t / 2;
        if (t == 5) { o->vy = -UP; o->vx = o->phase == Z_CROUCH ? 0 : o->right ? 0x120 : -0x120; next = o->phase + 1; }
        break;
    case Z_AIR:
    case Z_AIR2:
        o->y += o->vy; o->vy += G; o->x += o->vx;
        if (x > RIGHT && o->vx > 0) o->x = (page + RIGHT) * 256;
        if (x < LEFT && o->vx < 0) o->x = (page + LEFT) * 256;
        if (o->phase == Z_AIR) {
            f = t < 22 ? 16 : t < 38 ? 14 : t < 41 ? 17 : 18;
            if (o->y >= HOME * 256) { throw_snow(o, S_LEVEL, 34, -1, 0x400, 0); next = Z_REST; }
        } else {
            f = t < 22 ? 16 : t < 38 ? 14 : t < 42 || t >= 61 ? 15 : t < 53 ? 19 + (t - 42) / 3 % 2 : t < 59 ? 21 : 22;
            if (t == 53) throw_snow(o, S_DOWN, 18, 7, 0, 0x900);
            if (o->y >= HOME * 256) next = Z_REST2;
        }
        if (next >= 0) { o->y = HOME * 256; o->vx = o->vy = 0; }
        break;
    case Z_REST: if (t == 9) { o->aux = 1; next = Z_RUN; } break;
    case Z_RUN: {
        int k = 0;
        if (!t) en_face_player(o);
        while (k < 7 && t % 30 >= run[k]) ++k;
        f = 5 + k;
        o->x += o->right ? 0x200 : -0x200;
        if (o->right ? x >= RIGHT - 2 : x <= LEFT + 2) { o->x = (page + (o->right ? RIGHT : LEFT)) * 256; next = o->aux ? Z_CROUCH2 : Z_CROUCH; o->aux = 0; }
        else if (t == 239) { o->timer = 120; en_hold(o, f); return; }
        break;
    }
    case Z_REST2: if (t == 16) next = Z_GATHER; break;
    case Z_GATHER:
        f = t < 23 ? 23 + (t + 1) / 3 % 2 : 25 + t / 2 % 2;
        if (t == 30) { throw_snow(o, S_UP, 3, -42, 0, -0x600); next = Z_THROW; }
        break;
    case Z_THROW: f = 27; if (t == 31) next = Z_REST3; break;
    case Z_REST3: if (t == 7) next = Z_RUN; break;
    }
    en_hold(o, f);
    if (next < 0) o->timer = t + 1; else { o->phase = next; o->timer = 0; }
}
static void ai_snow(Obj *o)
{
    static const uint8_t grow[7] = {2, 5, 8, 11, 15, 21, 25};
    o->cls = 0;
    const int t = o->timer, x = px(o->x), y = px(o->y);
    if (en_slot_kind(FIRST_SLOT) != T_FREEZE && o->phase != S_PIECE) { o->fate = 2; return; }
    if (o->phase < S_WAVE) {
        int k = 0;
        while (k < 7 && t >= grow[k]) ++k;
        en_hold(o, k);
        const int dx = dist_x(o), dy = dist_y(o);
        if (dx > -14 && dx < 14 && dy > -20 && dy < 20 && !en_stage_ram()[M_HELD] && !R(0xA2) && en_player_placed()) {
            const int s = en_spawn(o->stage, T_BLOCK, x + dx, y + dy, 0);
            if (s >= 0) en_stage_ram()[M_HELD] = 91;
            SOUND(0x3B);
            o->fate = 2;
            return;
        }
    }
    if (t < 250) ++o->timer;
    switch (o->phase) {
    case S_LEVEL:
        en_move_free(o);
        if ((x & 255) < 24 || (x & 255) > 232) { pieces(o, x, y, 4); o->fate = 2; }
        break;
    case S_DOWN:
        en_move_free(o);
        if (px(o->y) < 199) break;
        for (int i = 0; i < 2; ++i) { const int s = en_spawn(o->stage, T_SNOW, x + (i ? 3 : -3), 215, i); if (s >= 0) { W(O_PHASE + s, S_WAVE); en_set_speed(s, i ? 0x300 : -0x300, 0); } }
        pieces(o, x, 198, 2);
        o->fate = 2;
        break;
    case S_UP:
        en_move_free(o);
        if (px(o->y) > 26) break;
        pieces(o, x, 26, 4);
        o->phase = S_GROW; o->timer = 0; o->vy = 0;
        break;
    case S_WAVE:
        en_hold(o, 10 + t / 4 % 2);
        ice_floor(o, x, 1);
        en_move_free(o);
        if ((x & 255) < 20 || (x & 255) > 236) o->fate = 2;
        break;
    case S_GROW: {
        o->hidden = 1;
        const int n = (t - 13) / 32, lo = (x & 255 & ~31) - 32 * n, hi = (x & 255 & ~31) + 32 + 32 * n;
        if (t < 13 || (t - 13) % 32) break;
        if (lo >= 32) en_spawn(o->stage, T_DAGGER, (x & ~255) + lo, 32, 0);
        if (hi <= 224) en_spawn(o->stage, T_DAGGER, (x & ~255) + hi, 32, 0);
        if (lo < 32 && hi > 224) o->fate = 2;
        break;
    }
    default:
        en_hold(o, 8 + o->slot % 2);
        en_gravity4(o); en_move_free(o);
        if (o->y > 232 << 8) o->fate = 2;
    }
}
static void ai_dagger(Obj *o)
{
    static const uint8_t grow[7] = {5, 11, 19, 21, 24, 28, 31};
    int k = 0;
    while (k < 7 && o->timer >= grow[k]) ++k;
    en_hold(o, o->timer >= 33 ? 2 : k);
    o->cls = (uint8_t)(o->timer < 48 ? 0 : 0xD0 | o->kd->contact);
    if (en_slot_kind(FIRST_SLOT) != T_FREEZE) { o->fate = 5; return; }
    if (o->timer < 48) { ++o->timer; return; }
    if (o->phase) { pieces(o, px(o->x), px(o->y), 2); o->fate = 2; return; }
    const int dx = dist_x(o), dy = dist_y(o);
    o->phase = dx > -12 && dx < 12 && dy > -24 && dy < 24;
    en_gravity4(o); en_move_free(o);
    if (px(o->y) < 195) return;
    ice_floor(o, px(o->x) - 8, 0); ice_floor(o, px(o->x) + 8, 0);
    pieces(o, px(o->x), 200, 2);
    o->fate = 2;
}
/* Mega Man in ice: he gets no input. It ends with the time, when something hurts him, and with either of the two. */
static void ai_block(Obj *o)
{
    uint8_t *m = en_stage_ram();
    o->cls = 0;
    en_hold(o, 0);
    o->x = en_get_x(0); o->y = en_get_y(0) - (4 << 8);
    const int alive = R(O_TYPE) && R(O_HP) && !(R(O_HP) & 0x80), last = !alive || m[M_HELD] <= 1 || R(0xA2) || en_slot_kind(FIRST_SLOT) != T_FREEZE;
    if (!last) mm6_coop_mute();
    W(0x42, 0); W(0x43, 0); W(0x9A, 0);
    if (last) { m[M_HELD] = 0; pieces(o, px(o->x), px(o->y), 4); o->fate = 2; return; }
    W(0x40, 0); W(0x41, 0); W(0x99, 0); W(0x9E, 0);
    --m[M_HELD];
}
/* ---- Slash Man's stage ------------------------------------------------------ */
/* A splash for 42 frames, then a log that sinks 119 px in 88 */
static void ai_log(Obj *o)
{
    const int32_t x0 = o->x, y0 = o->y;
    if (!o->phase) { o->phase = 1; for (unsigned i = 0; i < sizeof k_log / sizeof k_log[0]; ++i) if (px(o->x) == k_log[i].page * 256 + k_log[i].x) o->aux = k_log[i].at; }
    const int ride = en_rider(o), t = (clock7() + o->aux) % 130;
    if (t < 42) { o->cls = 0; o->hidden = 0; o->y = 136 << 8; en_hold(o, t / 3 % 3); return; }
    o->y = (135 << 8) + (t - 42) * (t - 42) * 4;
    if (o->y > 236 << 8) { o->y = 236 << 8; o->hidden = 1; o->cls = 0; return; }   /* gone until the next one (below the screen MM6 removes it) */
    o->hidden = 0;
    en_hold(o, 3 + t / 4 % 4);
    en_oneway(o);
    en_carry(o, ride, x0, y0);
}
/* The stegosaurus. To the left it walks four steps, throws three plates from its back, strikes with its tail; to the right two missiles, four steps,
 * two missiles, the tail again; and so on. Its place is where the list has it, 28 px and 64 px either way. */
enum { G_LEFT, G_PLATES, G_TAIL, G_FIRE, G_RIGHT, G_FIRE2, G_TAIL2 };
static void ai_stego(Obj *o)
{
    static const int8_t vx[3] = {-4, -5, -6};
    if (en_take_hits(o) == 2) return;
    const int t = o->timer;
    int f = 0, next = -1;
    switch (o->phase) {
    case G_LEFT:
    case G_RIGHT: {
        const int n = o->phase == G_RIGHT ? 188 : o->aux ? 188 : 85;
        o->right = o->phase == G_RIGHT;
        f = t / 16 % 3;
        if (t % 3 == 0) o->x += o->right ? 0x100 : -0x100;
        if (t >= n) { next = o->phase + 1; o->aux = 1; }
        break;
    }
    case G_PLATES:
        o->right = 0;
        f = 3 + (t < 52 ? 0 : t < 104 ? 1 : 2);
        if (t == 33 || t == 68 || t == 103) {
            const int i = t / 35;
            const int s = en_spawn(o->stage, T_CUTTER, px(o->x) - 18 + 6 * i, px(o->y) - 6 - 6 * i, 0);
            if (s >= 0) en_set_speed(s, i == 0 ? -0x380 : i == 1 ? -0x280 : -0x180, vx[i] * 256);
            SOUND(0x25);
        }
        if (t == 153) next = G_TAIL;
        break;
    case G_TAIL:
    case G_TAIL2:                                        /* it turns: its tail is in front of him now */
        o->right = o->phase == G_TAIL;
        f = t < 30 ? 7 : t < 152 ? 8 : t < 175 ? 9 : 10;
        if (t == 30) SOUND(0x25);
        if (t == 195) next = o->phase == G_TAIL ? G_FIRE : G_PLATES;
        break;
    case G_FIRE:
    case G_FIRE2:
        o->right = 1;
        f = t % 58 > 30 ? 6 : 0;
        if (t == 39 || t == 97) { const int s = en_spawn(o->stage, T_MISSILE, px(o->x) + 22, px(o->y) - 4, 0); if (s >= 0) en_set_speed(s, 0x160, -0x160); SOUND(0x25); }
        if (t == 115) next = o->phase + 1;
        break;
    }
    if (o->phase == G_FIRE2 && next >= 0) next = G_TAIL2;
    if (o->phase == G_TAIL2 && next >= 0) next = G_LEFT;
    en_hold(o, f);
    if (next < 0) o->timer = t + 1; else { o->phase = next; o->timer = 0; }
}
/* Up and over; on the ground it stops for 8 frames, then rolls off, faster and faster */
static void ai_cutter(Obj *o)
{
    o->cls = (uint8_t)(0xD0 | o->kd->contact);
    o->timer = (o->timer + 1) & 255;
    en_hold(o, o->timer % 4);
    if (!o->phase) {
        en_gravity4(o);
        if (o->vy > 0 && en_solid(en_tile(o->stage, px(o->x), px(o->y) + 8))) { o->phase = 1; o->timer = 0; o->vx = o->vy = 0; }
    } else {
        if (o->timer > 8 && o->vx > -0x400) o->vx -= 0x20;
        o->vy = en_solid(en_tile(o->stage, px(o->x), px(o->y) + 8)) ? 0 : 0x300;
        if (o->timer > 250) o->timer = 248;
    }
    en_move_free(o);
}
/* Out for 40 frames, then after him: 2 px a frame, an eighth of a turn at a time every 8 frames. aux: its way, 0 up, clockwise */
static void ai_missile(Obj *o)
{
    static const int16_t v[8][2] = {{0, -0x200}, {0x16A, -0x16A}, {0x200, 0}, {0x16A, 0x16A}, {0, 0x200}, {-0x16A, 0x16A}, {-0x200, 0}, {-0x16A, -0x16A}};
    if (en_take_hits(o) == 2) return;
    if (!o->phase) { o->phase = 1; o->aux = 1; }
    if (o->phase == 1 && o->timer == 40) { o->phase = 2; o->timer = 0; }
    if (o->phase == 2 && o->timer % 8 == 0 && o->timer < 200) {
        const int dx = dist_x(o), dy = dist_y(o), ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        const int to = 2 * ax < ay ? (dy < 0 ? 0 : 4) : 2 * ay < ax ? (dx < 0 ? 6 : 2) : dx < 0 ? (dy < 0 ? 7 : 5) : dy < 0 ? 1 : 3, turn = (to - o->aux) & 7;
        if (turn) o->aux = (o->aux + (turn <= 4 ? 1 : 7)) & 7;
    }
    if (++o->timer > 240) { o->fate = 5; return; }
    o->vx = v[o->aux & 7][0]; o->vy = v[o->aux & 7][1];
    o->right = o->aux > 4;                               /* (the pictures point to the right) */
    en_hold(o, o->aux > 4 ? 8 - o->aux : o->aux);
    en_move_free(o);
}
/* The dinosaur Mega Man rides over the spikes. When he has stood on it for 50 frames it gets up (141), then: to the right, 2 px a frame, until the
 * ground ends 32 px before it, crouches (7), jumps 70 px high and as far as it goes, lands (6) and rests (35). It is two thirds of MM7's with its saddle
 * at the same place of the body, so all of it stands 20 px lower. Spikes do not hurt it. */
enum { D_SLEEP, D_UP, D_WALK, D_CROUCH, D_JUMP, D_LAND };
static int ground7(const Obj *o, int x)                   /* the row under the spikes, 240: none */
{
    for (int y = (px(o->y) + 4) & ~15; y < 240; y += 16) if (y >= 0 && en_solid(en_tile(o->stage, x, y + 8)) && en_tile(o->stage, x, y + 8) != 15) return y;
    return 240;
}
/* Is Mega Man on it? MM6 loses him when what he stands on falls away fast: put back unless he jumped off or walked over an end */
static int keep_rider(Obj *o)
{
    static uint8_t s_slot;                               /* the one he rides, 0 none */
    static int s_dy;
    if (R(0x42) & 0x80) { s_slot = 0; return en_rider(o); }                 /* he jumps */
    if (en_rider(o)) { s_slot = o->slot; s_dy = px(en_get_y(0)) - px(o->y); return 1; }
    if (s_slot != o->slot) return 0;
    const int dx = px(en_get_x(0)) - px(o->x);
    if ((o->phase != D_JUMP && o->phase != D_LAND && o->phase != D_CROUCH) || dx < -22 || dx > 22) { s_slot = 0; return 0; }
    const int y = px(o->y) + s_dy;
    W(O_YPAGE, (uint8_t)(y >> 8)); W(O_Y, (uint8_t)y);
    return 1;
}
static void ai_ride(Obj *o)
{
    static const uint8_t wake[9][2] = {{4, 1}, {5, 2}, {4, 3}, {5, 4}, {19, 5}, {7, 6}, {7, 7}, {30, 8}, {60, 9}};   /* frames, picture */
    const int32_t x0 = o->x, y0 = o->y;
    const int ride = keep_rider(o);
    int f = 0;
    o->right = 1;
    switch (o->phase) {
    case D_SLEEP:
        if (!o->aux) { o->aux = ground7(o, px(o->x)); o->y = (o->aux - 3) << 8; }
        if (ride) { if (++o->timer == 50) { o->phase = D_UP; o->timer = 0; } } else if (o->timer) o->timer = 1;
        break;
    case D_UP: {
        int t = o->timer, i = 0;
        while (i < 8 && t >= wake[i][0]) t -= wake[i++][0];
        f = wake[i][1];
        if (i == 8 && t > 10) f = 8;
        o->y = (o->aux - (i < 5 ? 3 : i == 5 ? 7 : i == 6 ? 17 : 21)) << 8;
        if (++o->timer == 141) { o->phase = D_WALK; o->timer = 0; }
        break;
    }
    case D_WALK: {
        static const uint8_t walk[8] = {10, 10, 11, 11, 12, 12, 13, 13};
        f = walk[o->timer / 5 % 8];
        if (ground7(o, px(o->x) + 32) != o->aux) { o->phase = D_CROUCH; o->timer = 0; break; }
        o->x += 0x200;
        if (++o->timer == 240) o->timer = 0;
        break;
    }
    case D_CROUCH:
        f = 14; o->y = (o->aux - 7) << 8;
        if (++o->timer == 7) { o->phase = D_JUMP; o->timer = 0; o->vy = -0x560; o->y = (o->aux - 21) << 8; }
        break;
    case D_JUMP: {
        const int t = ++o->timer;
        f = t < 9 ? 15 : t < 29 ? 16 : 17;
        o->x += 0x200;
        o->y += o->vy; o->vy += 0x35;
        if (o->y < 40 << 8) o->y = 40 << 8;              /* (Mega Man stays in the picture) */
        if (o->timer > 250) o->timer = 200;
        if (o->vy < 0 || px(o->y) > 230) break;
        const int g = ground7(o, px(o->x));
        if (g < 240 && px(o->y) >= g - 28) { o->phase = D_LAND; o->timer = 0; o->aux = g; o->vy = 0; SOUND(0x35); }
        break;
    }
    case D_LAND:
        f = o->timer < 6 ? 18 : o->timer < 12 ? 7 : 8;
        o->y = (o->aux - (o->timer < 6 ? 7 : o->timer < 12 ? 17 : 21)) << 8;
        if (++o->timer == 41) { o->phase = D_WALK; o->timer = 0; }
        break;
    }
    en_hold(o, f);
    if (o->y >= 239 << 8) { o->fate = 2; return; }
    en_oneway(o);
    en_carry(o, ride, x0, y0);
}
/* It waits 105 frames, 49 in the air, 64 px towards him */
static void ai_hop(Obj *o)
{
    static const uint8_t rest[][2] = {{4, 0}, {6, 1}, {30, 0}, {7, 6}, {4, 7}, {5, 5}, {3, 7}, {5, 5}, {3, 7}, {5, 6}, {16, 0}, {5, 1}, {12, 0}};
    static const int8_t feet[2] = {-8, 8};
    if (en_take_hits(o) == 2) return;
    if (!o->phase) {
        int t = o->timer, i = 0;
        if (!t) en_face_player(o);
        while (i < 12 && t >= rest[i][0]) t -= rest[i++][0];
        en_hold(o, rest[i][1]);
        if (++o->timer < 105) return;
        o->phase = 1; o->timer = 0; o->vy = -0x620;
        en_face_player(o); o->vx = o->right ? 0x155 : -0x155;
        return;
    }
    const int t = ++o->timer;
    en_hold(o, t < 4 ? 2 : t < 7 ? 3 : t < 32 ? 4 : 3);
    en_walk4(o, 12, feet, 1);
    if (en_fall4(o, 11, -10, feet, 2) == 1 && o->timer > 4) { o->phase = 0; o->timer = 0; o->vy = 0; }
}
/* It hangs in the trees; a bee comes out after 33 frames and then every 247, two at most */
static void ai_bell(Obj *o)
{
    if (en_take_hits(o) == 2) return;
    en_hold(o, 0);
    if (!o->phase) { o->phase = 1; o->timer = 214; }
    if (++o->timer < 247) return;
    o->timer = 0;
    if (en_count(o->stage, T_BEE) < 2 && o->y > 0) en_spawn(o->stage, T_BEE, px(o->x), px(o->y) + 8, 0);
}
/* 22 frames down out of the bell, then a figure of eight lying on its side, 140 x 70 px in 188 frames. vx, vy: its middle */
static void ai_bee(Obj *o)
{
    if (en_take_hits(o) == 2) return;
    en_hold(o, R(0xF3) / 2 % 4);
    if (!o->phase) {
        o->y += 0x180;
        if (++o->timer < 22) return;
        o->phase = 1; o->timer = 0; o->vx = px(o->x); o->vy = px(o->y);
    }
    const int32_t x = o->x;
    o->x = o->vx * 256 + 70 * sine(o->timer, 188);
    o->y = o->vy * 256 + 35 * sine(o->timer % 94, 94);
    o->right = o->x > x;
    if (++o->timer == 188) o->timer = 0;
}
/* An egg: it trembles now and then, and hatches when he is within 32 px. The raptor then leaps out and runs, 2 px a frame, over any step down. */
static void ai_raptor(Obj *o)
{
    static const uint8_t shake[5] = {1, 0, 2, 0, 0};
    static const int8_t feet[2] = {-6, 6};
    if (en_take_hits(o) == 2) return;
    const int t = o->timer;
    if (!o->phase) {
        const int dx = dist_x(o);
        en_hold(o, t < 32 ? shake[t / 8] : 0);
        o->timer = t == 153 ? 0 : t + 1;
        if (dx >= -32 && dx <= 32 && dist_y(o) > -64) { o->phase = 1; o->timer = 0; }
        return;
    }
    if (o->phase == 1) {
        en_hold(o, 3 + t / 8);
        if (++o->timer < 32) return;
        SOUND(0x35);
        for (int i = 0; i < 4; ++i) {
            const int s = en_spawn(o->stage, T_SHELL, px(o->x) + (i & 1 ? 8 : -8), px(o->y) - 4, 0);
            if (s >= 0) { W(O_AUX + s, i + 1); en_set_speed(s, i & 1 ? 0x100 : -0x100, i < 2 ? -0x280 : -0x180); }
        }
        o->phase = 2; o->timer = 0; en_face_player(o);
        return;
    }
    if (o->phase == 2) {
        en_hold(o, t < 5 ? 7 : t < 14 ? 8 : t < 20 ? 7 : 9);
        if (++o->timer < 41) return;
        o->phase = 3; o->timer = 0; o->vy = -0x500; en_face_player(o);
        return;
    }
    const int down = o->vy;
    o->vx = o->right ? 0x200 : -0x200;
    if (en_walk4(o, 10, feet, 1)) o->right ^= 1;
    if (en_fall4(o, 14, -10, feet, 2) == 1) { o->phase = 4; if (down > 0x200) o->timer = 0; }
    en_hold(o, o->phase == 3 ? 10 : 11 + t / 6 % 4);
    o->timer = (t + 1) % 240;
}
static void ai_shell(Obj *o)
{
    o->cls = 0;
    en_hold(o, o->aux % 5);
    en_gravity4(o); en_move_free(o);
    if (o->y >= 236 << 8 || ++o->timer > 90) o->fate = 2;
}
#include "mm6_rex7.h"
#include "mm6_slash7.h"
#include "mm6_spring7.h"
#include "mm6_junk7.h"
#include "mm6_turbo7.h"
#include "mm6_burst7.h"
#include "mm6_shade7.h"
#include "mm6_open7.h"
#include "mm6_museum7.h"
#include "mm6_wily71.h"
#include "mm6_turtle7.h"
#include "mm6_wily72.h"
#include "mm6_mask7.h"
#include "mm6_wily73.h"
#include "mm6_skull7.h"
#include "mm6_wily74.h"
AiFn mm6_ai7(uint8_t type)
{
    switch (type) {
    case T_CROW: return ai_crow;
    case T_ZOMBIE: return ai_zombie;
    case T_COFFIN: return ai_coffin;
    case T_CLOD: return ai_clod;
    case T_ARMOUR: return ai_armour;
    case T_BLADE: return ai_blade;
    case T_BAT: return ai_batlamp;
    case T_CANDLE: return ai_candle;
    case T_LANCER: return ai_lancer;
    case T_WOLF: return ai_wolf;
    case T_PUMPKIN: return ai_pumpkin;
    case T_SEED: return ai_seed;
    case T_SLAB: return ai_slab;
    case T_SHADE: return ai_shade;
    case T_STONE: return ai_stone;
    case T_STATUE: return ai_statue;
    case T_NOISE: return ai_noise;
    case T_CRUSH: return ai_noise;
    case T_TRUCK: return ai_truck;
    case T_GRINDER: return ai_grinder;
    case T_DRUM: return ai_drum;
    case T_MANE: return ai_mane;
    case T_WRECK: return ai_wreck;
    case T_BASS: return ai_bass;
    case T_BASSHOT: return ai_shot;
    case T_CAPSULE: return ai_capsule;
    case T_MASH: return ai_mash;
    case T_RAIL: return ai_ridge;
    case T_BIGSHOT: return ai_shot;
    case T_GUTSG: return ai_gutsg;
    case T_BOULDER: return ai_boulder;
    case T_RUBBLE: return ai_rubble;
    case T_MASHHEAD: return ai_mashhead;
    case T_PLOW: return ai_plow;
    case T_ENGINE: return ai_engine;
    case T_CONE: return ai_cone;
    case T_TYRE: return ai_tyre;
    case T_TOTEM: return ai_totem;
    case T_KEG: return ai_keg;
    case T_VENT: return ai_vent;
    case T_BEAM: return ai_beam;
    case T_SUPERB: return ai_superb;
    case T_PUNCH: return ai_punch;
    case T_SCOOT: return ai_scoot;
    case T_GAMER: return ai_gamer;
    case T_TSHELL: return ai_tshell;
    case T_TFIRE: return ai_tfire;
    case T_TURTLE: return ai_turtle;
    case T_MASK: return ai_mask;
    case T_MROCKET: return ai_mrocket;
    case T_SKULL: return ai_skull;
    case T_RAY: return ai_ray;
    case T_STRIDER: return ai_strider;
    case T_LITTLE: return ai_little;
    case T_FOOT: return ai_foot;
    case T_WILYCAP: return ai_wilycap;
    case T_ORB: return ai_orb;
    case T_HELD: return ai_held;
    case T_TOWER: return ai_tower;
    case T_LAMP: return ai_lamp;
    case T_FACE: return ai_face;
    case T_ROCKET: return ai_rocket;
    case T_TURBO: return ai_turbo;
    case T_FIRE: return ai_fire;
    case T_RAFT: return ai_raft;
    case T_COUNT: return ai_count;
    case T_MINE: return ai_mine;
    case T_FLAK: return ai_flak;
    case T_FISH: return ai_fish;
    case T_DIVER: return ai_diver;
    case T_CRAB: return ai_crab;
    case T_FOAM: return ai_foam;
    case T_EMBER: return ai_ember;
    case T_BURST: return ai_burst;
    case T_SOAP: return ai_soap;
    case T_LIFTER: return ai_lifter;
    case T_DANGER: return ai_danger;
    case T_SPIKED: return ai_spiked;
    case T_MET: return ai_met;
    case T_PELLET: return ai_shot;
    case T_HAND: return ai_shot;
    case T_METS: return ai_mets;
    case T_PROP: return ai_prop;
    case T_ROACH: return ai_roach;
    case T_WELDER: return ai_welder;
    case T_SNAKE: return ai_snake;
    case T_LINK: return ai_link;
    case T_BARREL: return ai_barrel;
    case T_MAGNET: return ai_magnet;
    case T_CUP: return ai_cup;
    case T_PILE: return ai_pile;
    case T_JUNK: return ai_junk;
    case T_SCRAP: return ai_scrap;
    case T_HEAP: return ai_heap;
    case T_PAD: return ai_pad;
    case T_BOX: return ai_box;
    case T_HEAD: return ai_head;
    case T_EYES: return ai_eyes;
    case T_GUN: return ai_gun;
    case T_BASEBALL: return ai_baseball;
    case T_WORM: return ai_worm;
    case T_FREEZE: return ai_freeze;
    case T_SNOW: return ai_snow;
    case T_DAGGER: return ai_dagger;
    case T_BLOCK: return ai_block;
    case T_SLASH: return ai_slash;
    case T_CLAW: return ai_claw;
    case T_GOO: return ai_goo;
    case T_SPRING: return ai_spring;
    case T_FIST: return ai_fist;
    case T_COIL: return ai_coil;
    case T_CRAWLER: return ai_crawler;
    case T_SPINNER: return ai_spinner;
    case T_HANGER: return ai_hanger;
    case T_ICICLE: return ai_icicle;
    case T_BEAR: return ai_bear;
    case T_FLAKE: return ai_flake;
    case T_FLYER: return ai_flyer;
    case T_SLED: return ai_sled;
    case T_ROLLER: return ai_roller;
    case T_BRIDGE: return ai_bridge;
    case T_SHARD: return ai_shard;
    case T_LOG: return ai_log;
    case T_STEGO: return ai_stego;
    case T_CUTTER: return ai_cutter;
    case T_MISSILE: return ai_missile;
    case T_RIDE: return ai_ride;
    case T_HOP: return ai_hop;
    case T_REX: return ai_rex;
    case T_FLAME: return ai_flame;
    case T_RING: return ai_shot;
    case T_BELL: return ai_bell;
    case T_BEE: return ai_bee;
    case T_RAPTOR: return ai_raptor;
    case T_SHELL: return ai_shell;
    case T_LIFT: return ai_lift;
    case T_JET: return ai_jet;
    case T_TOP: return ai_top;
    case T_FEET: return ai_feet;
    case T_RAIN: return ai_rain;
    case T_CANNON: return ai_cannon;
    case T_BIRD: return ai_bird;
    case T_HELMET: return ai_helmet;
    case T_SHIELD: return ai_soldier;
    case T_WALKER: return ai_walker;
    case T_FAN: return ai_fan;
    case T_EGG: return ai_egg;
    case T_CHICK: return ai_chick;
    case T_BOMB: return ai_bomb;
    case T_CLOUD: return ai_cloud;
    case T_BOLT: return ai_bolt;
    case T_BALL: return ai_ball;
    case T_SHOT: case T_BLAST: case T_SPARK: return ai_shot;
    }
    return NULL;
}
