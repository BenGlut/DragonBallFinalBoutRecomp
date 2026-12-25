/* Dragon Ball - Final Bout (Europe, SLES-03735) widescreen as a trusted static plugin.
 *
 * Package: mods/preloaded/packages/dbfb.widescreen. Activation selects the host display aspect; the
 * framework's native-wide path renders the wider view. Only the fights are wide: they run from the
 * overlay MENU/STEP40.BIN, whose first word (at 0x8003DEF0) is 9.
 *
 * The packet work below (HUD to the edges, sky and floor over the full width) is ported from the
 * widescreen mod of the USA project, DragonBallGTFinalBoutRecomp, src/mods/final_bout_widescreen.c
 * (https://github.com/mstan/DragonBallGTFinalBoutRecomp), Copyright (c) 2026 Matthew Stanley, under the
 * PolyForm Noncommercial License 1.0.0 with its additional permissions (PERMISSIONS.md there).
 * Changed here: every address and guard word is the European disc's. The code is the same, moved:
 * SLES_037.35 by -0x18 (its data by -0xB0), STEP40.BIN by +0xC, its tables and data by -0x1C8.
 *
 * All changes are renderer tags: neither the game's packets nor its 3D math are changed. */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cpu_state.h"
#include "gpu.h"
#include "mod_plugins.h"

enum { OVERLAY = 0x8003DEF0u, FIGHT = 9 };

static int fight_scene(void) { return psx_mod_read_word(OVERLAY) == FIGHT; }

/* The PsyQ DMA-list submit, before it writes DMA2 MADR and CHCR; a0 = the list. */
#define WS_SUBMIT 0x80028CD0u
#define WS_HUD_BASE 0x8007284Cu
#define WS_HUD_STRIDE 0x30Cu
#define WS_WALK_LIMIT 16384u
#define WS_SKY_MAX_ROWS 11u
#define WS_SKY_MAX_PRIMITIVES (WS_SKY_MAX_ROWS * 18u)
#define WS_SKY_MAX_GRADIENTS 3u

static int combat_layout_matches(void) {
    return psx_mod_display_width() == 512u &&
        psx_mod_read_word(0x80053FCCu) == 0x2610284Cu &&
        psx_mod_read_word(0x8005402Cu) == 0x2606030Cu &&
        psx_mod_read_word(0x8006A370u) == 0x27BDFFC8u &&
        psx_mod_read_word(0x8006AA54u) == 0x8C4284C4u;
}

static int hud_anchor(uint32_t packet, uint32_t words, uint32_t opcode,
                      int *anchor) {
    uint32_t role = (packet - WS_HUD_BASE) % WS_HUD_STRIDE;
    /* 8006A370..8006AA48 initializes these exact packet starts; the
     * 8006AED8 submitter uses the same offsets. Never classify packet interiors
     * or accept another command shape merely because it is inside the bank. */
    if (words == 4u && (opcode & 0xFCu) == 0x64u) {
        switch (role) {
        case 0x08u: case 0x1Cu: /* VS / PAUSE */
            *anchor = 0; return 1;
        case 0x30u: case 0xBCu: case 0xD0u: case 0x10Cu: case 0x120u:
        case 0x44u: case 0xE4u: case 0xF8u: case 0x134u: case 0x148u:
        case 0x58u: case 0x6Cu: case 0x80u: case 0x94u: case 0xA8u:
            break;
        default: return 0;
        }
    } else if (words == 8u && (opcode & 0xFDu) == 0x38u) {
        switch (role) {
        case 0x15Cu: case 0x180u: case 0x1A4u: case 0x1C8u:
        case 0x27Cu: case 0x2A0u:
        case 0x1ECu: case 0x210u: case 0x234u: case 0x258u:
        case 0x2C4u: case 0x2E8u:
            break;
        default: return 0;
        }
    } else return 0;
    /* Preserve the observed signed-X rule for all qualified noncentre fields.
     * Dynamic status producers can change sides; hidden +512 fields must stay
     * beyond the right reveal even when their usual player role is left. */
    *anchor = (int16_t)psx_mod_read_half(packet + 8u) < 0 ? -1 : 1;
    return 1;
}

