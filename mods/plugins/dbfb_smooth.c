/* Dragon Ball - Final Bout (Europe, SLES-03735): 50 pictures a second in fights.
 *
 * Package: mods/preloaded/packages/dbfb.smooth, off by default. A fight is one function (FIGHT_PICTURE,
 * overlay MENU/STEP40.BIN) called in a loop: display, one step of the fight, drawing, wait for 2 VBlanks,
 * pads. 25 steps and 25 pictures a second. The game counts movement and time per step, so a shorter wait
 * alone would make the fight run twice as fast.
 *
 * This mod keeps the steps and calls the drawing twice per step, one VBlank each:
 *   call A  display, step k, drawing (added picture),  1 VBlank
 *   call B  display, NO step, drawing (stock picture), 1 VBlank, pads
 * The game already has a branch that draws without a step (its own slow motion, never switched on in the
 * European disc as far as seen); call B takes it.
 *
 * What the stock game does once per step must still be done once:
 *   - the test of hits between two attacks runs inside the drawing: skipped in A, done in B;
 *   - the pads are read at the end of B only, on the same VBlank as in the stock game;
 *   - the pause button is looked at in A only (the pads have not been read again in B);
 *   - counters moved by the display are put back in B, those moved by the drawing are put back in A.
 * Paused, or when the step ended the fight, the call is left as the stock game has it.
 *
 * Two drawings do not fit in the time of one on the original processor, so the mod opens the title's
 * guest_cycle_scale gate during a call and shuts it before the game waits: the PsyQ wait gives up after a
 * number of loops, and must loop at the original speed.
 *
 * The added picture is drawn half-way between step k-1 and step k: camera, sky and the parts of both
 * fighters are placed there before the drawing and put back after it, so the game never sees them. Not when
 * the camera cuts or a fighter jumps to another place. Effect models (balls of energy, rings) too. Left at 25 a
 * second for now: flat effects, trails, moving parts of the stages. "still" shows step k in both pictures, to test the timing alone.
 *
 * "sixty" (DEVELOPMENT, A/B test): the added pictures are placed for a 60 Hz screen. The step keeps its 2 VBlanks
 * of 50 Hz. One picture of 60 Hz lasts 5/6 VBlank, so a step of 12/6 holds 2 or 3 of them (12 in 5 steps), each
 * drawn where the fight is at that moment, all without waiting, then the stock drawing, shown only when a refresh
 * falls exactly on the step. The runtime shows each at its own moment (psx_mod_present_display_at). */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu_state.h"
#include "mod_plugins.h"

#define ID "dbfb.smooth"

enum {
    OVERLAY = 0x8003DEF0u, FIGHT = 9u,      /* first word of the loaded overlay */
    SITE_BEGIN = 0x80054690u, WORD_BEGIN = 0x27BDFF60u,     /* the fight's picture function */
    SITE_STEP = 0x800548ECu, WORD_STEP = 0x14620212u,       /* bne v1,v0: no step when they differ */
    SITE_DRAW = 0x80055138u, WORD_DRAW = 0x3C048008u,       /* drawing, with or without a step */
    SITE_DRAWN = 0x80055660u, WORD_DRAWN = 0x0C00FEA4u,     /* jal end of picture */
    SITE_VSYNC = 0x8001BBD4u, WORD_VSYNC = 0x3C028003u,     /* PsyQ VSync(a0) */
    RA_VSYNC = 0x8003FAC8u,                 /* called by the end of picture, to wait */
    FN_HITS = 0x8006E508u,                  /* hits between two attacks */
    FN_PAUSE = 0x80069F10u,                 /* pause button and menu */
    FN_PADS = 0x8003FC40u, RA_PADS = 0x8003FC0Cu,
    PHASE = 0x800A84BCu, PHASE_FIGHT = 2u,  /* which function the loop calls */
    RUNNING = 0x800A84C0u,                  /* 0: the loop ends */
    PAUSED = 0x800A84C4u,
    CAMERA = 0x800A9B44u,                   /* pointer */
    VBLANKS = 0x8002D81Cu,                  /* PsyQ's count */
    RANDOM = 0x8000854Cu,                   /* rand() of OpenBIOS */
    STEP_VBLANKS = 2u
};

typedef struct Range { uint32_t address, words; } Range;

