/*
 * hud.h - text and HUD on background 0.
 *
 * Text uses tonc's tile-map text (txt_init_se / se_puts / se_clrs) in
 * screenblock 31. Each FONT_* value is the screen-entry base for a text
 * style: its upper four bits select the palette bank that holds the style's
 * colors. se_clrs() erases a string by writing blank entries over it.
 */

#ifndef LVR_HUD_H
#define LVR_HUD_H

#include <tonc.h>

/* Colors (BGR555). */
#define COLOR_BLUE 0x7E22
#define COLOR_ORANGE 0x015F
#define COLOR_RED 0x2C1F
#define COLOR_GREEN 0x2260
#define COLOR_BLACK 0x0000
#define COLOR_WHITE 0x7FFF
#define COLOR_GRAY 0x6739
#define COLOR_PURPLE 0x7C16
#define COLOR_HAZEL 0x0193

/* Font bit-unpack offsets for txt_init_se(): plain, or with a drop shadow. */
#define FONT_REGULAR 0x0E
#define FONT_SHADOW 0xEE

/* Text styles: text color, then shadow color. */
#define FONT_PURPLE_HAZEL 0x5000
#define FONT_GRAY 0x6000
#define FONT_BLUE_BLUE 0x7000
#define FONT_RED_RED 0x8000
#define FONT_BLACK 0x9000
#define FONT_BLUE_ORANGE 0xC000   /* player 1 score */
#define FONT_RED_GREEN 0xD000     /* player 2 score */
#define FONT_WHITE_BLACK 0xE000
#define FONT_BLACK_WHITE 0xF000

/* One txt_init_se() call: a text style and the colors/unpack mode it uses. */
typedef struct {
    u16 style;
    u32 colors;   /* text color | shadow color << 16 */
    u32 unpack;   /* FONT_REGULAR or FONT_SHADOW */
} FontSetup;

#define FONT_SETUP(style, color, shadow, unpack) {(style), (u32)(color) | ((u32)(shadow) << 16), (unpack)}

/*
 * Run txt_init_se() for each entry, in order. Each call unpacks the whole font
 * again, so the unpack mode of the *last* entry decides the glyph tiles.
 */
void hud_load_fonts(const FontSetup *fonts, int count);

/* Font sets used by more than one scene. */
extern const FontSetup menuFonts[3];    /* title-style menus: BLUE_BLUE, RED_RED, BLACK */
extern const FontSetup levelFonts[4];   /* levels: BLUE_ORANGE, RED_GREEN, WHITE_BLACK, BLACK_WHITE */

/*
 * Like se_puts() / se_clrs(), but characters outside the 32x32 text map are
 * skipped. (se_puts() does not clip: text past the right edge wraps into the
 * next row, and text at x < 0 lands in memory before the map.) A newline
 * goes back to the starting column on the next row, as in se_puts().
 */
void text_puts_clipped(int x, int y, const char *str, u16 font);
void text_clrs_clipped(int x, int y, const char *str, u16 font);

/* Score style for a player. */
static inline u16 hud_player_font(int player)
{
    return player == 0 ? FONT_BLUE_ORANGE : FONT_RED_GREEN;
}

/* Erase a player's score text at (x, y) and format the new one ("L  3").
 * It is drawn by hud_draw_scores() later in the frame. */
void hud_set_score(int player, int y, int value);

/* Draw both scores at row y. A flashing score blinks black/white on every
 * eighth frame. */
void hud_draw_scores(int y, bool lapisFlash, bool rubyFlash);

#endif