static int gradient_spans_sky(uint32_t packet, uint32_t words, uint32_t opcode) {
    if (words != 8u || opcode != 0x38u) return 0;
    /* The two G4s span the whole authored sky/floor. Do not stretch geometry
     * sharing a pool. The order of the two edges is free: when the camera
     * climbs, the lower edge passes above the upper one (stages 2 and 7). */
    return (int16_t)psx_mod_read_half(packet + 8u) == -256 &&
        (int16_t)psx_mod_read_half(packet + 16u) == 256 &&
        (int16_t)psx_mod_read_half(packet + 24u) == -256 &&
        (int16_t)psx_mod_read_half(packet + 32u) == 256 &&
        (int16_t)psx_mod_read_half(packet + 10u) ==
            (int16_t)psx_mod_read_half(packet + 18u) &&
        (int16_t)psx_mod_read_half(packet + 26u) ==
            (int16_t)psx_mod_read_half(packet + 34u) &&
        psx_mod_read_word(packet + 20u) == psx_mod_read_word(packet + 28u);
}

static int gradient_shape_matches(uint32_t packet, uint32_t words, uint32_t opcode) {
    /* Equal colours across each horizontal edge. */
    return gradient_spans_sky(packet, words, opcode) &&
        (psx_mod_read_word(packet + 4u) & 0xFFFFFFu) ==
            (psx_mod_read_word(packet + 12u) & 0xFFFFFFu);
}

static int is_gradient(uint32_t packet, uint32_t words, uint32_t opcode) {
    if (packet != 0x801D0000u && packet != 0x801D0024u &&
        packet != 0x801D3000u && packet != 0x801D3024u) return 0;
    return gradient_shape_matches(packet, words, opcode);
}

/* Stage 5 disables its panorama, so there is no sky composite from which to
 * discover these two gradients. Pause/result glyphs and the E1+TILE filter
 * precede them in the pool. Prove the serialized pair and its OT links at the
 * submitted position rather than assuming the first allocation in either bank.
 * Camera/flash updates may already have changed the live source descriptors. */
static int tag_standalone_gradients(uint32_t second) {
    uint32_t bank, first, terminal;
    if (second >= 0x801D0000u && second < 0x801D3000u) bank = 0x801D0000u;
    else if (second >= 0x801D3000u && second < 0x801D6000u) bank = 0x801D3000u;
    else return 0;
    if ((second & 3u) || second < bank + 36u ||
        second > bank + 0x3000u - 36u) return 0;
    first = second - 36u;
    if ((psx_mod_read_half(0x8003BBCAu) >> 8) != 5u ||
        psx_mod_read_word(0x801B0004u) != 0x20200210u ||
        psx_mod_read_word(0x801B1004u) != 0x01020002u ||
        psx_mod_read_word(0x800A9A14u) != 0x80000000u ||
        /* Stage count, source base/stride, OT bucket and G4 serializer. */
        psx_mod_read_word(0x8006F550u) != 0x01010200u ||
        psx_mod_read_word(0x8004B878u) != 0x26318704u ||
        psx_mod_read_word(0x8004B89Cu) != 0x0C008554u ||
        psx_mod_read_word(0x8004B8C4u) != 0x26310024u ||
        psx_mod_read_word(0x800555F0u) != 0x240503FFu ||
        psx_mod_read_word(0x80055608u) != 0x0C012DFBu ||
        psx_mod_read_word(0x80021568u) != 0x8D020004u ||
        psx_mod_read_word(0x800216F4u) != 0x0C00852Fu) return 0;
    terminal = bank == 0x801D0000u ? 0x001DFFF8u : 0x001E1FF8u;
    if (psx_mod_read_word(first) != (0x08000000u | terminal) ||
        psx_mod_read_word(second) != (0x08000000u | (first & 0xFFFFFFu)) ||
        !gradient_shape_matches(first, 8u, psx_mod_read_word(first + 4u) >> 24) ||
        !gradient_shape_matches(second, 8u, psx_mod_read_word(second + 4u) >> 24) ||
        (int16_t)psx_mod_read_half(first + 10u) != -128 ||
        (int16_t)psx_mod_read_half(second + 26u) != 128 ||
        (psx_mod_read_word(first + 20u) & 0xFFFFFFu) !=
            (psx_mod_read_word(second + 4u) & 0xFFFFFFu)) return 0;
    /* The live walk reaches the second allocation first. Its checked link
     * leads directly to the first, proving both belong to this submission. */
    gpu_ws_tag_background_prim(first);
    gpu_ws_tag_background_prim(second);
    psx_mod_counter_add("dbfb.ws.standalone_gradient", 2u);
    return 1;
}

