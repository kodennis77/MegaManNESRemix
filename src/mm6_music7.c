/* [MM7] Mega Man 7's music in NES style. The notes, lengths, tempo and loops are read from the player's own ROM while it plays; ours are
 * the NES sounds and which of a song's eight tracks each of the four channels plays (k_song). The format: tools/crossover/mm7/MM7_STAGES.md. */
#include "mm6_music7.h"
#include "cyc_apu_voice.h"
#include "cyc_ring.h"
#include "mm6_crossover7.h"
#include "mod_savestate.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { RATE = 48000, FRAME_CYCLES = 29781, TRACKS = 8, NONE = 0xFF, TABLE = 0x50033, BANK = 0x50000, FADE = 90 };

/* Each channel plays the first of its tracks that sounds a note; pulse 2 not the one pulse 1 has. */
typedef struct { uint8_t song; int8_t p1[4], p2[4], tri, noise[2]; } Song;
static const Song k_song[] = {
    {M7_CLOUDMAN,    {0, 3, -1},  {4, 3, 7, -1}, 1, {2, 5}},
    {M7_FREEZEMAN,   {0, 4, -1},  {3, 5, 4, -1}, 1, {2, 3}},
    {M7_SLASHMAN,    {3, 4, -1},  {0, 4, -1},    2, {1, 5}},
    {M7_SPRINGMAN,   {0, 3, -1},  {3, 5, 4, -1}, 1, {2, 6}},
    {M7_JUNKMAN,     {3, 5, 1, -1}, {4, 5, 1, -1}, 0, {2, 6}},
    {M7_TURBOMAN,    {0, 3, -1}, {4, 3, 5, -1}, 1, {2, 6}},
    {M7_BURSTMAN,    {1, 3, -1}, {3, 6, 4, -1}, 0, {2, 5}},
    {M7_SHADEMAN,    {1, 5, 3, -1}, {5, 3, 4, -1}, 0, {2, 6}},
    {M7_OPENING,     {1, 3, 7, -1}, {7, 3, 5, -1}, 2, {0, 4}},
    {M7_MUSEUM,     {0, 3, -1},  {3, 4, 7, -1}, 1, {2, 5}},
    {M7_WILY1,      {3, 0, -1},  {4, 5, 3, -1}, 2, {1, 6}},
    {M7_WILY2,      {3, 0, -1},  {5, 1, -1},   2, {4, 6}},
    {M7_WILY3,      {1, 3, -1},  {4, 3, -1},    0, {2, 5}},
    {M7_WILY4,      {1, -1},     {3, 4, -1},    0, {2, 5}},
    {M7_CAPSULE,    {1, 3, -1},  {3, 4, -1},    0, {2, 5}},
    {M7_MASH,       {0, 3, -1},  {6, 3, -1},    2, {1, 7}},
    {M7_BASS,        {3, 0, -1},  {0, 4, -1},    1, {2, 6}},
    {M7_BASSGOES,    {0, 4, -1},  {4, 3, 6, 5}, 1, {2, 4}},
    {M7_BOSS,        {3, 2, -1},  {2, -1},       1, {0, 6}},
    {M7_STAGECLEAR,  {1, -1},     {2, 3, -1},    0, {4, 5}},
    {M7_GETWEAPON,   {5, -1},     {4, -1},       0, {1, 2}},
    {M7_STAGESELECT, {1, 5, -1},  {5, 3, 4, -1}, 0, {2, 6}},
    {M7_GAMESTART,   {6, 3, -1},  {1, 4, -1},    2, {0, 5}},
};
/* Its instruments on a pulse: duty, first and held volume, frames between them, frames to silence after the note */
typedef struct { uint8_t prog, duty, start, hold, decay, release; } Tone;
static const Tone k_tone[] = {
    {0x3B, 2, 13, 9, 10, 3}, {0x3A, 2, 14, 10, 14, 4}, {0x2A, 1, 13, 10, 16, 5}, {0x36, 1, 13, 9, 16, 5}, {0x3D, 0, 12, 1, 18, 4},
    {0x31, 1, 11, 7, 24, 6}, {0x2E, 1, 14, 10, 12, 4}, {0x09, 2, 13, 6, 20, 4},
    {0x12, 1, 11, 3, 6, 2}, {0x0D, 2, 13, 8, 18, 5}, {0x2F, 0, 13, 5, 10, 3}, {0x2D, 0, 13, 7, 14, 4}, {0x0F, 1, 12, 7, 12, 4}, {0, 2, 12, 8, 14, 4},
};
/* Its drums on the noise: period and the one of the first frame, first volume, frames to silence */
typedef struct { uint8_t prog, first, period, vol, len; } Drum;
static const Drum k_drum[] = {
    {0x1C, 0xC, 0xE, 13, 6}, {0x1E, 0x4, 0x7, 13, 10}, {0x1D, 0x5, 0x8, 9, 6}, {0x1F, 0x9, 0xB, 12, 9}, {0x0C, 0x8, 0xA, 12, 10},
    {0x22, 0x3, 0x2, 10, 44}, {0x23, 0x1, 0x1, 5, 3}, {0x24, 0x1, 0x1, 6, 4},
};
#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))

