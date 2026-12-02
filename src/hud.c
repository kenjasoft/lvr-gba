/*
 * hud.c - text and HUD.
 */

#include <stdio.h>

#include "game.h"
#include "hud.h"

/* Score text positions. */
#define SCORE_X_LAPIS 48
#define SCORE_X_RUBY 160

const FontSetup menuFonts[3] = {
    FONT_SETUP(FONT_BLUE_BLUE, COLOR_BLUE, COLOR_BLUE, FONT_SHADOW),
    FONT_SETUP(FONT_RED_RED, COLOR_RED, COLOR_RED, FONT_SHADOW),
    FONT_SETUP(FONT_BLACK, COLOR_BLACK, 0, FONT_REGULAR),
};

const FontSetup levelFonts[4] = {
    FONT_SETUP(FONT_BLUE_ORANGE, COLOR_BLUE, COLOR_ORANGE, FONT_SHADOW),
    FONT_SETUP(FONT_RED_GREEN, COLOR_RED, COLOR_GREEN, FONT_SHADOW),
    FONT_SETUP(FONT_WHITE_BLACK, COLOR_WHITE, COLOR_BLACK, FONT_SHADOW),
    FONT_SETUP(FONT_BLACK_WHITE, COLOR_BLACK, COLOR_WHITE, FONT_SHADOW),
};

/*
 * Font tiles: tonc's txt_init_se() unpacks the 1bpp font into 4bpp tiles
 * one bit at a time (txt_bup_1toX). With base = the unpack mode, each set
 * bit becomes the 8-bit value base + 1 at its 4-bit pixel; the top half of
 * that value spills into the next pixel, which draws the drop shadow of
 * FONT_SHADOW (0xEE + 1 = 0xEF). A clear bit adds nothing. Every output
 * word depends on one font byte only, so a 256-entry table per mode gives
 * the same tiles much faster.
 */
static u32 fontLut[2][256];
static u32 fontLutBase[2] = {~0u, ~0u};

static const u32 *font_lut(u32 base)
{
    unsigned int slot = (base == FONT_SHADOW);
    if (fontLutBase[slot] != base) {
        for (u32 byte = 0; byte < 256; ++byte) {
            u32 word = 0;
            for (u32 bit = 0; bit < 8; ++bit)
                if (byte & (1u << bit)) word |= (base + 1) << (bit * 4);
            fontLut[slot][byte] = word;
        }
        fontLutBase[slot] = base;
    }
    return fontLut[slot];
}

/*
 * The original called txt_init_se(0, BG_CBB(3) | BG_SBB(31), ...) once per
 * style. Each call sets BG0CNT and the text map, sets the style's two
 * palette colors (4bpp: in the style's palette bank), and unpacks the whole
 * font into the same tiles, so only the last unpack survives. This sets
 * every style's colors and unpacks once. The result is the same; the load
 * is several frames shorter.
 */
void hud_load_fonts(const FontSetup *fonts, int count)
{
    REG_BG0CNT = BG_CBB(3) | BG_SBB(31);
    gptxt->dst0 = se_mem[31];
    for (int i = 0; i < count; ++i) {
        COLOR *palbank = pal_bg_bank[BFN_GET(fonts[i].style, SE_PALBANK)];
        palbank[(fonts[i].unpack + 1) & 15] = fonts[i].colors & 0xFFFF;
        palbank[(fonts[i].unpack >> 4) & 15] = fonts[i].colors >> 16;
    }

    const u32 *lut = font_lut(fonts[count - 1].unpack);
    const u8 *src = (const u8 *)toncfontTiles;
    u32 *dst = (u32 *)&tile_mem[3][0];
    for (unsigned int i = 0; i < toncfontTilesLen; ++i) dst[i] = lut[src[i]];
}

static void put_clipped(int x, int y, const char *str, u16 font, bool erase)
{
    int startCol = x >> 3, col = startCol, row = y >> 3;
    int c;

    while ((c = *str++) != 0) {
        if (c == '\n') {
            ++row;
            col = startCol;
            continue;
        }
        if (col >= 0 && col < 32 && row >= 0 && row < 32)
            gptxt->dst0[row * 32 + col] = erase ? font : gptxt->chars[c] + font;
        ++col;
    }
}

void text_puts_clipped(int x, int y, const char *str, u16 font)
{
    put_clipped(x, y, str, font, false);
}

void text_clrs_clipped(int x, int y, const char *str, u16 font)
{
    put_clipped(x, y, str, font, true);
}

void hud_set_score(int player, int y, int value)
{
    se_clrs(player == LAPIS ? SCORE_X_LAPIS : SCORE_X_RUBY, y, hudStrings[player], hud_player_font(player));
    siprintf(hudStrings[player], player == LAPIS ? "L%3d" : "R%3d", value);
}

void hud_draw_scores(int y, bool lapisFlash, bool rubyFlash)
{
    bool blink = ((frame & 7) == 0);

    se_puts(SCORE_X_LAPIS, y, hudStrings[LAPIS],
            lapisFlash ? (blink ? FONT_BLACK_WHITE : FONT_BLUE_ORANGE) : FONT_BLUE_ORANGE);
    se_puts(SCORE_X_RUBY, y, hudStrings[RUBY],
            rubyFlash ? (blink ? FONT_BLACK_WHITE : FONT_RED_GREEN) : FONT_RED_GREEN);
}
