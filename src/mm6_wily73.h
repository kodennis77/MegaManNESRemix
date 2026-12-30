/* [MM7] Wily's castle, stage 3 (mm6_enemies7x.c includes it). Measured in the running original; what is ours is said where it is.
 * Its liquids and the crab machine are Burst Man's: mm6_liquid7.c, mm6_burst7.h (stage RAM 4) */
/* The platforms over the spikes: one waits until he stands on it, then flies right with him, half a pixel a frame, while it counts 4, 3, 2, 1, 0
 * (50 frames each), and bursts */
static void ai_scoot(Obj *o)
{
    enum { DIGIT = 50, SETTLE = 2 };
    const int32_t x0 = o->x, y0 = o->y;
    const int ride = en_rider(o), t = o->timer;
    int f = 0;
    o->right = 0;
    if (!o->phase && ride) { o->phase = 1; SOUND(0x25); }
    if (o->phase) {
        const int n = (t - SETTLE) / DIGIT, b = t & 7;   /* the flame: small 3 frames, none, big 3, none */
        if (n > 4) { o->fate = 3; SOUND(0x35); return; }
        f = t < SETTLE ? 1 : 2 + 3 * n + (b < 3 ? 1 : b == 3 || b == 7 ? 0 : 2);
        o->x += 0x80; o->timer = t + 1;
        if (t > SETTLE && (t - SETTLE) % DIGIT == 0) SOUND(0x25);
    }
    en_hold(o, f);
    en_oneway(o);
    en_carry(o, ride, x0, y0);
}
static int wily73_build(int s)
{
    if (!place(s, T_CRAB, 0, LQ_CRAB3, 192, 164) || !need(s, T_RAFT, LQ_CRAB3)) return 0;
    s_last = 1;
    const int ok = mask_build(s);
    s_last = 0;
    return ok;
}