/* 8004D540 submits the stage panorama object through 80020C24. The HAIKEI
 * resources contain these exact map/atlas header pairs, all with 32px tiles.
 * 8004C250..384 copies their dimensions/pointers into the panorama object.
 * Earlier effects share the packet pool, so discover the completed composite
 * from its contents and links rather than assuming it starts at the pool base.
 * Unknown object/map layouts retain the original presentation. */
typedef struct {
    uint32_t columns, rows, atlas_entries, gradients, alternate_ot, blend;
} SkyLayout;

static int sky_layout_matches(SkyLayout *layout) {
    static const uint32_t resource_headers[11][3] = {
        /* Stage IDs follow the HAIKEI LBAs at 800545D8, stride 20.
         * Each entry: map dimensions, atlas metadata/count, resource flags. */
        {0x20200320u, 0x06080030u, 0u},
        {0x20200620u, 0x03200060u, 0xC0000000u},
        {0x20200420u, 0x04200080u, 0xC0000000u},
        {0x20200210u, 0x01020002u, 0xC0000000u},
        {0x20200B20u, 0x03200060u, 0xC0000000u},
        {0x20200210u, 0x01020002u, 0xC0000000u},
        {0x20200B18u, 0x07100070u, 0xC0000000u},
        {0x20200B18u, 0x07100070u, 0xC0000000u},
        {0x20200320u, 0x06080030u, 0u},
        {0x20200720u, 0x03200060u, 0xC0000000u},
        {0x20200220u, 0x01240024u, 0xC0000000u}
    };
    static const uint32_t gradient_counts[11] = {
        1u, 0u, 1u, 1u, 0u, 2u, 1u, 1u, 1u, 0u, 3u
    };
    uint32_t stage = psx_mod_read_half(0x8003BBCAu) >> 8;
    uint32_t map_header = psx_mod_read_word(0x801B0004u);
    uint32_t atlas_header = psx_mod_read_word(0x801B1004u);
    uint32_t height;
    if (psx_mod_read_word(0x8004D540u) != 0x0C008309u ||
        psx_mod_read_word(0x8004C254u) != 0x34631008u ||
        psx_mod_read_word(0x8004C25Cu) != 0x34420008u ||
        psx_mod_read_word(0x80020C24u) != 0x27BDFF58u ||
        psx_mod_read_word(0x80020C68u) != 0x8DE90014u ||
        /* 8004B864 selects the G4 count; 8004D52C selects stage 3's OT. */
        psx_mod_read_word(0x8004B864u) != 0x9022F54Cu ||
        psx_mod_read_word(0x8004D52Cu) != 0x10620002u ||
        psx_mod_read_word(0x8006F54Cu) != 0x01010001u ||
        psx_mod_read_word(0x8006F550u) != 0x01010200u ||
        psx_mod_read_half(0x8006F554u) != 0x0001u ||
        (psx_mod_read_half(0x8006F556u) & 255u) != 3u ||
        /* Stage 3 blends its panorama over a sunset: flag 30 of the object. */
        stage >= 11u ||
        psx_mod_read_word(0x800A9A14u) != (stage == 3u ? 0x40000000u : 0u) ||
        psx_mod_read_word(0x800A9A24u) != 0x00808080u ||
        psx_mod_read_word(0x800A9A28u) != 0x800A9A38u ||
        psx_mod_read_word(0x800A9A30u) != 0x10001000u ||
        psx_mod_read_half(0x800A9A22u) != 0u ||
        psx_mod_read_word(0x800A9A40u) != 0x801B1008u ||
        psx_mod_read_word(0x800A9A44u) != 0x801B0008u ||
        (int16_t)psx_mod_read_half(0x800A9A18u) +
            (int16_t)psx_mod_read_half(0x8003BB9Au) != 0) return 0;
    if (map_header != resource_headers[stage][0] ||
        atlas_header != resource_headers[stage][1] ||
        psx_mod_read_word(0x801B0000u) != (resource_headers[stage][2] | 0x23u) ||
        psx_mod_read_word(0x801B1000u) != (resource_headers[stage][2] | 0x322u))
        return 0;
    layout->columns = map_header & 255u;
    layout->rows = (map_header >> 8) & 255u;
    layout->atlas_entries = atlas_header & 0xFFFFu;
    layout->gradients = gradient_counts[stage];
    layout->alternate_ot = stage == 3u;
    layout->blend = stage == 3u ? 0x02000000u : 0u; /* GP0 semi-transparency */
    height = layout->rows * 32u;
    return psx_mod_read_word(0x800A9A1Cu) == ((height << 16) | 512u) &&
        psx_mod_read_word(0x800A9A2Cu) == (((height / 2u) << 16) | 256u) &&
        psx_mod_read_word(0x800A9A38u) == ((layout->columns << 16) | 0x2020u) &&
        psx_mod_read_word(0x800A9A3Cu) == layout->rows;
}

