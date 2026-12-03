/*
 * Graphics data, exported from the images in img/ with Usenti (8bpp tiles;
 * the title screen logo uses 4bpp tiles).
 *
 * The arrays are the data the original game shipped with, except the title
 * screen logo: the "kenjasoft" logo replaces the original "q" logo. See the
 * "Graphics" section of README.md for how to replace one after editing an
 * image.
 */

#ifndef LVR_GFX_H
#define LVR_GFX_H

/* data/title_screen.c */
#define titleScreenBackgroundTilesLen 64
extern const unsigned int titleScreenBackgroundTiles[16];
#define titleScreenBackgroundPalLen 512
extern const unsigned int titleScreenBackgroundPal[128];
#define titleScreenSpriteTilesLen 24576
extern const unsigned int titleScreenSpriteTiles[6144];
#define titleScreenSpritePalLen 512
extern const unsigned int titleScreenSpritePal[128];
#define titleScreenLogoTilesLen 8192
extern const unsigned int titleScreenLogoTiles[2048];
#define titleScreenLogoPalLen 32
extern const unsigned int titleScreenLogoPal[8];

/* data/level_select.c */
#define levelSelectSpriteTilesLen 32768
extern const unsigned int levelSelectSpriteTiles[8192];
#define levelSelectSpritePalLen 512
extern const unsigned int levelSelectSpritePal[128];

/* data/tournament.c */
#define tournamentSpriteTilesLen 24576
extern const unsigned int tournamentSpriteTiles[6144];
#define tournamentSpritePalLen 512
extern const unsigned int tournamentSpritePal[128];

/* data/level1.c */
#define level1BackgroundTilesLen 448
extern const unsigned int level1BackgroundTiles[112];
#define level1BackgroundMapLen 4096
extern const unsigned int level1BackgroundMap[1024];
#define level1BackgroundPalLen 512
extern const unsigned int level1BackgroundPal[128];
#define level1SpriteTilesLen 4096
extern const unsigned int level1SpriteTiles[1024];
#define level1SpritePalLen 512
extern const unsigned int level1SpritePal[128];

/* data/level2.c */
#define level2BackgroundTilesLen 2688
extern const unsigned int level2BackgroundTiles[672];
#define level2BackgroundMapLen 4096
extern const unsigned int level2BackgroundMap[1024];
#define level2BackgroundPalLen 512
extern const unsigned int level2BackgroundPal[128];
#define level2SpriteTilesLen 4096
extern const unsigned int level2SpriteTiles[1024];
#define level2SpritePalLen 512
extern const unsigned int level2SpritePal[128];

/* data/level3.c */
#define level3BackgroundTilesLen 6400
extern const unsigned int level3BackgroundTiles[1600];
#define level3BackgroundMapLen 4096
extern const unsigned int level3BackgroundMap[1024];
#define level3BackgroundPalLen 512
extern const unsigned int level3BackgroundPal[128];
#define level3SpriteTilesLen 7168
extern const unsigned int level3SpriteTiles[1792];
#define level3SpritePalLen 512
extern const unsigned int level3SpritePal[128];

/* data/level4.c */
#define level4BackgroundTilesLen 3712
extern const unsigned int level4BackgroundTiles[928];
#define level4BackgroundMapLen 4096
extern const unsigned int level4BackgroundMap[1024];
#define level4BackgroundPalLen 512
extern const unsigned int level4BackgroundPal[128];
#define level4SpriteTilesLen 6144
extern const unsigned int level4SpriteTiles[1536];
#define level4SpritePalLen 512
extern const unsigned int level4SpritePal[128];

/* data/level5.c */
#define level5BackgroundTilesLen 5248
extern const unsigned int level5BackgroundTiles[1312];
#define level5BackgroundMapLen 4096
extern const unsigned int level5BackgroundMap[1024];
#define level5BackgroundPalLen 512
extern const unsigned int level5BackgroundPal[128];
#define level5SpriteTilesLen 5120
extern const unsigned int level5SpriteTiles[1280];
#define level5SpritePalLen 512
extern const unsigned int level5SpritePal[128];

#endif