/* Moved before the step, by the display and the loop: put back in B. */
static const Range DISPLAY[] = {
    { 0x800A8850u, 1 },                     /* pictures */
    { 0x800A9B4Cu, 1 },                     /* turns of the loop */
    { 0x800730A4u, 2 },                     /* sliding life bars */
    { 0x80072374u, 1 },                     /* blinking, and its flag for each fighter */
    { 0x8007263Cu, 1 }, { 0x800726B8u, 1 },
};
/* Moved by the drawing: put back in A. */
static const Range DRAWING[] = {
    { RANDOM, 1 },
    { 0x800730B4u, 1 },                     /* shadows */
    { 0x8007E304u, 16 },                    /* effect models: blinking */
    { 0x8007EC44u, 82 },                    /* flat effects: counters, records; slow motion */
    { 0x800A85ECu, 46 },                    /* trails */
    { 0x800A8708u, 3 },                     /* sky */
    { 0x800A8778u, 42 },                    /* stage animations, flash */
    { 0x800A8A38u, 1 },
    { 0x800A8B04u, 3 },                     /* turning sky */
    { 0x800A8C6Cu, 1 },
    { 0x800A9A14u, 1 },
    { 0x800A9ADCu, 6 },
};
enum { DISPLAY_WORDS = 7, DRAWING_WORDS = 203 };
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static uint32_t s_display[DISPLAY_WORDS], s_drawing[DRAWING_WORDS];
static int s_pair;          /* 0: call as in the stock game; 1: call A; 2: call B; 3: one more added picture, no step */
static int s_b_next;        /* A was drawn: the next call is B */
static uint32_t s_begun;    /* VBlank at which this step began */
enum { SIXTHS = 6, REFRESH = 5, STEP = 12, BEHIND = 9 };  /* in 1/6 VBlank; BEHIND: how late every picture is shown */
static int s_sixty, s_now, s_rest, s_no, s_at = REFRESH, s_moment_set[2];
static uint32_t s_moment[2], s_sixty_count[2];  /* of the picture being drawn, of the one now shown; shown, refused */
static double s_part = 0.5; /* where the added picture is, from step k-1 (0) to step k (1) */
static uint32_t s_count[5]; /* steps, pictures, pairs, steps left as they are, pairs over 2 VBlanks */

/* DEVELOPMENT: state of the fight at every step, buttons by step number, whole RAM at one step, and the words an
 * added drawing changes, with the mod's work off or on in the same run. */
enum { LOG_STEPS = 4096, LOG_FIELDS = 9, DRIVE_MAX = 8192, RAM_WORDS = 0x200000 / 4 };
static uint32_t s_log[LOG_STEPS][LOG_FIELDS];
static uint32_t s_logged, s_drive[DRIVE_MAX], s_drive_steps, s_drive_at, s_keep_at;
static uint32_t s_ram[2][RAM_WORDS], s_before[RAM_WORDS];
static uint16_t s_changed[RAM_WORDS];
static int s_off, s_driving, s_watch;

static uint32_t rd(uint32_t a) { return psx_mod_read_word(a); }

/* ---- Half-way positions. The game uses Sony's GS library: a MATRIX is 9 half words (4096 = 1), then the
 * place in 3 words; a GsCOORDINATE2 is a mark (0: compute again), its MATRIX relative to its parent, the
 * computed one, and the parent at +72. */