static int sky_source(const SkyLayout *layout, uint32_t row, uint32_t column,
                      uint32_t *uv, uint32_t *draw_mode) {
    uint32_t index = psx_mod_read_half(0x801B0008u +
                                     (row * layout->columns + column) * 2u);
    uint32_t flags = psx_mod_read_word(0x800A9A14u);
    /* Follow this object's map, not merely any tile sharing its atlas.
     * Bound the map index by this resource's actual source atlas count. */
    if (index >= layout->atlas_entries) return 0;
    *uv = psx_mod_read_word(0x801B1008u + index * 8u);
    *draw_mode = 0xE1000200u | ((flags >> 17) & 0x180u) |
        ((flags >> 23) & 0x60u) |
        ((psx_mod_read_word(0x801B100Cu + index * 8u) >> 16) & 0x1Fu);
    return 1;
}

static int sky_sprite_matches(uint32_t packet, uint32_t next, int x, int y,
                              uint32_t width, uint32_t uv,
                              uint32_t draw_mode, uint32_t blend) {
    return psx_mod_read_word(packet) == (0x05000000u | next) &&
        psx_mod_read_word(packet + 4u) == draw_mode &&
        psx_mod_read_word(packet + 8u) == (0x64808080u | blend) &&
        (int16_t)psx_mod_read_half(packet + 12u) == x &&
        (int16_t)psx_mod_read_half(packet + 14u) == y &&
        psx_mod_read_word(packet + 16u) == uv &&
        psx_mod_read_word(packet + 20u) == (0x00200000u | width);
}