typedef struct {
    uint16_t at;                                        /* the next event, from the song's start in memory; 0: over */
    uint16_t wait, gate;                                /* ticks to it, ticks the note is still held */
    uint16_t age, off;                                  /* frames since the note's start and since its end */
    uint8_t rep[4];
    uint8_t att, dot, octave, prog, vol, hold, vib, key, tied;   /* key: MIDI's, NONE a rest */
    int8_t move;
} Track;
static struct {
    int8_t song;                                        /* k_song's index, -1 none */
    uint8_t paused, fade, over;
    uint16_t tempo;
    uint32_t ticks;                                     /* 1/65536 */
    int8_t move;
    uint8_t from[2];                           /* the track each pulse plays */
    uint8_t reg[0x18], known[0x18];
    Track t[TRACKS];
} S = {.song = -1};
static CycApuVoice *s_voice;
static uint32_t s_data;                                 /* the song in the ROM; its place in the sound chip's memory and its length */
static unsigned s_base, s_size;
static CycApuWrite s_write[64];
static size_t s_writes;

static uint8_t no_sample(void *ctx, uint16_t addr) { (void)ctx; (void)addr; return 0; }
int mm6_music7_ready(void) { return mm6_crossover_has_mm7(); }
int mm6_music7_song(void) { return S.song >= 0 ? k_song[S.song].song : -1; }
static unsigned byte(unsigned p) { return p >= s_base && p - s_base < s_size ? mm6x7_u8(s_data + p - s_base) : 0x17; }   /* (outside: its end) */
static unsigned word(unsigned p) { return byte(p) << 8 | byte(p + 1); }

static int find(int song)
{
    const uint32_t e = TABLE + 3u * (unsigned)song, a = BANK + (mm6x7_u16(e) | (uint32_t)mm6x7_u8(e + 2) << 16);
    s_size = mm6x7_u16(a);
    s_base = mm6x7_u16(a + 2);
    s_data = a + 4;
    return s_size > 16 && s_base + s_size <= 0x10000;
}
void mm6_music7_stop(void) { memset(&S, 0, sizeof S); S.song = -1; }
void mm6_music7_start(int song)
{
    mm6_music7_stop();
    if (!mm6_music7_ready() || !find(song)) return;
    for (int i = 0; i < COUNT(k_song); ++i) if (k_song[i].song == song) S.song = (int8_t)i;
    if (S.song < 0) return;
    S.tempo = 0x200;
    S.from[0] = S.from[1] = NONE;
    for (int i = 0; i < TRACKS; ++i) {
        S.t[i].at = (uint16_t)word(s_base + 2u * (unsigned)i);
        S.t[i].key = NONE;
        S.t[i].hold = 0xFF;
    }
    if (getenv("MM6_MUSIC_DEBUG")) fprintf(stderr, "[music] frame %u MM7 song %d\n", (unsigned)cyc_ring_frame, song);
}
void mm6_music7_pause(int on) { S.paused = on != 0; }
void mm6_music7_fade(void) { if (S.song >= 0 && !S.fade) S.fade = 1; }

