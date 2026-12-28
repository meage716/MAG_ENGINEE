#ifndef MAG_CONTENT_H
#define MAG_CONTENT_H
#include "../mag_types.h"
typedef enum {
    MAG_CONTENT_ROOM,
    MAG_CONTENT_ITEM,
    MAG_CONTENT_ANIMATION,
    MAG_CONTENT_IMAGE,
    MAG_CONTENT_SETTINGS,
    MAG_CONTENT_SCRIPT,
    MAG_CONTENT_CHARACTER,
    MAG_CONTENT_QUEST,
    MAG_CONTENT_DIALOGUE,
    MAG_CONTENT_SCENARIO,
    MAG_CONTENT_SOUND,
    MAG_CONTENT_ACTION,
    MAG_CONTENT_TEMPLATE,
    MAG_CONTENT_MINI,
    MAG_CONTENT_RIG,
    MAG_CONTENT_MOTION,
    MAG_CONTENT_LORE,
    MAG_CONTENT_FONT,
    MAG_CONTENT_UI,
    MAG_CONTENT_TILESET,
    MAG_CONTENT_CINEMA, // ara sahne (Eksikler 8)
    MAG_CONTENT_TYPES
} MagContentType;
const char* MagContentPath(const char* reference, MagContentType expected);
// Ayni turdeki kayitlarin sirasi: ROOM_*, ITEM_*, SOUND_* gibi uretilen sabitlerin degeri.
const char* MagContentFileAt(MagContentType type, int ordinal);
int MagContentOrdinal(const char* reference, MagContentType expected);
// project.mag icindeki value/flag adlari: deger 0..63, bayrak 64..127.
int MagGameValueId(const char* name);
#endif
