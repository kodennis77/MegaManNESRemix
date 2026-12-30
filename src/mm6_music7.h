/* [MM7] Mega Man 7's songs, read from the player's own ROM and played on a 2A03 voice in NES style (mm6_music7.c). */
#ifndef MM6_MUSIC7_H
#define MM6_MUSIC7_H
#include <stddef.h>
#include <stdint.h>
/* its song numbers (the table at file offset $50033) */
enum { M7_OPENING = 3, M7_STAGESELECT = 4, M7_FREEZEMAN = 5, M7_CLOUDMAN = 6, M7_JUNKMAN = 7, M7_TURBOMAN = 8, M7_SLASHMAN = 9, M7_SPRINGMAN = 10, M7_SHADEMAN = 11, M7_BURSTMAN = 12, M7_MUSEUM = 13, M7_BOSS = 14, M7_WILY1 = 15, M7_WILY2 = 16, M7_WILY3 = 17, M7_WILY4 = 18, M7_MASH = 19, M7_CAPSULE = 20, M7_GAMESTART = 21, M7_BASS = 22, M7_GETWEAPON = 26, M7_STAGECLEAR = 28, M7_BASSGOES = 30 };
int mm6_music7_ready(void);
/* mm6_music.c only */
void mm6_music7_start(int song);
void mm6_music7_stop(void);
void mm6_music7_pause(int on);
void mm6_music7_fade(void);
int mm6_music7_song(void);                              /* the song on, -1 none */
void mm6_music7_frame(uint8_t audible);                 /* the channels no effect holds: bit 0 pulse 1, 1 pulse 2, 2 triangle, 3 noise */
void mm6_music7_mix(int16_t *samples, size_t count);
void mm6_music7_register(void);
#endif
