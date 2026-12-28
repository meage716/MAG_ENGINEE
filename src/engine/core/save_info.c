// Kayit karti (Eksikler 9): kaydin yaninda <yuva>.maginfo: oda adi, oynanan sure, defterin satiri ya da suren gorev ve kucuk
// ekran resmi (dunya: gosterge ve ekranlar haric). Kayit listesi {ROW.room} {ROW.play} {ROW.note} ve look=picture ile gosterir.
// Kayit istenince resim karedeki komut listesinden cizilir, kayit diske basariyla yazilinca dosya yenilenir. Bilgi yalniz
// gosterimdir: yoksa ya da bozuksa kayit yine yuklenir.
enum { MAG_SHOT_W = 256, MAG_SHOT_H = 144 };
typedef struct {
    bool known, ok;
    uint64_t stamp; // dosyanin yazilma ani
    char name[49], room[64], note[200];
    i64 steps;
    int shot; // gorsel sirasi, -1 yok
} MagSaveInfo;
static struct {
    bool ready, picture;
    MagSaveInfo info;
    u32 pixels[MAG_SHOT_W * MAG_SHOT_H];
} mag_save_shot;
static MagSaveInfo mag_save_infos[16];
static bool MagSaveInfoPath(wchar_t* path, const char* name) {
    if (!MagArchivePath(path, name)) return false;
    wchar_t* dot = wcsrchr(path, L'.');
    if (!dot) return false;
    *dot = 0;
    return !wcscat_s(path, 1024, L".maginfo");
}
static const char* MagSaveNoteNow(void) { // defterin satiri, yoksa suren ilk gorev
    const char* line = MagJournalLine();
    if (line && line[0]) return MagExpandPlain(line);
    if (mag_narrative.enabled)
        for (int q = 0; q < MN_QUESTS; ++q)
            if (mag_narrative_def.quests[q].defined && Quest(q) == 1) {
                char id[96];
                sprintf_s(id, sizeof(id), "%s/title", mag_narrative_def.quests[q].key);
                return MagTr(id, mag_narrative_def.quests[q].title);
            }
    return "";
}
// Karedeki dunya komutlari (mag_frame.world'e kadar) ayri bir tampona cizilir ve kutu ortalamasiyla kucultulur.
static bool MagSaveShotDraw(u32* out) {
    const int W = mag_view_w, H = mag_view_h, world = mag_frame.world;
    if (world <= 0 || world > mag_frame.count || W < 16 || H < 16) return false;
    u32* pixels = malloc((size_t)W * (size_t)H * 4);
    if (!pixels) return false;
    GameOffscreenBuffer b = {0};
    b.memory = pixels;
    b.width = W;
    b.height = H;
    b.pitch = W * 4;
    const int count = mag_frame.count;
    mag_frame.count = world;
    MagFrameRaster(&b);
    mag_frame.count = count;
    // En/boy korunur: tasan kenar ortadan kirpilir.
    const f32 k = fminf((f32)W / MAG_SHOT_W, (f32)H / MAG_SHOT_H);
    const f32 ox = ((f32)W - k * MAG_SHOT_W) * 0.5f, oy = ((f32)H - k * MAG_SHOT_H) * 0.5f;
    for (int y = 0; y < MAG_SHOT_H; ++y)
        for (int x = 0; x < MAG_SHOT_W; ++x) {
            int x0 = (int)(ox + (f32)x * k), y0 = (int)(oy + (f32)y * k), x1 = (int)(ox + (f32)(x + 1) * k),
                y1 = (int)(oy + (f32)(y + 1) * k);
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            if (x1 > W) x1 = W;
            if (y1 > H) y1 = H;
            u32 r = 0, g = 0, bl = 0, n = 0;
            for (int j = y0; j < y1; ++j)
                for (int i = x0; i < x1; ++i, ++n) {
                    const u32 c = pixels[(size_t)j * (size_t)W + (size_t)i];
                    r += c >> 16 & 255, g += c >> 8 & 255, bl += c & 255;
                }
            out[y * MAG_SHOT_W + x] = n ? 0xFF000000u | (r / n) << 16 | (g / n) << 8 | bl / n : 0xFF000000u;
        }
    free(pixels);
    return true;
}
static void MagSaveInfoTake(void) { // kayit istegi basladi (save_service.c): bilgi o anin
    MagSaveInfo* s = &mag_save_shot.info;
    memset(s, 0, sizeof(*s));
    MagUTF8Copy(s->room, sizeof(s->room), mag_room_title);
    if (!s->room[0]) {
        const int ordinal = MAG_ROOM_BASE - mag_room_id;
        int k = 0;
        for (int i = 0; i < mag_project.count; ++i)
            if (mag_project.entries[i].type == MAG_CONTENT_ROOM && k++ == ordinal)
                MagUTF8Copy(s->room, sizeof(s->room), mag_project.entries[i].id + 5);
    }
    MagUTF8Copy(s->note, sizeof(s->note), MagSaveNoteNow());
    s->steps = mag_tale.steps;
    mag_save_shot.picture = MagSaveShotDraw(mag_save_shot.pixels);
    mag_save_shot.ready = true;
}
static void MagSaveInfoWrite(const char* name) { // kayit diske yazildi
    if (!mag_save_shot.ready) return;
    mag_save_shot.ready = false;
    wchar_t path[1024];
    if (!MagSaveInfoPath(path, name)) return;
    MagSaveInfo* s = &mag_save_shot.info;
    for (char* c = s->room; *c; ++c)
        if (*c == '\n' || *c == '\r') *c = ' ';
    for (char* c = s->note; *c; ++c)
        if (*c == '\n' || *c == '\r') *c = ' ';
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return;
    fprintf(f, "MAG_SAVE_INFO 1\nroom %s\nsteps %lld\nnote %s\n", s->room, (long long)s->steps, s->note);
    bool ok = true;
    if (mag_save_shot.picture) {
        fprintf(f, "image %d %d\n", MAG_SHOT_W, MAG_SHOT_H);
        ok = fwrite(mag_save_shot.pixels, 4, MAG_SHOT_W * MAG_SHOT_H, f) == MAG_SHOT_W * MAG_SHOT_H;
    } else
        fprintf(f, "end\n");
    if (fclose(f) || !ok) DeleteFileW(path);
    for (int i = 0; i < 16; ++i)
        if (!strcmp(mag_save_infos[i].name, name)) mag_save_infos[i].known = false;
}
static const u32* mag_shot_source;
static void MagShotFill(u32* pixels, int width, int height) {
    memcpy(pixels, mag_shot_source, (size_t)width * (size_t)height * 4);
}
// Yuvanin karti; dosya degismediyse onbellekten. Resim her yeni kayitta yeni bir gorseldir (#save...): geri sarma eskisini gosterir.
static const MagSaveInfo* MagSaveInfoOf(const char* name) {
    wchar_t path[1024];
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!MagSaveInfoPath(path, name) || !GetFileAttributesExW(path, GetFileExInfoStandard, &a)) return NULL;
    const uint64_t stamp = (uint64_t)a.ftLastWriteTime.dwHighDateTime << 32 | a.ftLastWriteTime.dwLowDateTime;
    int at = 0;
    while (at < 16 && mag_save_infos[at].name[0] && strcmp(mag_save_infos[at].name, name)) ++at;
    if (at == 16) at = 0;
    MagSaveInfo* s = &mag_save_infos[at];
    char image[64];
    sprintf_s(image, sizeof(image), "#save_%.24s_%016llx", name, (unsigned long long)stamp);
    if (s->known && s->stamp == stamp && !strcmp(s->name, name)) {
        if (!s->ok) return NULL;
        if (s->shot < 0 || (MagImageAt(s->shot) && !strcmp(mag_images[s->shot].name, image))) return s;
    }
    memset(s, 0, sizeof(*s));
    strcpy_s(s->name, sizeof(s->name), name);
    s->known = true;
    s->stamp = stamp;
    s->shot = -1;
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return NULL;
    char line[256];
    bool ok = fgets(line, sizeof(line), f) && !strcmp(line, "MAG_SAVE_INFO 1\n");
    while (ok && fgets(line, sizeof(line), f)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        int w = 0, h = 0;
        if (!strncmp(line, "room ", 5))
            MagUTF8Copy(s->room, sizeof(s->room), line + 5);
        else if (!strncmp(line, "note ", 5))
            MagUTF8Copy(s->note, sizeof(s->note), line + 5);
        else if (!strncmp(line, "steps ", 6))
            s->steps = _strtoi64(line + 6, NULL, 10);
        else if (sscanf_s(line, "image %d %d", &w, &h) == 2) {
            static u32 pixels[MAG_SHOT_W * MAG_SHOT_H];
            if (w == MAG_SHOT_W && h == MAG_SHOT_H && fread(pixels, 4, MAG_SHOT_W * MAG_SHOT_H, f) == MAG_SHOT_W * MAG_SHOT_H) {
                mag_shot_source = pixels;
                s->shot = MagMakeImage(image, MAG_SHOT_W, MAG_SHOT_H, MagShotFill);
            }
            break;
        } else
            break;
    }
    fclose(f);
    s->ok = ok;
    return ok ? s : NULL;
}
static void MagPlayText(i64 steps, char* out, size_t cap) { // oynanan sure 1:07
    const i64 minutes = steps < 0 ? 0 : steps / 3600;
    sprintf_s(out, cap, "%lld:%02lld", (long long)(minutes / 60), (long long)(minutes % 60));
}
