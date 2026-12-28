// Surum 1: tam sayi piksel koordinatlari; once dogrula, sonra uygula.
#include "data_file.h"
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define MAG_LAYOUT_LIMIT 256 // 27.3 (eskiden 64): oda dosyasindaki adli prop kaydi; editor belgesi de bu yapidir
static bool MagRoomExtraRecord(const char* word);
typedef struct {
    char name[32];
    int x, y, w, d;
    u32 color;
    char sprite[256];
    int image;
} MagLayoutProp;
typedef struct {
    int width, height, x, y, count;
    u32 background;
    MagLayoutProp props[MAG_LAYOUT_LIMIT];
} MagLayout;
static int mag_layout_handles[MAG_LAYOUT_LIMIT];
static char mag_layout_names[MAG_LAYOUT_LIMIT][32];
static int mag_layout_count;
static char mag_layout_error[192];
static void MagResetLayout(void) {
    mag_layout_count = 0;
    mag_layout_error[0] = 0;
}
const char* MagLayoutError(void) {
    return mag_layout_error;
}
static bool MagLayoutFail(int line, const char* reason) {
    sprintf_s(mag_layout_error, sizeof(mag_layout_error), "LAYOUT line %d: %.145s", line, reason);
    return false;
}
static bool MagLayoutNumber(const char* word, int base, long maximum, long* out) {
    char* end = NULL;
    errno = 0;
    long value = strtol(word, &end, base);
    if (errno || end == word || *end || value < 0 || value > maximum) return false;
    *out = value;
    return true;
}
static bool MagLayoutName(const char* name) {
    size_t n = strlen(name);
    if (!n || n >= 32) return false;
    for (size_t i = 0; i < n; ++i)
        if (!((name[i] >= 'a' && name[i] <= 'z') || (name[i] >= 'A' && name[i] <= 'Z') || (name[i] >= '0' && name[i] <= '9') ||
              name[i] == '_' || name[i] == '-'))
            return false;
    return true;
}
static bool MagParseLayout(char* text, MagLayout* layout) {
    bool header = false, room = false;
    int line = 0;
    char* cursor = text;
    memset(layout, 0, sizeof(*layout));
    while (*cursor) {
        ++line;
        char* row = cursor;
        while (*cursor && *cursor != '\n') ++cursor;
        if (*cursor) *cursor++ = 0;
        char* comment = strchr(row, '#');
        if (comment) *comment = 0;
        char* words[9];
        int count = 0;
        char* context = NULL;
        for (char* word = strtok_s(row, " \t\r", &context); word; word = strtok_s(NULL, " \t\r", &context)) {
            if (count == 9) {
                if (MagRoomExtraRecord(words[0])) break;
                return MagLayoutFail(line, "too many fields");
            }
            words[count++] = word;
        }
        if (!count) continue;
        if (!header) {
            if (count != 2 || strcmp(words[0], "MAG_LAYOUT") || strcmp(words[1], "1"))
                return MagLayoutFail(line, "expected MAG_LAYOUT 1");
            header = true;
            continue;
        }
        long a, b, c, d, e, f;
        if (MagRoomExtraRecord(words[0])) continue; // v2 kayitlari: kapi, alan, olay... (v2.c)
        if (!strcmp(words[0], "room")) {
            if (room || layout->count || count != 6 || !MagLayoutNumber(words[1], 10, 100000, &a) || !a ||
                !MagLayoutNumber(words[2], 10, 100000, &b) || !b || !MagLayoutNumber(words[3], 16, 0xFFFFFF, &c) ||
                !MagLayoutNumber(words[4], 10, 100000, &d) || !MagLayoutNumber(words[5], 10, 100000, &e))
                return MagLayoutFail(line, "invalid or duplicate room");
            layout->width = (int)a;
            layout->height = (int)b;
            layout->background = (u32)c;
            layout->x = (int)d;
            layout->y = (int)e;
            room = true;
        } else if (!strcmp(words[0], "prop")) {
            if (!room || count != 7 || layout->count == MAG_LAYOUT_LIMIT || !MagLayoutName(words[1]) ||
                !MagLayoutNumber(words[2], 10, 100000, &a) || !MagLayoutNumber(words[3], 10, 100000, &b) ||
                !MagLayoutNumber(words[4], 10, 100000, &c) || !c || !MagLayoutNumber(words[5], 10, 100000, &d) || !d ||
                !MagLayoutNumber(words[6], 16, 0xFFFFFF, &f))
                return MagLayoutFail(line, "invalid prop");
            if (a + c > layout->width || b + d > layout->height) return MagLayoutFail(line, "prop outside room");
            for (int i = 0; i < layout->count; ++i)
                if (!strcmp(layout->props[i].name, words[1])) return MagLayoutFail(line, "duplicate prop name");
            MagLayoutProp* prop = &layout->props[layout->count++];
            strcpy_s(prop->name, sizeof(prop->name), words[1]);
            prop->x = (int)a;
            prop->y = (int)b;
            prop->w = (int)c;
            prop->d = (int)d;
            prop->color = (u32)f;
        } else if (!strcmp(words[0], "sprite")) {
            if (count != 3 || strlen(words[2]) >= 256) return MagLayoutFail(line, "invalid sprite record");
            int index = 0;
            for (; index < layout->count; ++index)
                if (!strcmp(layout->props[index].name, words[1])) break;
            if (index == layout->count || layout->props[index].sprite[0])
                return MagLayoutFail(line, "unknown prop or duplicate sprite");
            strcpy_s(layout->props[index].sprite, 256, words[2]);
        } else if (!strcmp(words[0], "mirror_of"))
            return MagLayoutFail(line, "mirror_of @room.x [scene]: another room that is not itself a mirror");
        else
            return MagLayoutFail(line, "unknown record");
    }
    return (header && room) ? true : MagLayoutFail(line, "missing header or room");
}
bool MagRoomLayout(const char* file) {
    file = MagContentPath(file, MAG_CONTENT_ROOM);
    static char text[MAG_ROOM_TEXT_BYTES];
    static MagLayout layout; // buyuk: yigin yerine statik
    mag_layout_error[0] = 0;
    if (!mag_room_building || mag_prop_count || mag_layout_count || mag_player.active)
        return MagLayoutFail(0, "load first in room constructor");
    if (!MagReadRoomText(file, text, sizeof(text))) return MagLayoutFail(0, "cannot read data file (path, size or encoding)");
    if (!MagParseLayout(text, &layout)) return false;
    f32 x = (f32)layout.x, y = (f32)layout.y;
    if (x < mag_wall || y < mag_wall_top || x + mag_player.width > layout.width - mag_wall ||
        y + mag_player.height > layout.height - mag_wall_bottom)
        return MagLayoutFail(0, "player spawn outside room");
    for (int i = 0; i < layout.count; ++i) {
        MagLayoutProp* p = &layout.props[i];
        if (Overlap(x, y + mag_player.height * 0.8f, mag_player.width, mag_player.height * 0.2f, (f32)p->x, (f32)p->y, (f32)p->w,
                    (f32)p->d))
            return MagLayoutFail(0, "player spawn blocked");
    }
    for (int i = 0; i < layout.count; ++i) {
        MagLayoutProp* p = &layout.props[i];
        p->image = p->sprite[0] ? MagLoadImage(p->sprite) : -1;
        if (p->sprite[0] && p->image < 0) return MagLayoutFail(0, MagSpriteError());
    }
    if (!MagCanAllocate(layout.count)) return MagLayoutFail(0, "object identity capacity exhausted");
    // Bundan sonra basarisiz olabilecek I/O veya ayirma yok; tek seferde yayinla.
    mag_world_w = layout.width;
    mag_world_h = layout.height;
    mag_background = layout.background;
    mag_player.x = x;
    mag_player.y = y;
    mag_player.vy = 0;
    mag_player.active = true;
    for (int i = 0; i < layout.count; ++i) {
        MagLayoutProp* p = &layout.props[i];
        (void)MagAllocateObject();
        mag_layout_handles[i] = mag_objects[i].handle;
        mag_props[i] = (MagProp){(f32)p->x, (f32)p->y, (f32)p->w, (f32)p->d, mag_prop_height, p->color, p->image, 1};
        strcpy_s(mag_layout_names[i], sizeof(mag_layout_names[i]), p->name);
    }
    mag_prop_count = mag_layout_count = layout.count;
    MagUpdateCamera();
    return true;
}
int Find(const char* name) {
    if (name)
        for (int i = 0; i < mag_layout_count; ++i)
            if (!strcmp(name, mag_layout_names[i]) && Exists(mag_layout_handles[i])) return mag_layout_handles[i];
    MagLayoutFail(0, "prop name not found in current layout");
    return -1;
}