/* ---- a track's events up to its next note or rest */
static void events(Track *t)
{
    for (int guard = 0; t->at && guard < 4096; ++guard) {
        const unsigned p = t->at, op = byte(p), a = byte(p + 1);
        if (op >= 0x20) {
            unsigned len = 192u >> (7 - (op >> 5));
            if (t->att & 0x20) len = len * 2 / 3;
            if (t->dot) len = len * 3 / 2;
            t->dot = 0;
            t->at = (uint16_t)(p + 1);
            t->wait = (uint16_t)len;
            const int slur = t->att & 0x40, was = t->tied && t->key != NONE;
            if (op & 0x1F) {
                const int key = t->octave * 12 + (t->att & 8 ? 24 : 0) + (int)(op & 0x1F) - 1 + t->move + S.move;
                t->key = (uint8_t)(key < 0 ? 0 : key > 127 ? 127 : key);
                t->gate = (uint16_t)(slur ? len : len * t->hold / 256 + 1);
                if (!was) t->age = 0;
                t->off = 0;
            } else t->gate = 0;
            t->tied = slur && (op & 0x1F);
            return;
        }
        t->at = (uint16_t)(p + 2);                       /* (most have one byte) */
        switch (op) {
        case 0x00: t->att ^= 0x20; t->at = (uint16_t)(p + 1); break;
        case 0x01: t->att ^= 0x40; t->at = (uint16_t)(p + 1); break;
        case 0x02: t->dot = 1; t->at = (uint16_t)(p + 1); break;
        case 0x03: t->att ^= 0x08; t->at = (uint16_t)(p + 1); break;
        case 0x04: t->att = a & 0x68; break;
        case 0x05: S.tempo = (uint16_t)word(p + 1); t->at = (uint16_t)(p + 3); break;
        case 0x06: t->hold = (uint8_t)a; break;
        case 0x07: t->vol = (uint8_t)(a & 0x7F); break;
        case 0x08: t->prog = (uint8_t)a; break;
        case 0x09: t->octave = a & 7; break;
        case 0x0A: S.move = (int8_t)a; break;
        case 0x0B: t->move = (int8_t)a; break;
        case 0x0C: case 0x0D: case 0x18: case 0x19: case 0x1C: case 0x1D: break;   /* tuning, slide, pan, main volume, echo, release: the NES sounds have their own */
        case 0x0E: case 0x0F: case 0x10: case 0x11: {    /* back to an earlier place, a times */
            uint8_t *n = &t->rep[op - 0x0E];
            const int again = *n ? --*n != 0 : (*n = (uint8_t)a) != 0;
            t->at = (uint16_t)(again ? word(p + 2) : p + 4);
            break;
        }
        case 0x12: case 0x13: case 0x14: case 0x15: {    /* the last time: on to another place */
            uint8_t *n = &t->rep[op - 0x12];
            t->at = (uint16_t)(p + 4);
            if (*n == 1) { *n = 0; t->att = a & 0x68; t->at = (uint16_t)word(p + 2); }
            break;
        }
        case 0x16: t->at = (uint16_t)word(p + 1); break;
        case 0x1A: if (!a) t->vib = (uint8_t)byte(p + 2); t->at = (uint16_t)(p + 3); break;
        case 0x1B: t->at = (uint16_t)(p + 3); break;
        default: t->at = 0; break;                       /* $17, its end */
        }
    }
    t->at = 0;
    t->gate = 0;
}
static void tick(void)
{
    int on = 0;
    for (int i = 0; i < TRACKS; ++i) {
        Track *t = &S.t[i];
        if (t->gate) --t->gate;
        if (t->wait) --t->wait;
        if (!t->wait && t->at) events(t);
        on |= t->wait != 0;
    }
    if (!on) S.over = 1;
}

