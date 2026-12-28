// Kare listesini pikselle isleme ve olcum raporu (Asama 22.2a). game_api.c sonunda: butun ham cizim fonksiyonlari tanimli.
#include <psapi.h>
// Yari saydam komut: cizilecek alanin eski hali saklanir, komut tam cizilir, sonra ikisi karistirilir. Sonuc her cizim
// turunde (kenari yumusak yazi, donen gorsel) dogru saydamliktir: eski + (yeni - eski) x gorunurluk.
static struct {
    u32* pixels;
    size_t capacity;
    int x, y, w, h;
} mag_fade_copy;
static bool MagFadeKeep(const GameOffscreenBuffer* b, const MagFrameCommand* c) {
    f32 l = 0, t = 0, r = (f32)b->width, d = (f32)b->height;
    if (c->kind == MAG_FRAME_RECT)
        l = c->x, t = c->y, r = c->x + c->w, d = c->y + c->h;
    else if (c->kind == MAG_FRAME_IMAGE)
        l = c->x - 1, t = c->y - 1, r = c->x + (f32)c->width * c->w + 1, d = c->y + (f32)c->height * c->h + 1;
    else if (c->kind == MAG_FRAME_IMAGE_X) { // donme merkezinden en uzak kose kadar
        f32 u = fmaxf(fabsf(c->px), fabsf((f32)c->width - c->px)), v = fmaxf(fabsf(c->py), fabsf((f32)c->height - c->py));
        f32 far_side = sqrtf(u * u + v * v) * fmaxf(fabsf(c->w), fabsf(c->h)) + 2;
        l = c->x - far_side, t = c->y - far_side, r = c->x + far_side, d = c->y + far_side;
    } else if (c->kind != MAG_FRAME_TEXT)
        return false;
    if (!isfinite(l) || !isfinite(t) || !isfinite(r) || !isfinite(d)) return false;
    int x0 = (int)Clamp(floorf(l), 0, (f32)b->width), y0 = (int)Clamp(floorf(t), 0, (f32)b->height),
        x1 = (int)Clamp(ceilf(r), 0, (f32)b->width), y1 = (int)Clamp(ceilf(d), 0, (f32)b->height);
    if (x1 <= x0 || y1 <= y0) return false;
    size_t need = (size_t)(x1 - x0) * (size_t)(y1 - y0);
    if (need > mag_fade_copy.capacity) {
        u32* bigger = realloc(mag_fade_copy.pixels, need * sizeof(u32));
        if (!bigger) return false;
        mag_fade_copy.pixels = bigger;
        mag_fade_copy.capacity = need;
    }
    mag_fade_copy.x = x0, mag_fade_copy.y = y0, mag_fade_copy.w = x1 - x0, mag_fade_copy.h = y1 - y0;
    for (int y = y0; y < y1; ++y)
        memcpy(mag_fade_copy.pixels + (size_t)(y - y0) * (size_t)(x1 - x0), (const u8*)b->memory + y * b->pitch + x0 * 4,
               (size_t)(x1 - x0) * 4);
    return true;
}
static void MagFadeBlend(GameOffscreenBuffer* b, u8 fade) {
    const int keep = fade, take = 255 - fade;
    for (int y = 0; y < mag_fade_copy.h; ++y) {
        const u32* old = mag_fade_copy.pixels + (size_t)y * (size_t)mag_fade_copy.w;
        u32* now = (u32*)((u8*)b->memory + (mag_fade_copy.y + y) * b->pitch) + mag_fade_copy.x;
        for (int x = 0; x < mag_fade_copy.w; ++x) {
            if (old[x] == now[x]) continue;
            u32 mixed = 0;
            for (int s = 0; s < 24; s += 8)
                mixed |= (u32)(((int)((old[x] >> s) & 255) * keep + (int)((now[x] >> s) & 255) * take + 127) / 255) << s;
            now[x] = mixed | (now[x] & 0xFF000000u);
        }
    }
}
// Kirpma (MAG_FRAME_CLIP): baslarken kare kopyalanir, biterken dikdortgenin disi geri konur; aradaki komutlar kirpmayi bilmez.
static struct {
    u32* pixels;
    size_t capacity;
    int x0, y0, x1, y1;
    bool on;
} mag_clip_copy;
static void MagClipEnd(GameOffscreenBuffer* b) {
    if (!mag_clip_copy.on) return;
    mag_clip_copy.on = false;
    for (int y = 0; y < b->height; ++y) {
        u32* row = (u32*)((u8*)b->memory + y * b->pitch);
        const u32* old = mag_clip_copy.pixels + (size_t)y * (size_t)b->width;
        if (y < mag_clip_copy.y0 || y >= mag_clip_copy.y1)
            memcpy(row, old, (size_t)b->width * sizeof(u32));
        else {
            memcpy(row, old, (size_t)mag_clip_copy.x0 * sizeof(u32));
            memcpy(row + mag_clip_copy.x1, old + mag_clip_copy.x1, (size_t)(b->width - mag_clip_copy.x1) * sizeof(u32));
        }
    }
}
static void MagClipBegin(GameOffscreenBuffer* b, const MagFrameCommand* c) {
    MagClipEnd(b);
    const size_t need = (size_t)b->width * (size_t)b->height;
    if (c->w < 0) return;
    if (need > mag_clip_copy.capacity) {
        u32* bigger = realloc(mag_clip_copy.pixels, need * sizeof(u32));
        if (!bigger) return;
        mag_clip_copy.pixels = bigger;
        mag_clip_copy.capacity = need;
    }
    for (int y = 0; y < b->height; ++y)
        memcpy(mag_clip_copy.pixels + (size_t)y * (size_t)b->width, (u8*)b->memory + y * b->pitch,
               (size_t)b->width * sizeof(u32));
    mag_clip_copy.x0 = (int)Clamp(c->x, 0, (f32)b->width);
    mag_clip_copy.y0 = (int)Clamp(c->y, 0, (f32)b->height);
    mag_clip_copy.x1 = (int)Clamp(c->x + c->w, (f32)mag_clip_copy.x0, (f32)b->width);
    mag_clip_copy.y1 = (int)Clamp(c->y + c->h, (f32)mag_clip_copy.y0, (f32)b->height);
    mag_clip_copy.on = true;
}
// Yazilim cizici: listedeki komutlar sirayla tampona. Kayit kapali oldugundan ham fonksiyonlar dogrudan piksel yazar.
static void MagFrameRaster(GameOffscreenBuffer* buffer) {
    GameOffscreenBuffer* previous = mag_buffer;
    bool recording = mag_frame.recording;
    mag_frame.recording = false;
    mag_buffer = buffer;
    MagImageTarget(buffer); // hedef: verilen tampon
    for (int i = 0; i < mag_frame.count; ++i) {
        const MagFrameCommand* c = &mag_frame.commands[i];
        mag_image_area = c->area && (c->kind == MAG_FRAME_IMAGE || c->kind == MAG_FRAME_IMAGE_X);
        const bool faded = c->fade && MagFadeKeep(buffer, c);
        switch (c->kind) {
        case MAG_FRAME_CLEAR: Clear(c->color); break;
        case MAG_FRAME_RECT: Rect(c->x, c->y, c->w, c->h, c->color); break;
        case MAG_FRAME_TEXT: MagFontTextRaw(c->font, c->x, c->y, c->color, mag_frame.text + c->text, c->w); break;
        case MAG_FRAME_IMAGE: MagDrawImageScaledRaw(c->image, c->sx, c->sy, c->width, c->height, c->x, c->y, c->w, c->h); break;
        case MAG_FRAME_IMAGE_X:
            MagDrawImageTransformedRaw(c->image, c->sx, c->sy, c->width, c->height, c->px, c->py, c->x, c->y, c->deg, c->w, c->h,
                                       c->flip != 0);
            break;
        case MAG_FRAME_FADE: MagFadePixels(buffer, c->w); break;
        case MAG_FRAME_CLIP: MagClipBegin(buffer, c); break;
        case MAG_FRAME_VISION: MagVisionPixels(buffer, c->sx, c->sy); break;
        case MAG_FRAME_TILES: MagTilesRaster(c); break; // 25.3a: katman basina tek komut
        case MAG_FRAME_SHADOW: MagShadowPixels(buffer, c); break;
        case MAG_FRAME_LOOK:
            MagLookPixels(buffer, c->sx, c->image + 1, c->px, c->w, c->h, (u32)c->sy, c->deg, mag_frame.lights, mag_frame.shade,
                          c->width, c->deg > 0 && c->width ? MagReliefBuild(i, buffer->width, buffer->height) : NULL);
            break;
        }
        if (faded) MagFadeBlend(buffer, c->fade);
    }
    MagClipEnd(buffer);
    mag_image_area = false;
    mag_buffer = previous;
    MagImageTarget(previous);
    mag_frame.recording = recording;
}
// Olcum raporu: satir satir, Turkce. Bellek: surecin calisma kumesi, geri sarma durumu, gorseller, fontlar.
static void MagMetricsReport(char* out, size_t cap) {
    PROCESS_MEMORY_COUNTERS memory = {0};
    memory.cb = sizeof(memory);
    size_t working = GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)) ? memory.WorkingSetSize : 0;
    int fonts = 0, glyphs = 0;
    for (int i = 1; i < mag_font_count; ++i)
        if (mag_fonts[i].ok) {
            ++fonts;
            glyphs += mag_fonts[i].cached;
        }
    const MagMetrics* m = &mag_metrics;
    snprintf(out, cap,
             "ADIM (CPU): son %.0f us, ortalama %.0f us, en yüksek %.0f us; %llu adım\n"
             "KARE: liste %.0f us + piksel %.0f us (ortalama kare %.0f us); %d komut (en çok %d), metin %d bayt%s; %llu kare\n"
             "VM: son adım %lld komut, toplam %lld\n"
             "YÜKLEME: proje %.1f ms, son oda %.1f ms (%llu oda), görsel %.1f ms (%llu görsel)\n"
             "BELLEK: süreç %.1f MB; geri sarma durumu %.1f MB; görseller %.1f MB; fontlar %d (%d harf önbellekte)\n",
             m->step_us, m->step_avg_us, m->step_max_us, m->steps, m->build_us, m->raster_us, m->frame_avg_us, m->commands,
             m->peak_commands, m->text_bytes, m->dropped ? " - LISTE DOLDU, KOMUT ATILDI" : "", m->frames, m->vm_last,
             m->vm_total, m->project_ms, m->room_ms, m->rooms_loaded, m->image_ms, m->images_loaded, (double)working / 1048576.0,
             (double)MagSnapshotSize() / 1048576.0, (double)mag_image_bytes / 1048576.0, fonts, glyphs);
    size_t used = strlen(out);
    if (m->draw_calls && used < cap) // 27.4: yalniz D3D11 karesi cizildiyse
        snprintf(out + used, cap - used, "GPU: %d çizim çağrısı, atlas %d sayfa\n", m->draw_calls, m->atlas_pages);
}