static int sky_edge_matches(uint32_t packet, int y, uint32_t uv,
                            uint32_t draw_mode, uint32_t blend) {
    uint32_t bottom_uv = (uv & 255u) | (((uv + 0x2000u) & 0xFF00u));
    /* 80021004..80021188: an odd source X emits a one-pixel FT4 strip
     * before the even-width SPRT. UV2/3 upper halves are unwritten padding. */
    return psx_mod_read_word(packet) ==
            (0x09000000u | ((packet + 40u) & 0xFFFFFFu)) &&
        psx_mod_read_word(packet + 4u) == (0x2C808080u | blend) &&
        (int16_t)psx_mod_read_half(packet + 8u) == -256 &&
        (int16_t)psx_mod_read_half(packet + 10u) == y &&
        psx_mod_read_word(packet + 12u) == uv &&
        (int16_t)psx_mod_read_half(packet + 16u) == -255 &&
        (int16_t)psx_mod_read_half(packet + 18u) == y &&
        psx_mod_read_half(packet + 20u) == (uv & 0xFFFFu) &&
        psx_mod_read_half(packet + 22u) == (draw_mode & 0x1FFu) &&
        (int16_t)psx_mod_read_half(packet + 24u) == -256 &&
        (int16_t)psx_mod_read_half(packet + 26u) == y + 32 &&
        psx_mod_read_half(packet + 28u) == bottom_uv &&
        (int16_t)psx_mod_read_half(packet + 32u) == -255 &&
        (int16_t)psx_mod_read_half(packet + 34u) == y + 32 &&
        psx_mod_read_half(packet + 36u) == bottom_uv;
}

static int sky_composite_matches(const SkyLayout *layout,
                                 uint32_t first, uint32_t bank, int top,
                                 uint32_t scroll, uint32_t *primitives,
                                 uint32_t *primitive_count, uint32_t *gradients) {
    uint32_t packet = first, row, count = 0;
    for (row = 0; row < layout->rows; ++row) {
        int x = -256;
        int y = top + (int)row * 32;
        uint32_t column = scroll / 32u, crop = scroll % 32u, columns = 0;
        while (x < 256) {
            uint32_t uv, draw_mode, width = 32u - crop, next;
            if (columns == 17u || !sky_source(layout, row, column, &uv, &draw_mode))
                return 0;
            if (width > (uint32_t)(256 - x)) width = (uint32_t)(256 - x);
            if (!columns) {
                uv = (uv & 0xFFFFFF00u) | (((uv & 255u) + crop) & 255u);
                if (scroll & 1u) {
                    if (packet > bank + 0x3000u - 40u ||
                        count == WS_SKY_MAX_PRIMITIVES ||
                        !sky_edge_matches(packet, y, uv, draw_mode,
                                          layout->blend)) return 0;
                    primitives[count++] = packet;
                    packet += 40u;
                    ++x;
                    --width;
                }
                /* The producer rounds the first SPRT U to an even texel. */
                uv = (uv & 0xFFFFFF00u) | (((uv & 255u) + 1u) & 254u);
            }
            if (width) {
                if (packet > bank + 0x3000u - 24u ||
                    count == WS_SKY_MAX_PRIMITIVES) return 0;
                /* Last tile links back to the selected sky OT, not the G4s
                 * (which sort in another OT). Stage 3 uses the 1024-entry OT. */
                next = row + 1u == layout->rows && x + (int)width == 256
                    ? (layout->alternate_ot
                        ? (bank == 0x801D0000u ? 0x001DFFF8u : 0x001E1FF8u)
                        : (bank == 0x801D0000u ? 0x001E3000u : 0x001E4000u))
                    : ((packet + 24u) & 0xFFFFFFu);
                if (!sky_sprite_matches(packet, next, x, y, width, uv,
                                        draw_mode, layout->blend)) return 0;
                /* E1 precedes SPRT; the service adds four to this word. */
                primitives[count++] = packet + 4u;
                packet += 24u;
            }
            x += (int)width;
            ++columns;
            column = (column + 1u) % layout->columns;
            crop = 0;
        }
    }
    /* 800555D4/FC submit the panorama followed by 8004B7E0's G4s. The exact
     * stage table has zero G4s on stages 1/4/9; their next packets are effects,
     * not missing panorama pieces. Require every listed G4 before any tags.
     * A dynamically skipped G4 conservatively leaves the composite untagged. */
    for (row = 0; row < layout->gradients; ++row) {
        uint32_t words, opcode;
        if (packet > bank + 0x3000u - 36u) return 0;
        words = psx_mod_read_word(packet) >> 24;
        opcode = psx_mod_read_word(packet + 4u) >> 24;
        /* Stage 3's sunset also changes colour from left to right. */
        if (!(layout->blend ? gradient_spans_sky(packet, words, opcode)
                            : gradient_shape_matches(packet, words, opcode))) return 0;
        gradients[row] = packet;
        packet += 36u;
    }
    *primitive_count = count;
    return 1;
}

