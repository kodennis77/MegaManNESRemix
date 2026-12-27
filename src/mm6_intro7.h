/* [MM7] Mega Man 7's screen before a boss stage (mm6_intro7.c), run by mm6_intro9.c's hooks: present with the player's MM7 ROM. t is the
 * screen's clock, stage our MM7 stage (0 = Cloud Man's). */
#ifndef MM6_INTRO7_H
#define MM6_INTRO7_H
#include <stdint.h>
int mm6_intro7_ready(int stage);
int mm6_intro7_end(void);                        /* frames until the fade out */
void mm6_intro7_picture(int stage, int t, uint8_t (*dot)[256], uint8_t band[15]);   /* 240 lines of BG colours 0-3; the BG palette of each 16-line row */
int mm6_intro7_bg_colors(int stage, int t, uint8_t out[16]);                        /* NES colours; 1 = they change in this frame */
int mm6_intro7_boss(int stage, int t, int *pose, int *x, int *y);                   /* 0 = not there yet */
#endif