// --- Kapasite uygulama (Asama 22.2b) ---------------------------------------------------------------------------------
// Bolge tablolari kapasiteli dizilerin guncel adresini ve boyutunu tasir (geri sarma, kayit, ozet ayni tabloyu okur).
static void MagRegionsRefresh(void) {
    struct {
        const char* name;
        void* address;
        size_t size;
    } map[] = {{"mag_props", mag_props, (size_t)MAG_PROP_LIMIT * sizeof(*mag_props)},
               {"mag_doors", mag_doors, (size_t)MAG_PROP_LIMIT * sizeof(*mag_doors)},
               {"mag_objects", mag_objects, (size_t)MAG_PROP_LIMIT * sizeof(*mag_objects)},
               {"mag_enemies", mag_enemies, (size_t)MAG_PROP_LIMIT * sizeof(*mag_enemies)},
               {"mag_swing_hits", mag_swing_hits, (size_t)MAG_PROP_LIMIT * sizeof(*mag_swing_hits)},
               {"mag_agents", mag_agents, (size_t)MAG_PROP_LIMIT * sizeof(*mag_agents)},
               {"mag_items", mag_items, (size_t)MAG_ITEM_LIMIT * sizeof(*mag_items)},
               {"mag_item_amounts", mag_item_amounts, (size_t)MAG_ITEM_LIMIT * sizeof(*mag_item_amounts)},
               {"mag_sound_bindings", mag_sound_bindings, (size_t)MAG_SOUND_LIMIT * 256},
               {"mag_action_defs", mag_action_defs, (size_t)MAG_ACTION_LIMIT * sizeof(*mag_action_defs)}};
    for (size_t k = 0; k < sizeof(map) / sizeof(map[0]); ++k) {
        for (size_t i = 0; i < sizeof(mag_state_regions) / sizeof(mag_state_regions[0]); ++i)
            if (!strcmp(mag_state_regions[i].name, map[k].name)) {
                mag_state_regions[i].address = map[k].address;
                mag_state_regions[i].bytes = map[k].size;
            }
        for (size_t i = 0; i < MAG_DISK_COUNT; ++i)
            if (!strcmp(mag_disk_regions[i].name, map[k].name)) {
                mag_disk_regions[i].address = map[k].address;
                mag_disk_regions[i].size = map[k].size;
            }
    }
}
// Dizi ailesi: varsayilan kapasitede statik yedek, degilse arenadan (sifirli).
static void* MagCapacityArray(void* fixed, int count, int fallback, size_t element) {
    if (count == fallback) {
        memset(fixed, 0, (size_t)count * element);
        return fixed;
    }
    return MagArenaAlloc((size_t)count * element);
}
// Kapasiteyi uygular. Yalniz dunya bosken (Project, Player/Room'dan once) cagrilir; diziler sifirlanir.
static bool MagCapacityApply(const MagCapacity* want) {
    const int* w = &want->props;
    const int* lo = &mag_cap_min.props;
    const int* hi = &mag_cap_max.props;
    static const char* names[5] = {"props", "enemies", "items", "sounds", "actions"};
    for (int k = 0; k < 5; ++k)
        if (w[k] < lo[k] || w[k] > hi[k]) {
            sprintf_s(mag_capacity_error, sizeof(mag_capacity_error), "CAPACITY %s %d OUTSIDE %d..%d", names[k], w[k], lo[k],
                      hi[k]);
            return false;
        }
    if (want->enemies > want->props) {
        strcpy_s(mag_capacity_error, sizeof(mag_capacity_error),
                 "CAPACITY enemies CANNOT EXCEED props (enemies use object slots)");
        return false;
    }
    if (!memcmp(want, &mag_cap, sizeof(mag_cap))) return true;
    MagArenaReset();
    MagCapacity next = *want;
    MagProp* props = MagCapacityArray(mag_props_fixed, next.props, MAG_PROP_DEFAULT, sizeof(*mag_props));
    MagDoor* doors = MagCapacityArray(mag_doors_fixed, next.props, MAG_PROP_DEFAULT, sizeof(*mag_doors));
    MagObjectState* objects = MagCapacityArray(mag_objects_fixed, next.props, MAG_PROP_DEFAULT, sizeof(*mag_objects));
    MagEnemy* enemies = MagCapacityArray(mag_enemies_fixed, next.props, MAG_PROP_DEFAULT, sizeof(*mag_enemies));
    bool* hits = MagCapacityArray(mag_swing_hits_fixed, next.props, MAG_PROP_DEFAULT, sizeof(*mag_swing_hits));
    MagBehaviorAgent* agents = MagCapacityArray(mag_agents_fixed, next.props, MAG_PROP_DEFAULT, sizeof(*mag_agents));
    MagItem* items = MagCapacityArray(mag_items_fixed, next.items, MAG_ITEM_DEFAULT, sizeof(*mag_items));
    int* amounts = MagCapacityArray(mag_item_amounts_fixed, next.items, MAG_ITEM_DEFAULT, sizeof(*mag_item_amounts));
    MagItemExtra* extra = MagCapacityArray(mag_item_extra_fixed, next.items, MAG_ITEM_DEFAULT, sizeof(*mag_item_extra));
    char(*bindings)[256] = MagCapacityArray(mag_sound_bindings_fixed, next.sounds, MAG_SOUND_DEFAULT, 256);
    MagActionDef* defs = MagCapacityArray(mag_action_defs_fixed, next.actions, MAG_ACTION_DEFAULT, sizeof(*mag_action_defs));
    if (!props || !doors || !objects || !enemies || !hits || !agents || !items || !amounts || !extra || !bindings || !defs) {
        strcpy_s(mag_capacity_error, sizeof(mag_capacity_error), "CAPACITY ARENA ALLOCATION FAILED");
        return false;
    }
    mag_props = props;
    mag_doors = doors;
    mag_objects = objects;
    mag_enemies = enemies;
    mag_swing_hits = hits;
    mag_agents = agents;
    mag_items = items;
    mag_item_amounts = amounts;
    mag_item_extra = extra;
    mag_sound_bindings = bindings;
    mag_action_defs = defs;
    mag_cap = next;
    mag_prop_count = mag_enemy_count = mag_item_count = 0;
    mag_navigation_cursor = 0;
    mag_capacity_error[0] = 0;
    MagRegionsRefresh();
    return true;
}
