// Tilemap (Asama 25.3a): oda uzerindeki hucre katmanlari. Uygulama tilemap.c'de (game_api.c icinde); burada oyun
// paketlerinin (exploration.c, world_objects.c) kullandigi bildirimler.
#ifndef MAG_TILEMAP_H
#define MAG_TILEMAP_H
static void MagDrawTiles(bool above);
static void MagTilesConditions(void);
// block: MAG_BLOCK_* ya da tek tur (obstacles.h).
static f32 MagTilesSweepX(f32 x, f32 next, f32 width, f32 top, f32 bottom, int block);
static f32 MagTilesSweepY(f32 y, f32 next, f32 height, f32 foot, f32 left, f32 right, int block);
static bool MagTilesRect(f32 x, f32 y, f32 w, f32 d, int block);
static bool MagTilesPath(f32 ax, f32 ay, f32 bx, f32 by, f32 w, f32 d, int block);
static bool MagTilesSight(f32 ax, f32 ay, f32 bx, f32 by);
static void MagTilesStep(f32 before_x, f32 before_y);
static bool MagTilesLadder(f32 x, f32 y);
static void MagCameraZoneClamp(f32* x, f32* y);
#endif