enum {
    VIEW = 0x8003BDC8u, VIEW_COPY = 0x8003B870u,    /* camera matrix */
    PARTS_1 = 0x80079174u, PARTS_2 = 0x80079DF4u, PARTS = 30u, PART_WORDS = 20u,
    PARENT = 18u,                                   /* word of the record */
    EFFECTS = 0x8007C6E4u, EFFECT_COUNT = 60u, EFFECT_WORDS = EFFECT_COUNT * PART_WORDS,    /* effect models, same records */
    SHOWN = 0x8007C234u, SHOWN_WORDS = 5u,          /* GsDOBJ5 of each effect: attribute (bit 31: hidden), place, model */
    SKY_X = 0x800A9A20u, SKY_MAP = 0x801B0004u,     /* scroll; columns of 32 pixels in the low byte */
    SKY_FIRST = 0x800A870Cu, SKY_WORDS = 25u,       /* gradients: X, Y, colour of each corner */
    SKY_Y = 0x800A9A18u                             /* X, Y of the panorama */
};
static const uint8_t SKY_CORNERS[] = { 0, 2, 4, 6, 9, 11, 13, 15, 18, 20, 22, 24 };
typedef struct Places {
    uint32_t view[8], copy[8], parts[2][PARTS * PART_WORDS], sky[SKY_WORDS], sky_y, sky_x;
    uint32_t effects[EFFECT_WORDS], shown[EFFECT_COUNT * SHOWN_WORDS];     /* shown: never written back */
} Places;
static Places s_was, s_is;
static int s_was_good, s_half, s_still;
static uint32_t s_half_count[3];    /* half-way, camera cuts, fighters left at step k */
static uint32_t s_effect_count[2];  /* effects moved, left at step k */
static int s_effects_off;           /* DEVELOPMENT: as in 0.3.0 */
static double s_most[2];            /* DEVELOPMENT: the largest turn (cosine) and move of the camera so far */

static void words_in(uint32_t a, uint32_t* to, uint32_t n) { for (uint32_t i = 0; i < n; ++i) to[i] = rd(a + 4u * i); }
static void words_out(uint32_t a, const uint32_t* from, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) if (rd(a + 4u * i) != from[i]) psx_mod_write_word(a + 4u * i, from[i]);
}

static void places_in(Places* p)
{
    words_in(VIEW, p->view, 8); words_in(VIEW_COPY, p->copy, 8);
    words_in(PARTS_1, p->parts[0], PARTS * PART_WORDS); words_in(PARTS_2, p->parts[1], PARTS * PART_WORDS);
    words_in(SKY_FIRST, p->sky, SKY_WORDS);
    p->sky_y = rd(SKY_Y); p->sky_x = rd(SKY_X);
    words_in(EFFECTS, p->effects, EFFECT_WORDS); words_in(SHOWN, p->shown, EFFECT_COUNT * SHOWN_WORDS);
}

static void places_out(const Places* p)
{
    words_out(VIEW, p->view, 8); words_out(VIEW_COPY, p->copy, 8);
    words_out(PARTS_1, p->parts[0], PARTS * PART_WORDS); words_out(PARTS_2, p->parts[1], PARTS * PART_WORDS);
    words_out(SKY_FIRST, p->sky, SKY_WORDS);
    words_out(SKY_Y, &p->sky_y, 1); words_out(SKY_X, &p->sky_x, 1);
    words_out(EFFECTS, p->effects, EFFECT_WORDS);
}

/* Three directions and their lengths: the lines of a MATRIX, or its columns. */
static int directions(const uint32_t* w, int columns, double d[3][3], double length[3])
{
    for (int i = 0; i < 9; ++i) {
        const double v = (int16_t)(w[i / 2] >> (i & 1 ? 16 : 0)) / 4096.0;
        if (columns) d[i % 3][i / 3] = v; else d[i / 3][i % 3] = v;
    }
    for (int i = 0; i < 3; ++i) {
        length[i] = sqrt(d[i][0] * d[i][0] + d[i][1] * d[i][1] + d[i][2] * d[i][2]);
        if (length[i] < 1.0 / 64.0) return 0;
        for (int k = 0; k < 3; ++k) d[i][k] /= length[i];
    }
    return 1;
}

/* The rotation half-way between two: their mean, made square again (Newton). 0: more than a quarter turn. */
static int half_turn(double a[3][3], double b[3][3], double m[3][3])
{
    double same = 0;
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k) { same += a[i][k] * b[i][k]; m[i][k] = a[i][k] + (b[i][k] - a[i][k]) * s_part; }
    if (same < 1.0) return 0;               /* 1 + 2 cos(angle) */
    for (int turn = 0; turn < 8; ++turn) {
        double s[3][3], n[3][3];
        for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k)
            s[i][k] = m[i][0] * m[k][0] + m[i][1] * m[k][1] + m[i][2] * m[k][2];
        for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k)
            n[i][k] = 1.5 * m[i][k] - 0.5 * (s[i][0] * m[0][k] + s[i][1] * m[1][k] + s[i][2] * m[2][k]);
        memcpy(m, n, sizeof n);
    }
    return 1;
}

