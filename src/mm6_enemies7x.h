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
const uint8_t *mm6_en7x_weapon_chr(void);          /* Thunder Bolt's tiles, NULL without the ROM */
int mm6_en7x_item(uint8_t type, uint8_t sub);   /* the type of MM6's item for it, -1 none */
int mm6_en7x_margin(uint8_t type);               /* how far outside the picture (px) a kind is kept */
void mm6_en7x_tick(int k);                       /* once a frame */
void mm6_en7x_dma(int k);                        /* the sprites are about to be sent: their tiles */
const uint8_t *mm6_en7x_vtile(int k, int attr, int tile);   /* as mm6_en9x_vtile */
AiFn mm6_ai7(uint8_t type);
#endif
