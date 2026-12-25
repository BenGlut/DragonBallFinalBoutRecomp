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
 * NOT DONE YET: the added picture shows the same positions as the stock one. This build proves the timing. */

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
static int s_pair;          /* 0: call as in the stock game; 1: call A; 2: call B */
static int s_b_next;        /* A was drawn: the next call is B */
static uint32_t s_begun;    /* VBlank at which this step began */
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
        s_b_next = 0;
        s_pair = 2;
        keep(DISPLAY, COUNT(DISPLAY), s_display);
        s_display[1] -= 1u;                 /* the loop has already counted this turn */
        psx_mod_set_guest_cycle_scale_gate(1);
        return;
    }
    s_pair = 0;
    s_begun = rd(VBLANKS);
    ++s_count[0];
    log_step();
    if (s_off) return;
    psx_mod_set_guest_cycle_scale_gate(rd(PAUSED) == 0);
}

static void step(struct CPUState* cpu, uint32_t address)
{
    (void)address;
    if (s_off || s_pair != 2 || !in_fight()) return;
    put_back(DISPLAY, COUNT(DISPLAY), s_display);
    cpu->gpr[2] = cpu->gpr[3] + 1u;
}

static void draw(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    if (s_off || s_pair == 2 || !in_fight()) return;
    if (rd(PAUSED) != 0 || rd(RUNNING) == 0 || (rd(PHASE) & 0xFFFFu) != PHASE_FIGHT || rd(VBLANKS) != s_begun) {
        ++s_count[3];                       /* no second call, or no time for it: the stock picture */
        return;
    }
    s_pair = 1;
    keep(DRAWING, COUNT(DRAWING), s_drawing);
    if (s_watch) for (uint32_t i = 0; i < RAM_WORDS; ++i) s_before[i] = rd(0x80000000u + 4u * i);
}

static void drawn(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    if (!in_fight()) return;
    ++s_count[1];
    if (!s_off) psx_mod_set_guest_cycle_scale_gate(0);
    if (s_pair != 1) return;
    put_back(DRAWING, COUNT(DRAWING), s_drawing);
    if (s_watch) for (uint32_t i = 0; i < RAM_WORDS; ++i) if (s_before[i] != rd(0x80000000u + 4u * i)) ++s_changed[i];
    s_b_next = 1;
    ++s_count[2];
}

static void vsync(struct CPUState* cpu, uint32_t address)
{
    (void)address;
    if (cpu->gpr[31] != RA_VSYNC || !in_fight()) return;
    if (s_logged) s_log[s_logged - 1][8] = s_log[s_logged - 1][8] << 8 | ((rd(VBLANKS) - s_log[s_logged - 1][0]) & 255u);
    if (s_off || s_pair == 0) return;
    if (s_pair == 2 && rd(VBLANKS) - s_begun >= STEP_VBLANKS) ++s_count[4];
    cpu->gpr[4] = 0;                        /* the next VBlank */
}

static int hits(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    return !s_off && s_pair == 1 && in_fight();
}

static int pause_button(struct CPUState* cpu, uint32_t address)
{
    (void)cpu; (void)address;
    return !s_off && s_pair == 2 && in_fight();
}

static int pads(struct CPUState* cpu, uint32_t address)
{
    (void)address;
    if (cpu->gpr[31] != RA_PADS || !in_fight()) return 0;
    if (!s_off && s_pair == 1) return 1;
    s_pair = 0;                             /* the step is over */
    return 0;
}

static void forget(void)
{
    s_pair = s_b_next = 0;
    psx_mod_set_guest_cycle_scale_gate(0);
}

static int stats(const char* args, char* reply, int cap)
{
    int k = 0, one = 1;
    if (!args) args = "";
    if (!strcmp(args, "watch")) { memset(s_changed, 0, sizeof s_changed); s_watch = 1; }
    if (!strcmp(args, "off") || !strcmp(args, "on")) { s_off = args[1] == 'f'; forget(); }
    if (!strcmp(args, "clear")) { s_logged = 0; memset(s_count, 0, sizeof s_count); }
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
    snprintf(reply, (size_t)cap, "{\"off\":%d,\"steps\":%u,\"pictures\":%u,\"pairs\":%u,\"left\":%u,\"late\":%u,\"scale\":%u}",
             s_off, s_count[0], s_count[1], s_count[2], s_count[3], s_count[4], psx_mod_guest_cycle_scale());
    return 0;
}

static void smooth_activate(void)
{
    memset(s_count, 0, sizeof s_count);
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