/* Stage 3's panorama is translucent, and the renderer stretches opaque sprites
 * only. Each of its rows is one tile set side by side, so the tile is repeated
 * in the side margins instead, from one whole tile a row: a second one would be
 * blended over the first. */
static int repeat_blended_rows(const SkyLayout *layout, const uint32_t *primitives,
                               uint32_t count) {
    uint32_t row, column, i, tagged = 0;
    int last_y = 0;
    for (row = 0; row < layout->rows; ++row)
        for (column = 1; column < layout->columns; ++column)
            if (psx_mod_read_half(0x801B0008u + (row * layout->columns + column) * 2u) !=
                psx_mod_read_half(0x801B0008u + row * layout->columns * 2u)) return 0;
    for (i = 0; i < count; ++i) {
        int y = (int16_t)psx_mod_read_half(primitives[i] + 10u);
        if (psx_mod_read_word(primitives[i] + 4u) >> 24 != 0x66u ||
            psx_mod_read_word(primitives[i] + 16u) != 0x00200020u ||
            (tagged && y == last_y)) continue;
        psx_mod_tag_widescreen_repeat_rect(primitives[i], 32);
        last_y = y;
        ++tagged;
    }
    return tagged == layout->rows;
}

static int tag_sky_composite(uint32_t first) {
    uint32_t bank, opcode, first_uv, column;
    uint32_t primitives[WS_SKY_MAX_PRIMITIVES];
    uint32_t gradients[WS_SKY_MAX_GRADIENTS];
    SkyLayout layout;
    int top;
    if (first >= 0x801D0000u && first < 0x801D3000u) bank = 0x801D0000u;
    else if (first >= 0x801D3000u && first < 0x801D6000u) bank = 0x801D3000u;
    else return 0;
    if ((first & 3u) || first > bank + 0x3000u - 24u) return 0;
    opcode = psx_mod_read_word(first + 4u) >> 24;
    if (opcode == 0xE1u) {
        if ((int16_t)psx_mod_read_half(first + 12u) != -256) return 0;
        first_uv = psx_mod_read_word(first + 16u);
        top = (int16_t)psx_mod_read_half(first + 14u);
    } else if ((opcode & 0xFDu) == 0x2Cu) {
        if ((int16_t)psx_mod_read_half(first + 8u) != -256) return 0;
        first_uv = psx_mod_read_word(first + 12u);
        top = (int16_t)psx_mod_read_half(first + 10u);
    } else return 0;
    if (!sky_layout_matches(&layout) ||
        top > 32767 - (int)(layout.rows * 32u)) return 0;
    /* PsyQ can queue the DMA submission while the next frame advances the
     * object's source X or camera Y. Recover submitted UV and Y from packets.
     * At most 32 row-zero map entries can supply a candidate; only a complete
     * resource-height match permits tags, including the crop-31 FT4-only edge. */
    for (column = 0; column < layout.columns; ++column) {
        uint32_t source_uv, draw_mode, crop, count, i;
        if (!sky_source(&layout, 0u, column, &source_uv, &draw_mode) ||
            (first_uv & 0xFFFFFF00u) != (source_uv & 0xFFFFFF00u)) continue;
        crop = ((first_uv & 255u) - (source_uv & 255u)) & 255u;
        if (crop >= 32u || (crop & 1u) != (opcode == 0xE1u ? 0u : 1u) ||
            !sky_composite_matches(&layout, first, bank, top, column * 32u + crop,
                                   primitives, &count, gradients)) continue;
        for (i = 0; i < layout.gradients; ++i)
            gpu_ws_tag_background_prim(gradients[i]);
        if (layout.blend) {
            if (!repeat_blended_rows(&layout, primitives, count))
                psx_mod_counter_add("dbfb.ws.sky_not_repeated", 1u);
        } else for (i = 0; i < count; ++i)
            gpu_ws_tag_background_prim(primitives[i]);
        psx_mod_counter_add("dbfb.ws.sky", count);
        psx_mod_counter_add("dbfb.ws.gradient", layout.gradients);
        return 1;
    }
    return 0;
}