static void matrix_words(double d[3][3], const double length[3], int columns, uint32_t* w)
{
    for (int i = 0; i < 9; ++i) {
        const int line = columns ? i % 3 : i / 3, place = columns ? i / 3 : i % 3;
        double v = floor(d[line][place] * length[line] * 4096.0 + 0.5);
        v = v > 32767.0 ? 32767.0 : v < -32768.0 ? -32768.0 : v;
        const uint32_t h = (uint16_t)(int16_t)v, up = i & 1 ? 16u : 0u;
        w[i / 2] = (w[i / 2] & ~(0xFFFFu << up)) | h << up;
    }
}

/* The camera turns about its own place. 0: a cut. */
static int half_view(const uint32_t* was, const uint32_t* is, uint32_t* to)
{
    double a[3][3], b[3][3], m[3][3], la[3], lb[3], l[3], ea[3] = { 0 }, eb[3] = { 0 }, move = 0, far = 0, same = 0;
    if (!directions(was, 0, a, la) || !directions(is, 0, b, lb)) return 0;
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k) {
        ea[k] -= a[i][k] * (int32_t)was[5 + i] / la[i];
        eb[k] -= b[i][k] * (int32_t)is[5 + i] / lb[i];
        same += a[i][k] * b[i][k];
    }
    const uint32_t c = rd(CAMERA);
    for (int k = 0; k < 3; ++k) {
        const double d = (double)(int32_t)rd(c + 80u + 4u * (uint32_t)k) - (int32_t)rd(c + 92u + 4u * (uint32_t)k);
        move += (eb[k] - ea[k]) * (eb[k] - ea[k]); far += d * d;
    }
    same = (same - 1.0) / 2.0; move = far > 0 ? sqrt(move / far) : 1.0;
    /* A cut: more than 25 degrees, or a move of half the distance to what it looks at. TO MEASURE. */
    if (same < 0.906 || move > 0.5 || !half_turn(a, b, m)) return 0;
    if (same < s_most[0]) s_most[0] = same;
    if (move > s_most[1]) s_most[1] = move;
    memcpy(to, is, 8 * sizeof *to);
    for (int i = 0; i < 3; ++i) {
        double along = 0;
        for (int k = 0; k < 3; ++k) along += m[i][k] * (ea[k] + (eb[k] - ea[k]) * s_part);
        l[i] = la[i] + (lb[i] - la[i]) * s_part;
        to[5 + i] = (uint32_t)(int32_t)floor(0.5 - l[i] * along);
    }
    matrix_words(m, l, 0, to);
    return 1;
}

static uint32_t half_y(uint32_t was, uint32_t is)
{
    const int a = (int16_t)(was >> 16), b = (int16_t)(is >> 16);
    return (is & 0xFFFFu) | (uint32_t)(uint16_t)(int16_t)floor(a + (b - a) * s_part) << 16;
}

/* One record, relative to its parent: a part of a body or an effect. 0: it went to another place, further than `far`. */
static int half_place(const uint32_t* was, const uint32_t* is, uint32_t* to, double far)
{
    double a[3][3], b[3][3], m[3][3], la[3], lb[3], move = 0;
    if (was[PARENT] != is[PARENT] || !memcmp(was + 1, is + 1, 8 * sizeof *is)) return 1;
    for (int k = 6; k < 9; ++k) { const double d = (double)(int32_t)is[k] - (int32_t)was[k]; move += d * d; }
    if (move > far * far) return 0;
    for (int k = 6; k < 9; ++k)
        to[k] = (uint32_t)(int32_t)floor((int32_t)was[k] + ((double)(int32_t)is[k] - (int32_t)was[k]) * s_part);
    if (!directions(was + 1, 1, a, la) || !directions(is + 1, 1, b, lb) || !half_turn(a, b, m)) return 1;
    for (int i = 0; i < 3; ++i) la[i] += (lb[i] - la[i]) * s_part;
    matrix_words(m, la, 1, to + 1);
    return 1;
}

/* Parts are placed relative to their parent, so limbs stay whole. 0: this fighter went to another place. */
static int half_parts(const uint32_t* was, const uint32_t* is, uint32_t* to)
{
    memcpy(to, is, PARTS * PART_WORDS * sizeof *to);
    for (uint32_t p = 0; p < PARTS; ++p, was += PART_WORDS, is += PART_WORDS, to += PART_WORDS) {
        to[0] = 0;
        if (!half_place(was, is, to, 1500.0)) return 0;     /* TO MEASURE */
    }
    return 1;
}

