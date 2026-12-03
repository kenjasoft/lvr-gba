/*
 * title.c - the intro animation and the title screen.
 *
 * The intro (shown once at power-on) slides the "kenjasoft" logo in and out,
 * then the big "L v R" letters, and ends on the title screen. Later visits to the
 * title screen (titleScreen()) start directly on the finished layout.
 */

#include "../../data/gfx.h"
#include "../audio.h"
#include "../hud.h"
#include "menu.h"

/* 64x64 sprite tiles in titleScreenSpriteTiles. (The first 64x64 block held
 * the original "q" logo and is now empty.) */
#define L_TILE 128
#define R_TILE 256
#define V_TILE 384
#define LAPIS_WIN_TILE 512
#define RUBY_WIN_TILE 640

/* The "kenjasoft" logo: four 64x64 4bpp sprites side by side, one per 64-pixel
 * column of img/title-screen-logo.bmp (the image is 256 pixels wide, so the last
 * sprite runs past the right edge of the screen). Its tiles go right after the
 * 8bpp sprite tiles; its 16 colors go in OBJ palette bank 15, which the 8bpp
 * sprites do not use. */
#define LOGO_OBJ 0
#define LOGO_PARTS 4
#define LOGO_TILE (titleScreenSpriteTilesLen / 32)   /* in 4bpp tile units */
#define LOGO_PALBANK 15
#define LOGO_Y 52                 /* resting position */
#define LOGO_START_Y (LOGO_Y + 116)  /* below the screen: 29 steps of 4 pixels */
#define COPYRIGHT_Y 104

/* Letter positions on the finished title screen. */
#define LETTERS_Y 25
#define L_X 20
#define V_X 88
#define R_X 157
#define CHARACTERS_Y 96
#define LAPIS_X 0
#define RUBY_X 176

static const FontSetup titleFonts[4] = {
    FONT_SETUP(FONT_BLUE_BLUE, COLOR_BLUE, COLOR_BLUE, FONT_SHADOW),
    FONT_SETUP(FONT_RED_RED, COLOR_RED, COLOR_RED, FONT_SHADOW),
    FONT_SETUP(FONT_BLACK, COLOR_BLACK, 0, FONT_REGULAR),
    FONT_SETUP(FONT_GRAY, COLOR_GRAY, 0, FONT_REGULAR),
};

/* TOURNAMENT (option 0) and LEVEL SELECT (option 1). */
static const MenuLayout titleMenuLayout = {
    .leftX = {72, 64},
    .rightX = {160, 168},
    .y = {112, 128},
};

/* The instructions that scroll across the top row. */
typedef struct {
    int x;
    unsigned int which;   /* 0: "L/R to select", 1: "START to start" */
} ScrollText;

static const char *const instructions[2] = {"L/R to select", "START to start"};

static void scroll_text_init(ScrollText *s)
{
    s->x = -104;
    s->which = 0;
}

/* Move the text 8 pixels right. Call every 8th frame. */
static void scroll_text_step(ScrollText *s)
{
    text_clrs_clipped(s->x, 0, instructions[s->which], FONT_BLACK);
    s->x += 8;
    text_puts_clipped(s->x, 0, instructions[s->which], FONT_BLACK);
    if (s->x == 240) {
        if (s->which == 0) {
            s->which = 1;
            s->x = -112;
        } else {
            s->which = 0;
            s->x = -104;
        }
    }
}

static void load_title_graphics(void)
{
    VBlankIntrWait();
    memcpy32(pal_bg_mem, titleScreenBackgroundPal, titleScreenBackgroundPalLen / 4);
    memcpy32(&tile8_mem[0][0], titleScreenBackgroundTiles, titleScreenBackgroundTilesLen / 4);
    VBlankIntrWait();
    memcpy32(pal_obj_mem, titleScreenSpritePal, titleScreenSpritePalLen / 4);
    memcpy32(&tile8_mem[4][0], titleScreenSpriteTiles, titleScreenSpriteTilesLen / 4);
}

/* Only the intro shows the logo. */
static void load_logo_graphics(void)
{
    memcpy32(pal_obj_bank[LOGO_PALBANK], titleScreenLogoPal, titleScreenLogoPalLen / 4);
    memcpy32((TILE *)MEM_VRAM_OBJ + LOGO_TILE, titleScreenLogoTiles, titleScreenLogoTilesLen / 4);
}

static void set_logo_y(OBJ_ATTR *logo, unsigned int y)
{
    for (unsigned int i = 0; i < LOGO_PARTS; ++i) logo[i].attr0 = ATTR0_4BPP | OBJ_Y(y);
}

static void set_obj(OBJ_ATTR *obj, u16 attr0, u16 attr1, u16 attr2)
{
    obj->attr0 = attr0;
    obj->attr1 = attr1;
    obj->attr2 = attr2;
}

static void draw_title_menu_text(void)
{
    se_puts(80, 112, "TOURNAMENT", FONT_BLACK);
    se_puts(72, 128, "LEVEL SELECT", FONT_BLACK);
    se_puts(72, 152, "by kenjasoft", FONT_GRAY);
}

static int start_selected_mode(const Menu *menu)
{
    return menu->cursor == 0 ? tournament() : levelSelect();
}

