/* [MM7] The liquids of Burst Man's laboratory (mm6_liquid7.c): where they stand, how he moves in them, how they look. */
#ifndef MM6_LIQUID7_H
#define MM6_LIQUID7_H
#include <stdint.h>
enum { LQ_NONE, LQ_ORANGE, LQ_PURPLE };
enum { LQ_CRAB = 13, LQ_CRAB3 = 28, LQ_FLOAT = 26 };     /* the crab machine's page (Burst Man's stage, Wily 3); how far under the purple one's surface his feet rest */
/* the surface in a room of the stage, 0 (all of it) - 240 (none); *kind: which one */
int mm6_liquid7_surface(int page, int *kind);
int mm6_liquid7_crab(void);                             /* that page in the stage he is in, else -1 */
int mm6_liquid7_deep(void);                             /* he is under the purple one's surface: it carries him up */
int mm6_liquid7_move(int vy, int ground, int *lift);    /* his y speed (1/256 px, down) before MM6's gravity; *lift: he leaves the ground */
void mm6_liquid7_tick(int here);                        /* once a frame */
/* the picture without its sprites (rows of W; the console's 256 at origin); only: 256 a row, and only what still shows that is changed. NULL: any in the picture? */
int mm6_liquid7_paint(uint32_t *out, int W, int origin, const uint32_t *only);
#endif