/* A ball of energy goes 180 to 260 a step, straight. A record is used again by the next effect: only one that shows
 * the same model at both steps is moved, and not when it jumps. An effect held by a fighter follows in any case:
 * its place is computed again now, and once more for the stock picture. */
static void half_effects(uint32_t* to)
{
    for (uint32_t e = 0; e < EFFECT_COUNT; ++e, to += PART_WORDS) {
        const uint32_t *a = s_was.shown + e * SHOWN_WORDS, *b = s_is.shown + e * SHOWN_WORDS;
        to[0] = 0;
        if (s_effects_off || (a[0] | b[0]) >> 31 || !b[2] || a[2] != b[2]) continue;
        const uint32_t *was = s_was.effects + e * PART_WORDS, *is = s_is.effects + e * PART_WORDS;
        if (!memcmp(was + 1, is + 1, 8 * sizeof *is)) continue;
        ++s_effect_count[!half_place(was, is, to, 1024.0)];
    }
}

/* Before the added drawing. What it changes is put back by places_out(&s_is). */
static void half_way(void)
{
    static Places h;
    places_in(&s_is);
    s_half = 0;
    if (s_still || !s_was_good) return;
    h = s_is;
    if (!half_view(s_was.view, s_is.view, h.view)) { ++s_half_count[1]; return; }
    memcpy(h.copy, h.view, sizeof h.copy);
    for (int f = 0; f < 2; ++f)
        if (!half_parts(s_was.parts[f], s_is.parts[f], h.parts[f])) {
            memcpy(h.parts[f], s_is.parts[f], sizeof h.parts[f]);
            ++s_half_count[2];
        }
    for (unsigned i = 0; i < sizeof SKY_CORNERS; ++i)
        h.sky[SKY_CORNERS[i]] = half_y(s_was.sky[SKY_CORNERS[i]], s_is.sky[SKY_CORNERS[i]]);
    h.sky_y = half_y(s_was.sky_y, s_is.sky_y);
    const int width = (int)(rd(SKY_MAP) & 255u) * 32, x = (int16_t)s_is.sky_x;
    int turn = x - (int16_t)s_was.sky_x;
    if (width) {
        if (turn > width / 2) turn -= width; else if (turn < -width / 2) turn += width;
        h.sky_x = (s_is.sky_x & 0xFFFF0000u) | (uint16_t)(((x - (int)(turn * (1.0 - s_part))) % width + width) % width);
    }
    half_effects(h.effects);
    places_out(&h);
    s_half = 1;
    ++s_half_count[0];
}
static int in_fight(void) { return rd(OVERLAY) == FIGHT; }

static void keep(const Range* r, uint32_t n, uint32_t* to)
{
    for (uint32_t k = 0; k < n; ++k)
        for (uint32_t i = 0; i < r[k].words; ++i) *to++ = rd(r[k].address + 4u * i);
}

static void put_back(const Range* r, uint32_t n, const uint32_t* from)
{
    for (uint32_t k = 0; k < n; ++k)
        for (uint32_t i = 0; i < r[k].words; ++i, ++from) {
            const uint32_t a = r[k].address + 4u * i;
            if (rd(a) != *from) psx_mod_write_word(a, *from);
        }
}

static uint32_t sum(uint32_t h, uint32_t a, uint32_t words)
{
    for (uint32_t i = 0; i < words; ++i) h = (h ^ rd(a + 4u * i)) * 16777619u;
    return h;
}

static int drive_buttons(int player, PSXModControllerState* pad)
{
    if (!s_driving) return 0;
    const uint32_t both = s_drive_at < s_drive_steps ? s_drive[s_drive_at] : 0xFFFFFFFFu;
    pad->buttons = player ? both >> 16 : both & 0xFFFFu;
    pad->lx = pad->ly = pad->rx = pad->ry = 0x80u;
    pad->analog = 0;
    return 1;
}
static int drive_1(PSXModControllerState* pad) { return drive_buttons(0, pad); }
static int drive_2(PSXModControllerState* pad) { return drive_buttons(1, pad); }

