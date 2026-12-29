/* [MM7] Mega Man 7's jump and walk in its stages (mm6_player7.c). */
#ifndef MM6_PLAYER7_H
#define MM6_PLAYER7_H
#define MM6_JUMP7 0x5F4                                  /* the jump's first y speed, up, before a frame's gravity (MM6: $534) */
void mm6_player7_springs(void);                         /* Spring Man's stage, once a frame: the springs in floor, ceiling and walls */
void mm6_player7_throw(void);                           /* up, as from a spring */
int mm6_player7_here(void);                             /* a Mega Man 7 stage is on */
#endif