/* ---- the channels */
static void out(uint16_t addr, unsigned v, int force)
{
    const unsigned i = addr - 0x4000u;
    if (!force && S.known[i] && S.reg[i] == (uint8_t)v) return;
    S.known[i] = 1; S.reg[i] = (uint8_t)v;
    if (s_writes < 64) { s_write[s_writes].cycle = (uint32_t)(s_writes * 8); s_write[s_writes].addr = addr; s_write[s_writes++].value = (uint8_t)v; }
}
static unsigned loud(unsigned level, unsigned vol)
{
    unsigned v = (level * vol + 60) / 120;
    if (v > 15) v = 15;
    if (level && vol && !v) v = 1;
    return S.fade ? v * (unsigned)(FADE - S.fade) / FADE : v;
}
static unsigned tone_level(const Track *t, const Tone *k)
{
    unsigned v = t->age >= k->decay ? k->hold : k->start - (unsigned)(k->start - k->hold) * t->age / k->decay;
    if (!t->gate) v = t->off >= k->release ? 0 : v * (unsigned)(k->release - t->off) / (k->release + 1u);
    return t->key == NONE ? 0 : loud(v, t->vol);
}
static const Tone *tone_of(int prog) { int i = 0; while (i < COUNT(k_tone) - 1 && k_tone[i].prog != prog) ++i; return &k_tone[i]; }
static int period(double key, double step) { return (int)lrint(1789772.7 / (step * 440.0 * pow(2.0, (key - 69.0) / 12.0)) - 1.0); }
static int is_drum(int prog) { for (int i = 0; i < COUNT(k_drum); ++i) if (k_drum[i].prog == prog) return 1; return 0; }
static int choose(const int8_t *list, int n, int not)   /* a held note first, else one dying away; no drums */
{
    int fading = -1;
    for (int i = 0; i < n && list[i] >= 0; ++i) {
        const Track *t = &S.t[list[i]];
        if (list[i] == not || is_drum(t->prog) || !tone_level(t, tone_of(t->prog))) continue;
        if (t->gate) return list[i];
        if (fading < 0) fading = list[i];
    }
    return fading;
}
static void pulse(int c, int track)
{
    const uint16_t r = (uint16_t)(0x4000 + 4 * c);
    if (track < 0) { out(r, 0x30, 0); S.from[c] = NONE; return; }
    const Track *t = &S.t[track];
    const Tone *k = tone_of(t->prog);
    double key = t->key;
    while (key < 34) key += 12;                          /* a pulse's lowest note */
    if (t->vib && t->age > 14) key += 0.09 * (t->vib > 4 ? 4 : t->vib) * sin((t->age - 14) * 0.62);
    const int p = period(key, 16);
    const int fresh = S.from[c] != track || !t->age;
    out(r, (unsigned)k->duty << 6 | 0x30 | tone_level(t, k), 0);
    out((uint16_t)(r + 1), 0x08, 0);
    out((uint16_t)(r + 2), (unsigned)p & 0xFF, 0);
    out((uint16_t)(r + 3), (unsigned)p >> 8 | 0xF8, fresh);
    S.from[c] = (uint8_t)track;
}
static void channels(void)
{
    const Song *s = &k_song[S.song];
    out(0x4015, 0x0F, 0);
    const int lead = choose(s->p1, COUNT(s->p1), -1);
    pulse(0, lead);
    pulse(1, choose(s->p2, COUNT(s->p2), lead));

    const Track *b = &S.t[s->tri];
    if (b->key != NONE && b->gate && b->vol && S.fade < FADE / 2) {
        const int p = period(b->key < 48 ? b->key + 12 : b->key, 32);   /* its bass an octave up: a triangle has little to hear below that */
        out(0x4008, 0xFF, 0);
        out(0x400A, (unsigned)p & 0xFF, 0);
        out(0x400B, (unsigned)p >> 8 | 0xF8, !b->age);
    } else if (!S.known[8] || S.reg[8] != 0x80) { out(0x4008, 0x80, 1); out(0x400B, 0xF8, 1); }

    unsigned vol = 0, per = 0;
    for (int i = 0; i < 2; ++i) {                        /* the loudest of the drums */
        const Track *t = &S.t[s->noise[i]];
        for (int j = 0; j < COUNT(k_drum); ++j) {
            const Drum *d = &k_drum[j];
            if (d->prog != t->prog || t->key == NONE || t->age >= d->len) continue;
            const unsigned v = loud(d->vol * (unsigned)(d->len - t->age) / d->len, t->vol);
            if (v > vol) { vol = v; per = t->age ? d->period : d->first; }
        }
    }
    out(0x400C, 0x30 | vol, 0);
    if (vol) out(0x400E, per, 0);
    out(0x400F, 0xF8, 0);
}
void mm6_music7_frame(uint8_t audible)
{
    if (S.song < 0 || !mm6_music7_ready() || !find(k_song[S.song].song)) return;
    if (!s_voice && !(s_voice = cyc_apu_voice_new(RATE, no_sample, NULL))) return;
    s_writes = 0;
    if (!S.paused) {
        for (int i = 0; i < TRACKS; ++i) {
            Track *t = &S.t[i];
            if (t->age < 0xFFFF) ++t->age;
            if (!t->gate && t->off < 0xFFFF) ++t->off;
        }
        S.ticks += S.tempo * 266u;                       /* tempo / 256 ticks each 16 ms, in our frames of 16.64 */
        for (; S.ticks >= 0x10000u; S.ticks -= 0x10000u) tick();
        channels();
    }
    cyc_apu_voice_run(s_voice, s_write, s_writes, FRAME_CYCLES, S.paused ? 0 : audible);
    if (S.fade && !S.paused && ++S.fade >= FADE) mm6_music7_stop();
    else if (S.over && !S.paused && ++S.over > 60) mm6_music7_stop();
    if (S.song < 0) cyc_apu_voice_run(s_voice, NULL, 0, 1, 0);
}
void mm6_music7_mix(int16_t *out_, size_t count)
{
    int16_t tmp[1024];
    while (s_voice && count) {
        const size_t n = count < 1024 ? count : 1024, got = cyc_apu_voice_read(s_voice, tmp, n);
        for (size_t i = 0; i < got; ++i) {
            const int v = out_[i] + tmp[i];
            out_[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        if (got < n) break;
        out_ += n; count -= n;
    }
}

/* ---- savestate: empty while nothing plays */
static int ss_get(uint8_t *o, int cap)
{
    if (S.song < 0) return 0;
    const size_t vs = s_voice ? cyc_apu_voice_state_size() : 0;
    if (cap < (int)(sizeof S + vs)) return -1;
    memcpy(o, &S, sizeof S);
    if (vs && !cyc_apu_voice_state_get(s_voice, o + sizeof S, vs)) return -1;
    return (int)(sizeof S + vs);
}
static int ss_valid(const uint8_t *in, int len)
{
    return !len || (in && (len == (int)sizeof S || len == (int)(sizeof S + cyc_apu_voice_state_size())));
}
static int ss_set(const uint8_t *in, int len)
{
    if (!ss_valid(in, len)) return 0;
    mm6_music7_stop();
    if (!len || !mm6_music7_ready()) return 1;
    memcpy(&S, in, sizeof S);
    if (S.song < 0 || S.song >= COUNT(k_song) || S.fade > FADE) { mm6_music7_stop(); return 0; }
    if (len > (int)sizeof S && (s_voice || (s_voice = cyc_apu_voice_new(RATE, no_sample, NULL)))) return cyc_apu_voice_state_set(s_voice, in + sizeof S, (size_t)len - sizeof S);
    return 1;
}
void mm6_music7_register(void)
{
    mm6_music7_stop();
    nes_mod_register_presentation_savestate_hook("mm6.music7", ss_get, ss_set);
    nes_mod_register_savestate_validator("mm6.music7", ss_valid);
}