/* The state each step starts from. */
static void log_step(void)
{
    if (s_driving && ++s_drive_at == s_keep_at)
        for (uint32_t i = 0; i < RAM_WORDS; ++i) s_ram[!s_off][i] = rd(0x80000000u + 4u * i);
    if (s_logged >= LOG_STEPS) return;
    uint32_t* l = s_log[s_logged++];
    const uint32_t seed = 2166136261u, one = rd(0x800A84DCu), two = rd(0x800A84E0u);
    l[0] = rd(VBLANKS);
    l[1] = sum(seed, one, 400);             /* fighter 1: pose, animation */
    l[2] = sum(seed, two, 400);
    l[3] = sum(seed, 0x80072634u, 62);      /* both: position, life, energy, flags */
    l[4] = sum(seed, 0x800A9DD8u, 96);      /* camera */
    l[5] = seed;                            /* parts of the bodies, without the mark at +0 */
    for (uint32_t i = 0; i < 30; ++i) {
        l[5] = sum(l[5], 0x80079174u + 80u * i + 4u, 19);
        l[5] = sum(l[5], 0x80079DF4u + 80u * i + 4u, 19);
    }
    l[6] = rd(RANDOM);
    l[7] = rd(PAUSED) << 16 | rd(PHASE);
    l[8] = 0;                               /* VBlanks at which its pictures were shown */
}

static void begin(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    if (!in_fight()) return;
    if (!s_off && s_b_next) {
        s_pair = s_now && s_at < STEP ? 3 : 2;
        s_b_next = 0;
        keep(DISPLAY, COUNT(DISPLAY), s_display);
        s_display[1] -= 1u;                 /* the loop has already counted this turn */
        psx_mod_set_guest_cycle_scale_gate(1);
        return;
    }
    s_pair = 0;
    if (s_was_good) places_in(&s_was);      /* step k-1, exactly */
    s_begun = rd(VBLANKS);
    /* The runtime could not place a picture (another renderer, 16:9, fast forward): 50 for 20 seconds, then ask again.
       A first refusal may be the moment only (a save state has just been loaded): ask again after 5 steps. */
    s_now = s_sixty && !s_rest;
    if (s_rest) --s_rest;
    ++s_count[0];
    log_step();
    if (s_off) return;
    psx_mod_set_guest_cycle_scale_gate(rd(PAUSED) == 0);
}

static void step(struct CPUState* cpu, uint32_t address)
{
    (void)address;
    if (s_off || s_pair < 2 || !in_fight()) return;
    put_back(DISPLAY, COUNT(DISPLAY), s_display);
    cpu->gpr[2] = cpu->gpr[3] + 1u;
}

/* The moment of the picture about to be drawn. */
static void moment(void)
{
    s_moment[0] = s_begun * SIXTHS + (uint32_t)s_at + BEHIND;
    s_moment_set[0] = 1;
    s_at += REFRESH;
}

static void draw(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    s_moment_set[0] = 0;
    if (s_off || !in_fight()) return;
    if (s_pair == 2) {
        if (s_now && s_at == STEP) moment();
        if (s_now) s_at -= STEP;          /* the first refresh of the next step */
        return;
    }
    if (s_pair != 3 && (rd(PAUSED) != 0 || rd(RUNNING) == 0 || (rd(PHASE) & 0xFFFFu) != PHASE_FIGHT || rd(VBLANKS) != s_begun)) {
        ++s_count[3];                       /* no second call, or no time for it: the stock picture */
        return;
    }
    if (s_pair != 3) s_pair = 1;
    s_part = 0.5;
    if (s_now) { s_part = s_at / (double)STEP; moment(); }
    keep(DRAWING, COUNT(DRAWING), s_drawing);
    if (s_watch) for (uint32_t i = 0; i < RAM_WORDS; ++i) s_before[i] = rd(0x80000000u + 4u * i);
    half_way();
}

static void drawn(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    if (!in_fight()) return;
    ++s_count[1];
    s_was_good = 1;
    if (!s_off) psx_mod_set_guest_cycle_scale_gate(0);
    if (s_pair != 1 && s_pair != 3) return;
    put_back(DRAWING, COUNT(DRAWING), s_drawing);
    if (s_half) places_out(&s_is);
    s_half = 0;
    if (s_watch) for (uint32_t i = 0; i < RAM_WORDS; ++i) if (s_before[i] != rd(0x80000000u + 4u * i)) ++s_changed[i];
    s_b_next = 1;
    ++s_count[2];
}

