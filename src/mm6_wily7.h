/* [MM7] The flow around Mega Man 7's stages without a Robot Master, slots 8 up of its crossover stages (MM6X_MM7_FIRST + 8): the opening stage.
 * mm6_wily7.c; MM10's castle is the pattern (mm6_wily10.h).
 *
 * The centre of Mega Man 7's select page leads to them. A stage is cleared when its boss calls mm6_wily7_boss_down.
 * QA: MM6_WILY7_CLEAR=N clears a stage N frames after it loads. */
#ifndef MM6_WILY7_H
#define MM6_WILY7_H
#include <stdint.h>
uint8_t mm6_wily7_beaten(void);            /* save: stages cleared, bit i = slot 8 + i */
void mm6_wily7_set_beaten(uint8_t mask);
int mm6_wily7_open(void);                  /* the centre leads somewhere */
int mm6_wily7_stage(void);                 /* the stage it enters, -1 none */
const char *mm6_wily7_text(int line);      /* its two lines of writing */
void mm6_wily7_leave(void);                /* EXIT STAGE */
void mm6_wily7_boss_down(int k, int hold); /* the stage's boss is beaten: clear `hold` frames later */
/* from mm6_exit.c's hooks: 3E:CD84 the result (1 = RTS taken), 3E:CDC3 a load; mm6_crossover.c's frame */
int mm6_wily7_result(void);
void mm6_wily7_stage_begin(void);
void mm6_wily7_frame(void);
void mm6_wily7_enable(int on);
void mm6_wily7_register(void);
#endif
