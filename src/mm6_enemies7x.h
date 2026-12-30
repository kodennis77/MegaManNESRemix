/* [MM7] Objects of the Mega Man 7 stages (crossover MM6X_MM7_FIRST up), built at install from the player's own ROM and read by
 * mm6_enemies.c through its KIND / FRAME / SPR / ANIM accessors (absolute indices above every other set). See mm6_enemies7x.c. */
#ifndef MM6_ENEMIES7X_H
#define MM6_ENEMIES7X_H
#include "mm6_enemies_ai.h"

#define MM6_EN7X_KBASE 0x0E00u
#define MM6_EN7X_FBASE 0xD000u
#define MM6_EN7X_SBASE 0x50000u
#define MM6_EN7X_ABASE 0xD000u

int mm6_en7x_build(void);                        /* after mm6x9_build; returns the stages built */
int mm6_en7x_ready(int k);
const Mm2Stage *mm6_en7x_stage(int k);
const Mm2Obj *mm6_en7x_obj(int k, unsigned i);
const Mm2Room *mm6_en7x_room(int k, unsigned r);
unsigned mm6_en7x_stage_kind(int k, unsigned i);
const Mm2Kind *mm6_en7x_kind(unsigned i);
const Mm2Frame *mm6_en7x_frame(unsigned i);
const Mm2Spr *mm6_en7x_spr(unsigned i);
const Mm2Anim *mm6_en7x_anim(unsigned i);
int mm6_en7x_boss(int k, Mm2Boss *b);              /* the Robot Master's row; 0 = none */
/* For his stage's intro (mm6_intro7.c). His name in our colours 0-3 (1: nothing there), and he in a pose of it (0 as he comes, 1 he turns,
 * 2 he stands): sprites (y, tile, attributes, x from his middle) with their tiles, NES colours; returns their number */
int mm6_en7x_name(int s, uint8_t px[16][96]);
int mm6_en7x_intro(int k, int pose, int8_t oam[64][4], uint8_t chr[64][16], uint8_t pal[2][3]);
const uint8_t *mm6_en7x_weapon_chr(void);          /* Thunder Bolt's tiles, NULL without the ROM */
int mm6_en7x_item(uint8_t type, uint8_t sub);   /* the type of MM6's item for it, -1 none */
int mm6_en7x_tank(uint8_t sub);                /* its kind in mm6_tanks.c, a screw too */
int mm6_en7x_margin(uint8_t type);               /* how far outside the picture (px) a kind is kept */
void mm6_en7x_tick(int k);                       /* once a frame */
void mm6_en7x_dma(int k);                        /* the sprites are about to be sent: their tiles */
const uint8_t *mm6_en7x_vtile(int k, int attr, int tile);   /* as mm6_en9x_vtile */
int mm6_en7x_dark(int k, int page);                 /* Shade Man's dark hall: how many steps darker that page's colours are now */
int mm6_en7x_lift_up(void);                         /* his stage's lift bears Mega Man out of the room */
int mm6_en7x_tower_up(void);                        /* Wily 2: he leaves the picture from the block at its top */
AiFn mm6_ai7(uint8_t type);
int mm6_en7x_bass_goes(void);              /* the opening stage: Bass has had enough (its own song) */
#endif