static void vsync(struct CPUState* cpu, uint32_t address)
{
    (void)address;
    if (!in_fight()) s_was_good = 0;
    if (cpu->gpr[31] != RA_VSYNC || !in_fight()) return;
    if (s_logged) s_log[s_logged - 1][8] = s_log[s_logged - 1][8] << 8 | ((rd(VBLANKS) - s_log[s_logged - 1][0]) & 255u);
    if (s_off || s_pair == 0) return;
    if (s_pair == 2 && rd(VBLANKS) - s_begun >= STEP_VBLANKS) ++s_count[4];
    if (s_now) { if (s_pair != 2) cpu->gpr[4] = 1; return; }      /* no wait; the last one waits as the stock game */
    cpu->gpr[4] = 0;                        /* the next VBlank */
}

static int hits(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    return !s_off && (s_pair == 1 || s_pair == 3) && in_fight();
}

static int pause_button(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    return !s_off && s_pair >= 2 && in_fight();
}

static int pads(struct CPUState* cpu, uint32_t address)
{
    (void)address;
    if (cpu->gpr[31] != RA_PADS || !in_fight()) return 0;
    /* The end of picture has just shown the picture of the call before, and sent this one's drawing. */
    if (s_moment_set[1]) {
        const int refused = !psx_mod_present_display_at((int32_t)(s_moment[1] - (rd(VBLANKS) + 1u) * SIXTHS) * 65536 / SIXTHS);
        ++s_sixty_count[refused];
        if (refused) s_rest = s_no ? 500 : 5;
        s_no = refused;
    }
    s_moment[1] = s_moment[0]; s_moment_set[1] = s_moment_set[0]; s_moment_set[0] = 0;
    if (!s_off && (s_pair == 1 || s_pair == 3)) return 1;
    s_pair = 0;                             /* the step is over */
    return 0;
}

static void forget(void)
{
    s_pair = s_b_next = s_was_good = s_half = s_moment_set[0] = s_moment_set[1] = s_rest = s_no = 0; s_at = REFRESH;
    psx_mod_set_guest_cycle_scale_gate(0);
}