int introTitleScreen(void)
{
    Menu menu;
    ScrollText scroll;

    load_title_graphics();
    load_logo_graphics();
    oam_init(oamBuffer, 128);

    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_OBJ | DCNT_OBJ_1D;
    REG_BG1CNT = BG_CBB(0) | BG_SBB(1) | BG_8BPP | BG_REG_32x32;
    hud_load_fonts(titleFonts, 4);

    menu_init(&menu, &titleMenuLayout);
    scroll_text_init(&scroll);

    OBJ_ATTR *logo = &oamBuffer[LOGO_OBJ];
    unsigned int logoY = LOGO_START_Y;
    for (unsigned int i = 0; i < LOGO_PARTS; ++i)
        set_obj(&logo[i], ATTR0_4BPP | OBJ_Y(logoY), OBJ_64 | OBJ_X(64 * i),
                ATTR2_PALBANK(LOGO_PALBANK) | (LOGO_TILE + 64 * i));

    OBJ_ATTR *l = &oamBuffer[LOGO_OBJ + LOGO_PARTS];
    unsigned int lX = 244;
    set_obj(l, ATTR0_8BPP + LETTERS_Y, OBJ_64 + lX, L_TILE);

    OBJ_ATTR *v = &oamBuffer[LOGO_OBJ + LOGO_PARTS + 1];
    unsigned int vX = 248;
    set_obj(v, ATTR0_8BPP + LETTERS_Y, OBJ_64 + vX, V_TILE);

    OBJ_ATTR *r = &oamBuffer[LOGO_OBJ + LOGO_PARTS + 2];
    unsigned int rX = 245;
    set_obj(r, ATTR0_8BPP + LETTERS_Y, OBJ_64 + rX, R_TILE);

    OBJ_ATTR *lapis = &oamBuffer[LOGO_OBJ + LOGO_PARTS + 3];
    set_obj(lapis, (ATTR0_8BPP | ATTR0_HIDE) + CHARACTERS_Y, OBJ_64 + LAPIS_X, LAPIS_WIN_TILE);

    OBJ_ATTR *ruby = &oamBuffer[LOGO_OBJ + LOGO_PARTS + 4];
    set_obj(ruby, (ATTR0_8BPP | ATTR0_HIDE) + CHARACTERS_Y, OBJ_64 + RUBY_X, RUBY_WIN_TILE);

    /* frame is not reset here: this is the first scene, so it starts at 0. */
    while (1) {
        VBlankIntrWait();

        /* Logo: rise in, beep twice, show the copyright, drop out. */
        if (frame > 20 && frame < 50) {
            logoY -= 4;
        } else if (frame == 50) {
            play_note(NOTE_E, 3);
            se_puts(64, COPYRIGHT_Y, "COPYRIGHT 2017", FONT_BLACK);
        } else if (frame == 55) {
            play_note(NOTE_F, 3);
        } else if (frame == 100) {
            se_clrs(64, COPYRIGHT_Y, "COPYRIGHT 2017", FONT_BLACK);
        } else if (frame > 100 && frame < 130) {
            logoY += 4;
        }
        set_logo_y(logo, logoY);

        /* Letters slide in from the right one after another, then the menu. */
        if (frame > 170 && frame <= 198) {
            if (frame == 198) play_note(NOTE_A, 2);
            lX -= 8;
            l->attr1 = OBJ_64 + lX;
        } else if (frame > 198 && frame <= 218) {
            if (frame == 218) play_note(NOTE_B, 2);
            vX -= 8;
            v->attr1 = OBJ_64 + vX;
        } else if (frame > 218 && frame < 230) {
            if (frame == 229) play_note(NOTE_C, 2);
            rX -= 8;
            r->attr1 = OBJ_64 + rX;
        } else if (frame == 230) {
            key_poll();
            draw_title_menu_text();
            lapis->attr0 &= ~ATTR0_HIDE;
            ruby->attr0 &= ~ATTR0_HIDE;
        } else if (frame > 230) {
            if (menu_update(&menu)) return start_selected_mode(&menu);
        }

        if (frame > 270 && (frame & 7) == 0) scroll_text_step(&scroll);

        ++frame;
        oam_copy(oam_mem, oamBuffer, 128);
    }
    return 0;
}

int titleScreen(void)
{
    Menu menu;
    ScrollText scroll;

    keys_reset();
    key_poll();
    SBB_CLEAR(31);
    oam_init(oamBuffer, 128);

    load_title_graphics();

    REG_BG1CNT = BG_CBB(0) | BG_SBB(1) | BG_8BPP | BG_REG_32x32;
    hud_load_fonts(titleFonts, 4);

    menu_init(&menu, &titleMenuLayout);
    scroll_text_init(&scroll);
    frame = 0;

    set_obj(&oamBuffer[0], ATTR0_8BPP + LETTERS_Y, OBJ_64 + L_X, L_TILE);
    set_obj(&oamBuffer[1], ATTR0_8BPP + LETTERS_Y, OBJ_64 + V_X, V_TILE);
    set_obj(&oamBuffer[2], ATTR0_8BPP + LETTERS_Y, OBJ_64 + R_X, R_TILE);
    set_obj(&oamBuffer[3], ATTR0_8BPP + CHARACTERS_Y, OBJ_64 + LAPIS_X, LAPIS_WIN_TILE);
    set_obj(&oamBuffer[4], ATTR0_8BPP + CHARACTERS_Y, OBJ_64 + RUBY_X, RUBY_WIN_TILE);

    draw_title_menu_text();

    while (1) {
        VBlankIntrWait();
        if (menu_update(&menu)) return start_selected_mode(&menu);
        if (frame > 40 && (frame & 7) == 0) scroll_text_step(&scroll);
        ++frame;
        oam_copy(oam_mem, oamBuffer, 128);
    }
    return 0;
}