static void tag_list(CPUState *cpu, uint32_t address) {
    uint32_t current = cpu->gpr[4] & 0x1FFFFFFFu;
    uint32_t visited;
    if (address != WS_SUBMIT || !fight_scene() || psx_mod_widescreen_view_x_margin() <= 0 ||
        !combat_layout_matches()) return;

    for (visited = 0; visited < WS_WALK_LIMIT; ++visited) {
        uint32_t packet, tag, words, opcode;
        int anchor;
        if ((current & 3u) || current > 0x1FFFFBu) break;
        packet = current | 0x80000000u;
        tag = psx_mod_read_word(packet);
        words = tag >> 24;
        if (words > (0x200000u - current - 4u) / 4u) break;
        opcode = words ? psx_mod_read_word(packet + 4u) >> 24 : 0;
        if (packet >= WS_HUD_BASE &&
            packet < WS_HUD_BASE + 2u * WS_HUD_STRIDE &&
            hud_anchor(packet, words, opcode, &anchor)) {
            psx_mod_anchor_hud_primitive(packet, anchor);
            psx_mod_counter_add("dbfb.ws.hud", 1u);
        } else if (is_gradient(packet, words, opcode)) {
            gpu_ws_tag_background_prim(packet);
            psx_mod_counter_add("dbfb.ws.gradient", 1u);
        } else if (words == 8u && opcode == 0x38u) {
            (void)tag_standalone_gradients(packet);
        } else if ((words == 5u && opcode == 0xE1u) ||
                   (words == 9u && (opcode & 0xFDu) == 0x2Cu)) {
            (void)tag_sky_composite(packet);
        }
        current = tag & 0xFFFFFFu;
        if (current == 0xFFFFFFu) break;
    }
    if (visited == WS_WALK_LIMIT)
        psx_mod_counter_add("dbfb.ws.walk_limit", 1u);
}

static void widescreen_activate(void)
{
    char value[16] = "16:9";
    psx_mod_current_option_value("aspect", value, sizeof value);
    psx_mod_set_fixed_display_aspect(16, 9);
    psx_mod_set_world_scene_predicate(fight_scene);
    if (strcmp(value, "fit") == 0) psx_mod_set_adaptive_display_aspect(21, 9);
}

static int widescreen_stats(const char* args, char* out, int cap)
{
    GpuWsTagStats background;                   /* refused: found by this mod, not widened by the renderer */
    (void)args;
    gpu_ws_get_tag_stats(0, &background);
    return snprintf(out, (size_t)cap, "{\"margin\":%d,\"fight\":%d,\"layout\":%d,\"width\":%u,\"stage\":%u,\"refused\":%llu}",
                    (int)psx_mod_widescreen_x_margin(), fight_scene(), fight_scene() && combat_layout_matches(),
                    (unsigned)psx_mod_display_width(), (unsigned)(psx_mod_read_half(0x8003BBCAu) >> 8),
                    (unsigned long long)background.tag_rejected) > 0;
}

PSX_MOD_CONSTRUCTOR(dbfb_widescreen_register)
{
    psx_mod_register_activation_plugin("dbfb.widescreen", widescreen_activate);
    psx_mod_register_function_entry_plugin("dbfb.widescreen", WS_SUBMIT, tag_list);
    psx_mod_register_command("dbfb_widescreen_stats", widescreen_stats);
}