static int stats(const char* args, char* reply, int cap)
{
    int k = 0, one = 1;
    if (!args) args = "";
    if (!strcmp(args, "watch")) { memset(s_changed, 0, sizeof s_changed); s_watch = 1; }
    if (!strcmp(args, "off") || !strcmp(args, "on")) { s_off = args[1] == 'f'; forget(); }
    if (!strcmp(args, "still") || !strcmp(args, "half")) { s_still = args[0] == 's'; forget(); }
    if (!strcmp(args, "sixty") || !strcmp(args, "fifty")) { s_sixty = args[0] == 's'; forget(); }
    if (!strcmp(args, "effects 25") || !strcmp(args, "effects 60")) { s_effects_off = args[8] == '2'; forget(); }
    if (!strcmp(args, "clear")) {
        s_effect_count[0] = s_effect_count[1] = 0;
        s_sixty_count[0] = s_sixty_count[1] = 0;
        s_logged = 0; memset(s_count, 0, sizeof s_count);
        memset(s_half_count, 0, sizeof s_half_count); s_most[0] = 1; s_most[1] = 0;
    }
    if (!strncmp(args, "drive", 5)) {       /* "drive": forget; "drive <pad 2 << 16 | pad 1> <steps> ...": add */
        const char* q = args + 5;
        if (!*q) {
            s_drive_steps = 0; s_driving = 0;
            psx_mod_set_controller_source(0, 0); psx_mod_set_controller_source(1, 0);
        }
        while (*q) {
            char* e;
            const uint32_t buttons = (uint32_t)strtoul(q, &e, 0);
            if (e == q) break;
            uint32_t n = (uint32_t)strtoul(e, &e, 0);
            for (; n && s_drive_steps < DRIVE_MAX; --n) s_drive[s_drive_steps++] = buttons;
            q = e;
        }
    }
    if (!strncmp(args, "go", 2)) {          /* "go <step>": start at step 0, keep the RAM at that step */
        s_drive_at = 0;
        s_keep_at = (uint32_t)strtoul(args + 2, 0, 0);
        s_driving = psx_mod_set_controller_source(0, drive_1) && psx_mod_set_controller_source(1, drive_2);
        snprintf(reply, (size_t)cap, "{\"driving\":%d,\"steps\":%u}", s_driving, s_drive_steps);
        return 0;
    }
    if (!strncmp(args, "ram", 3) || !strncmp(args, "changed", 7)) {     /* "ram <word>": the next words that differ */
        const int ram = args[0] == 'r';
        k = snprintf(reply, (size_t)cap, "{\"words\":[");
        for (uint32_t i = (uint32_t)strtoul(args + (ram ? 3 : 7), 0, 0); i < RAM_WORDS && k < cap - 60; ++i) {
            if (ram ? s_ram[0][i] == s_ram[1][i] : !s_changed[i]) continue;
            k += snprintf(reply + k, (size_t)(cap - k), "%s[%u,%u,%u]", one ? "" : ",", i,
                          ram ? s_ram[0][i] : s_changed[i], ram ? s_ram[1][i] : 0u);
            one = 0;
        }
        snprintf(reply + k, (size_t)(cap - k), "]}");
        return 0;
    }
    if (!strncmp(args, "log", 3)) {
        k = snprintf(reply, (size_t)cap, "{\"n\":%u,\"log\":[", s_logged);
        for (uint32_t i = (uint32_t)strtoul(args + 3, 0, 0); i < s_logged && k < cap - 120; ++i, one = 0) {
            k += snprintf(reply + k, (size_t)(cap - k), "%s[", one ? "" : ",");
            for (int f = 0; f < LOG_FIELDS; ++f) k += snprintf(reply + k, (size_t)(cap - k), "%s%u", f ? "," : "", s_log[i][f]);
            k += snprintf(reply + k, (size_t)(cap - k), "]");
        }
        snprintf(reply + k, (size_t)(cap - k), "]}");
        return 0;
    }
    snprintf(reply, (size_t)cap, "{\"off\":%d,\"steps\":%u,\"pictures\":%u,\"pairs\":%u,\"left\":%u,\"late\":%u,\"scale\":%u,"
             "\"half\":%u,\"cuts\":%u,\"jumps\":%u,\"turn_cos\":%.4f,\"move\":%.3f,"
             "\"sixty\":%d,\"placed\":%u,\"refused\":%u,\"effects\":%u,\"effects_left\":%u}",
             s_off, s_count[0], s_count[1], s_count[2], s_count[3], s_count[4], psx_mod_guest_cycle_scale(),
             s_half_count[0], s_half_count[1], s_half_count[2], s_most[0], s_most[1], s_sixty, s_sixty_count[0], s_sixty_count[1],
             s_effect_count[0], s_effect_count[1]);
    return 0;
}

static void smooth_activate(void)
{
    memset(s_count, 0, sizeof s_count);
    const char* sixty = getenv("DBFB_SIXTY");   /* DEVELOPMENT: 0 = 50 pictures, for a recording */
    s_sixty = !sixty || *sixty != '0';
    const char* effects = getenv("DBFB_EFFECTS");   /* DEVELOPMENT: 25 = effects as in 0.3.0 */
    s_effects_off = effects && *effects == '2';
    if (s_sixty) psx_mod_use_timed_pictures();
    forget();
    psx_mod_set_function_replacement(FN_HITS, hits);
    psx_mod_set_function_replacement(FN_PAUSE, pause_button);
    psx_mod_set_function_replacement(FN_PADS, pads);
}

PSX_MOD_CONSTRUCTOR(dbfb_smooth_register)
{
    psx_mod_register_activation_plugin(ID, smooth_activate);
    psx_mod_register_savestate_plugin(ID, forget);
    psx_mod_register_instruction_plugin(ID, SITE_BEGIN, WORD_BEGIN, begin);
    psx_mod_register_instruction_plugin(ID, SITE_STEP, WORD_STEP, step);
    psx_mod_register_instruction_plugin(ID, SITE_DRAW, WORD_DRAW, draw);
    psx_mod_register_instruction_plugin(ID, SITE_DRAWN, WORD_DRAWN, drawn);
    psx_mod_register_instruction_plugin(ID, SITE_VSYNC, WORD_VSYNC, vsync);
    psx_mod_register_command("dbfb_smooth_stats", stats);
}
