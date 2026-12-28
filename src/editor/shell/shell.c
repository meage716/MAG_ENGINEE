// Yeni editor kabugu (Asama 25.1a): baslangic ekrani, rol kartlari ve rol ekranlari.
//
// Kullanici editoru actiginda rolunu secer (Seviye Tasarimcisi, Animator, Senarist, Ses, UI/UX, Yazilimci, Test). Her rolun
// ekrani ayni duzeni kullanir: solda varliklar, ortada calisma alani, sagda canli onizleme (yeri ayarla degisir), altta
// sorunlar. Panel genislikleri rol basina %LOCALAPPDATA%\MagEngine\editor_shell.txt dosyasina kaydedilir.
//
// Gecis donemi: rol ekranlari 25.2-25.9 partilerinde dolar. O zamana kadar her rol ekraninda "Klasik gorunum" dugmesi
// bugunku araclari acar; hicbir ozellik kaybolmaz. Kabuk pencere bilmez: istekleri sh.request ile win32_shell.c'ye birakir.

enum { SH_START, SH_ROLE };
enum { SH_ROLE_LEVEL, SH_ROLE_ANIMATION, SH_ROLE_STORY, SH_ROLE_SOUND, SH_ROLE_UI, SH_ROLE_CODE, SH_ROLE_TEST, SH_ROLE_CINEMA, SH_ROLES };
static const int sh_role_order[SH_ROLES] = {SH_ROLE_LEVEL, SH_ROLE_ANIMATION, SH_ROLE_STORY, SH_ROLE_CINEMA, SH_ROLE_SOUND, SH_ROLE_UI, SH_ROLE_CODE, SH_ROLE_TEST}; // ekranda gorunen sira
enum { SH_PREVIEW_RIGHT, SH_PREVIEW_LEFT, SH_PREVIEW_BOTTOM, SH_PREVIEW_WINDOW, SH_PREVIEW_PLACES };
enum {
    SH_REQ_NONE,
    SH_REQ_CLASSIC,
    SH_REQ_OPEN_ASSET,
    SH_REQ_OPEN_PROJECT,
    SH_REQ_NEW_PROJECT,
    SH_REQ_RECENT,
    SH_REQ_IMPORT_IMAGE,
    SH_REQ_IMPORT_CHARACTER, // 25.5a: animator sihirbazi (arg 1 Aseprite, 2 PNG parcalari)
    SH_REQ_PLAY_SOUND, // 25.4f: sesi dinle (sh_sound)
    SH_REQ_IMPORT_SCENE, // 25.7b: katmanli sahne (coklu PNG)
    SH_REQ_STORYBOARD,   // 25.6d: film seridi penceresi
    SH_REQ_IMPORT_SOUND, // 25.7e: ses rolu, WAV/OGG secimi
    SH_REQ_EXPORT_PACKAGE, // 25.11d: .magpaket kaydet
    SH_REQ_IMPORT_PACKAGE, // 25.11d: .magpaket ac
    SH_REQ_IMPORT_FONT,    // UI: yazi tipi dosyasi (.ttf/.otf/.png)
    SH_REQ_IMPORT_MAP,     // Tiled / LDtk haritasi (seviye)
    SH_REQ_REIMPORT_IMAGE, // gorseli dosyadan yenile (arg: icerik)
    SH_REQ_FOLDER          // klasoru Dosya Gezgini'nde ac (sh_folder)
};
enum { SH_RECENT = 6, SH_RESULTS = 12 };

typedef struct {
    const char* name;
    const char* text;
    const char* party; // bu rolun ekranini dolduracak parti
    u32 color;
    int classic; // eski editorde karsilik gelen rol (ed.role)
    int preview; // canli onizleme kipi (SH_PV_*, 25.2b)
    int types[6];
    int type_count;
} ShRoleInfo;

static const ShRoleInfo sh_roles[SH_ROLES] = {
    {"Seviye Tasarımcısı",
     "Odaları kur: zemin, duvar, nesne, ışık ve kapılar.",
     "Ekranı 25.3–25.4'te",
     0x6FA8DC,
     0,
     SH_PV_GAME,
     {MAG_CONTENT_ROOM, MAG_CONTENT_TILESET, MAG_CONTENT_IMAGE, MAG_CONTENT_TEMPLATE, MAG_CONTENT_ITEM, MAG_CONTENT_MINI},
     6},
    {"Animatör",
     "Çizilmiş animasyonları oyuna al: klipler, kare sesleri, vuruşlar.",
     "Ekranı 25.5'te (hazır)",
     0xB48EDB,
     1,
     SH_PV_STAGE,
     {MAG_CONTENT_ANIMATION}, // 25.5e: yalniz karakterler (parcalar, rig ve hareketler Gelismis'te)
     1},
    {"Senarist",
     "Diyalog ve görev yaz, seçenekleri bağla, anında oyna.",
     "Ekranı 25.6'da (hazır)",
     0xD9A55B,
     2,
     SH_PV_DIALOGUE,
     {MAG_CONTENT_DIALOGUE, MAG_CONTENT_QUEST, MAG_CONTENT_CHARACTER, MAG_CONTENT_LORE, MAG_CONTENT_SCENARIO},
     5},
    {"Ses",
     "Müzik, ortam sesi ve efektleri odalara yerleştir.",
     "Ekranı 25.7'de",
     0x7DBE8A,
     0,
     SH_PV_SOUND,
     {MAG_CONTENT_SOUND},
     1},
    {"UI/UX",
     "Menüler, oyun içi ekranlar ve yazı tipleri.",
     "Ekranı 25.9'da",
     0x5FB8B2,
     3,
     SH_PV_SCREEN,
     {MAG_CONTENT_UI, MAG_CONTENT_FONT, MAG_CONTENT_SETTINGS},
     3},
    {"Yazılımcı",
     "Oyun kodu, olaylar ve hata ayıklama.",
     "Ekranı 25.8'de",
     0x7C9CE0,
     5,
     SH_PV_ENTRY,
     {MAG_CONTENT_SCRIPT, MAG_CONTENT_ACTION},
     2},
    {"Test",
     "Botlar oyunu oynar; hataları ve takılan yerleri bulur.",
     "Ekranı 25.8'de",
     0xD9736B,
     4,
     SH_PV_ENTRY,
     {MAG_CONTENT_SCENARIO},
     1},
    {"Sinematik",
     "Ara sahneler: katmanlar, kamera, alt yazı ve zaman çizelgesi.",
     "Eksikler 8",
     0x56B6C2,
     2,
     SH_PV_CINEMA,
     {MAG_CONTENT_CINEMA, MAG_CONTENT_IMAGE, MAG_CONTENT_ANIMATION, MAG_CONTENT_SOUND, MAG_CONTENT_CHARACTER, MAG_CONTENT_DIALOGUE},
     6},
};
static const u32 sh_role_icons[SH_ROLES] = {SHI_LAYERS, SHI_WALK, SHI_CHAT, SHI_MUSIC, SHI_MONITOR, SHI_CODE, SHI_BUG, SHI_VIDEO};

static const char* sh_preview_names[SH_PREVIEW_PLACES] = {"Önizleme: sağda", "Önizleme: solda", "Önizleme: altta",
                                                          "Önizleme: ayrı pencere"};

// Panel olculeri dp cinsinden (pencere ve DPI'dan bagimsiz kaydedilir).
typedef struct {
    f32 side, preview, bottom;
} ShPanels;

static struct {
    int screen, role, preview;
    ShPanels panels[SH_ROLES];
    int request, request_arg;
    int selected_asset;
    bool palette;
    char query[128];
    int palette_select;
    char recent[SH_RECENT][512];
    int recent_count;
    bool loaded_settings;
    // Son karenin yerlesimi (testler denetler).
    ShRect r_top, r_side, r_center, r_preview, r_bottom, r_cards[SH_ROLES];
    char project_name[128];
    int ui_scale; // arayuz olcegi yuzde (DPI ile carpilir; 0: varsayilan SH_UI_SCALE)
    f32 asset_scroll; // varlik listesinin kaydirmasi (piksel)
    char asset_query[48]; // varlik listesinde arama
} sh;
static char sh_sound[96]; // dinlenecek ses (@sound.x)
// Arayuz olcegi (kullanicinin secimi; pencere DPI'siyla carpilir). Yazilar ve butun olculer birlikte buyur. Varsayilan
// 130 (kullanici istegi: yazilar buyuk); eski ayar dosyasindaki eski varsayilan 115 yeni varsayilana gecer.
enum { SH_UI_SCALE = 130 };
static f32 ShUiScale(void) {
    return (f32)(sh.ui_scale ? sh.ui_scale : SH_UI_SCALE) / 100.0f;
}

static void ShPanelsDefault(ShPanels* p) {
    p->side = 260;
    p->preview = 420;
    p->bottom = 150;
}

// --- Ayarlar dosyasi ---------------------------------------------------------------------------------------------------

static bool ShSettingsPath(wchar_t* path, size_t cap) {
    wchar_t base[MAX_PATH];
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH)) return false;
    wchar_t folder[MAX_PATH];
    swprintf_s(folder, MAX_PATH, L"%ls\\MagEngine", base);
    CreateDirectoryW(folder, NULL);
    swprintf_s(path, cap, L"%ls\\editor_shell.txt", folder);
    return true;
}

static void ShSettingsLoad(void) {
    sh.loaded_settings = true;
    for (int i = 0; i < SH_ROLES; ++i) ShPanelsDefault(&sh.panels[i]);
    wchar_t path[MAX_PATH];
    FILE* f = NULL;
    if (!ShSettingsPath(path, MAX_PATH) || _wfopen_s(&f, path, L"rb") || !f) return;
    char line[600];
    while (fgets(line, sizeof(line), f)) {
        int role = 0, place = 0;
        float a = 0, b = 0, c = 0;
        if (sscanf_s(line, "role %d %f %f %f", &role, &a, &b, &c) == 4 && role >= 0 && role < SH_ROLES) {
            sh.panels[role].side = a < 160 ? 160 : a > 600 ? 600 : a;
            sh.panels[role].preview = b < 200 ? 200 : b > 2400 ? 2400 : b;
            sh.panels[role].bottom = c < 80 ? 80 : c > 500 ? 500 : c;
        } else if (sscanf_s(line, "preview %d", &place) == 1 && place >= 0 && place < SH_PREVIEW_PLACES) {
            sh.preview = place;
        } else if (sscanf_s(line, "ui_scale %d", &place) == 1) { // eski anahtar: eski varsayilan (115) yeni varsayilana
            sh.ui_scale = place == 115 ? 0 : place < 80 ? 80 : place > 200 ? 200 : place;
        } else if (sscanf_s(line, "player_carry %d", &place) == 1) {
            ed_player_carry = place != 0;
        } else if (sscanf_s(line, "text_scale %d", &place) == 1) {
            sh.ui_scale = place < 80 ? 80 : place > 200 ? 200 : place;
        } else if (sscanf_s(line, "inner %d %f", &place, &a) == 2 && place >= 0 && place < SH_INNER_SLOTS) { // ic ayiricilar
            sh_inner[place] = a < 0 ? 0 : a > 4000 ? 4000 : a;
        } else if (sscanf_s(line, "preview_size %d", &place) == 1 && place >= 0 && place < SH_PV_SIZES) {
            sh_pv.size = place;
        } else if (sscanf_s(line, "preview_scale %d", &place) == 1 && place >= 0 && place < SH_PV_SCALES) {
            sh_pv.scale = place;
        } else if (sscanf_s(line, "preview_mute %d", &place) == 1) {
            sh_pv_mute = place != 0;
        } else if (sscanf_s(line, "code_editor %d", &place) == 1 && place >= 0 && place < ED_CODE_EDITORS) { // 25.8+
            ed_code_editor = place;
        } else if (!strncmp(line, "section ", 8)) { // kapatilmis panel bolumleri
            const uint64_t key = _strtoui64(line + 8, NULL, 16);
            if (key && sh_section_count < SH_SECTIONS && !ShSectionClosed(key)) sh_sections[sh_section_count++] = key;
        } else if (!strncmp(line, "author ", 7)) { // 27.5g: ekip notlarinda yazar adi
            char* text = line + 7;
            size_t n = strlen(text);
            while (n && (text[n - 1] == '\n' || text[n - 1] == '\r')) text[--n] = 0;
            if (n) EdNoteClean(ed_note_author, sizeof(ed_note_author), text);
        } else if (!strncmp(line, "recent ", 7) && sh.recent_count < SH_RECENT) {
            char* text = line + 7;
            size_t n = strlen(text);
            while (n && (text[n - 1] == '\n' || text[n - 1] == '\r')) text[--n] = 0;
            if (n) strcpy_s(sh.recent[sh.recent_count++], 512, text);
        }
    }
    fclose(f);
}

static void ShSettingsLoad(void);
static void ShSettingsSave(void) {
    if (!sh.loaded_settings) ShSettingsLoad(); // once diskteki degerler: bos olculeri yazmamak icin
    wchar_t path[MAX_PATH];
    FILE* f = NULL;
    if (!ShSettingsPath(path, MAX_PATH) || _wfopen_s(&f, path, L"wb") || !f) return;
    fprintf(f, "MAG_EDITOR_SHELL 1\n");
    for (int i = 0; i < SH_ROLES; ++i)
        fprintf(f, "role %d %.0f %.0f %.0f\n", i, sh.panels[i].side, sh.panels[i].preview, sh.panels[i].bottom);
    fprintf(f, "preview %d\n", sh.preview);
    fprintf(f, "player_carry %d\npreview_mute %d\n", ed_player_carry ? 1 : 0, sh_pv_mute ? 1 : 0);
    fprintf(f, "text_scale %d\npreview_size %d\npreview_scale %d\ncode_editor %d\n", sh.ui_scale ? sh.ui_scale : SH_UI_SCALE, sh_pv.size,
            sh_pv.scale, ed_code_editor);
    for (int i = 0; i < SH_INNER_SLOTS; ++i)
        if (sh_inner[i] > 0) fprintf(f, "inner %d %.0f\n", i, sh_inner[i]);
    for (int i = 0; i < sh_section_count; ++i) fprintf(f, "section %llx\n", (unsigned long long)sh_sections[i]);
    if (ed_note_author[0]) fprintf(f, "author %s\n", ed_note_author);
    for (int i = 0; i < sh.recent_count; ++i) fprintf(f, "recent %s\n", sh.recent[i]);
    fclose(f);
}

// Acilan projeyi son projeler listesinin basina ekler (UTF-8 yol).
static void ShRecentAdd(const wchar_t* manifest) {
    char path[512];
    if (!manifest || !manifest[0] || !WideCharToMultiByte(CP_UTF8, 0, manifest, -1, path, sizeof(path), NULL, NULL)) return;
    if (!sh.loaded_settings) ShSettingsLoad();
    int keep = 0;
    char list[SH_RECENT][512];
    strcpy_s(list[keep++], 512, path);
    for (int i = 0; i < sh.recent_count && keep < SH_RECENT; ++i)
        if (_stricmp(sh.recent[i], path)) strcpy_s(list[keep++], 512, sh.recent[i]);
    memcpy(sh.recent, list, sizeof(list));
    sh.recent_count = keep;
    ShSettingsSave();
}

// Projenin klasor adi (project.mag'in iki ust klasoru: <proje>\data\project.mag).
static void ShProjectName(const char* manifest, char* out, size_t cap) {
    char copy[512];
    strcpy_s(copy, sizeof(copy), manifest);
    for (int k = 0; k < 2; ++k) {
        char* slash = strrchr(copy, '\\');
        if (!slash) slash = strrchr(copy, '/');
        if (slash) *slash = 0;
    }
    const char* name = strrchr(copy, '\\');
    if (!name) name = strrchr(copy, '/');
    strcpy_s(out, cap, name ? name + 1 : copy);
}

// Proje acik mi (ed.loaded acik oda belgesini gosterir, projeyi degil).
static bool ShProjectOpen(void) {
    return ed_manifest_path[0] && ed.project.count > 0;
}

// --- Varliklar ve arama ------------------------------------------------------------------------------------------------

static const char* ShTypeName(int type) {
    static const char* names[] = {"oda",     "eşya",    "animasyon", "görsel", "ayar",  "betik",  "karakter",
                                  "görev",   "diyalog", "senaryo",   "ses",    "eylem", "şablon", "mini oyun",
                                  "iskelet", "hareket", "lore",      "font",   "ekran", "tileset", "ara sahne"};
    return type >= 0 && type < (int)(sizeof(names) / sizeof(names[0])) ? names[type] : "içerik";
}
// Varlik listesinin grup adlari ve simgeleri (ShTypeName sirasiyla).
static const char* ShTypeGroup(int type) {
    static const char* names[] = {"Odalar",     "Eşyalar",    "Animasyonlar", "Görseller",    "Ayarlar",  "Betikler",  "Karakterler",
                                  "Görevler",   "Diyaloglar", "Senaryolar",   "Sesler",       "Eylemler", "Şablonlar", "Mini oyunlar",
                                  "İskeletler", "Hareketler", "Lore",         "Yazı tipleri", "Ekranlar", "Tilesetler", "Ara sahneler"};
    return type >= 0 && type < (int)(sizeof(names) / sizeof(names[0])) ? names[type] : "İçerik";
}
static u32 ShTypeIcon(int type) {
    static const u32 icons[] = {SHI_HOME,  SHI_BOX,   SHI_WALK,      SHI_PICTURE, SHI_SETTINGS, SHI_CODE,  SHI_PERSON,
                                SHI_FLAG,  SHI_CHAT,  SHI_CHECKLIST, SHI_MUSIC,   SHI_BOLT,     SHI_CUBE,  SHI_GAME,
                                SHI_RULER, SHI_VIDEO, SHI_BOOK,      SHI_FONT,    SHI_MONITOR,  SHI_GRID,  SHI_VIDEO};
    return type >= 0 && type < (int)(sizeof(icons) / sizeof(icons[0])) ? icons[type] : SHI_DOCUMENT;
}

static bool ShRoleOwns(int role, int type) {
    for (int i = 0; i < sh_roles[role].type_count; ++i)
        if (sh_roles[role].types[i] == type) return true;
    return false;
}

// Ctrl+P sonuclari: once komutlar, sonra icerik. kind 0 komut (arg: komut no), 1 icerik (arg: varlik sirasi).
typedef struct {
    int kind, arg;
    char text[160], detail[48];
} ShResult;

static int ShResults(ShResult* out, int cap) {
    int n = 0;
    char line[160];
    for (int k = 0; k < SH_ROLES && n < cap; ++k) {
        const int i = sh_role_order[k];
        sprintf_s(line, sizeof(line), "Rol: %s", sh_roles[i].name);
        if (ShMatch(line, sh.query)) {
            out[n].kind = 0;
            out[n].arg = i;
            strcpy_s(out[n].text, 160, line);
            strcpy_s(out[n].detail, 48, "komut");
            ++n;
        }
    }
    const char* commands[] = {"Başlangıç ekranı", "Klasik görünüm", "Yedekler", "Hata raporları klasörü", "Her şeyi kaydet (Ctrl+S)",
                              "Oyunu oyna (F5)", "Sorunlar", "Kısayollar (F1)", "Oyunu paketle (dist)"};
    for (int i = 0; i < (int)(sizeof(commands) / sizeof(commands[0])) && n < cap; ++i)
        if (ShMatch(commands[i], sh.query)) {
            out[n].kind = 0;
            out[n].arg = 100 + i;
            strcpy_s(out[n].text, 160, commands[i]);
            strcpy_s(out[n].detail, 48, "komut");
            ++n;
        }
    for (int i = 0; i < ed.project.count && n < cap; ++i) {
        if (!ShMatch(ed.project.entries[i].id, sh.query) && !ShMatch(ed.project.entries[i].file, sh.query)) continue;
        out[n].kind = 1;
        out[n].arg = i;
        strcpy_s(out[n].text, 160, ed.project.entries[i].id);
        strcpy_s(out[n].detail, 48, ShTypeName(ed.project.entries[i].type));
        ++n;
    }
    return n;
}

static void ShOpenRole(int role) {
    sh.role = role;
    sh.screen = SH_ROLE;
    sh.selected_asset = -1;
}
#include "shell_bar.c" // Eksikler 10: git, kaydet, oynat, sorunlar, bildirimler, kisayollar
#include "shell_export.c" // 28.8: yapay zeka icin paket penceresi

static void ShRun(const ShResult* r) {
    sh.palette = false;
    shu.focus = 0;
    if (r->kind == 1) {
        if (ShGoAsset(r->arg)) return; // icerigin kendi rolunde acilir
        sh.request = SH_REQ_OPEN_ASSET;
        sh.request_arg = r->arg;
        return;
    }
    if (r->arg < SH_ROLES)
        ShOpenRole(r->arg);
    else if (r->arg == 100)
        sh.screen = SH_START;
    else if (r->arg == 102) {
        if (ShProjectOpen()) (void)ShBackupOpen(NULL);
    } else if (r->arg == 103)
        ShCrashFolderOpen();
    else if (r->arg == 104)
        (void)ShSaveAll(false);
    else if (r->arg == 105)
        (void)ShPlay(SH_PLAY_GAME);
    else if (r->arg == 106)
        ShPanelOpen(SHW_PROBLEMS);
    else if (r->arg == 107)
        ShPanelOpen(SHW_HELP);
    else if (r->arg == 108)
        (void)ShPublish();
    else {
        sh.request = SH_REQ_CLASSIC;
        sh.request_arg = sh.screen == SH_ROLE ? sh_roles[sh.role].classic : ed.role;
    }
}

// Alttaki ekrani karartir (palet ve menuler icin).
static void ShDarken(int keep) {
    GameOffscreenBuffer* b = shu.target;
    if (!b || !b->memory) return;
    for (int y = 0; y < b->height; ++y) {
        u32* row = (u32*)((unsigned char*)b->memory + (size_t)y * (size_t)b->pitch);
        for (int x = 0; x < b->width; ++x) {
            u32 c = row[x];
            row[x] = ((((c >> 16) & 255) * (u32)keep >> 8) << 16) | ((((c >> 8) & 255) * (u32)keep >> 8) << 8) |
                     ((c & 255) * (u32)keep >> 8);
        }
    }
}
// Ctrl+P paleti: ortada arama kutusu ve sonuc listesi. Ok tuslari secer, Enter calistirir, Esc kapatir.
static void ShPalette(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    (void)h;
    ShDarken(110);
    f32 pw = fminf(ShDp(620), w - ShDp(40)), row_h = ShDp(32);
    ShResult before[SH_RESULTS];
    int shown = ShResults(before, SH_RESULTS);
    ShRect box = {(w - pw) * 0.5f, ShDp(72), pw,
                  ShDp(60) + (f32)(shown ? shown : 1) * row_h + ShDp(12)}; // sonuc sayisina gore
    ShFillRound((ShRect){box.x, box.y + ShDp(4), box.w, box.h}, 10, 0x080808);
    ShFillRound(box, 9, ShMix(t->border, 0xFFFFFF, 0.06f));
    ShFillRound(ShInset(box, 1), 8, t->panel);
    uint64_t input = ShId("palette.input", 0);
    shu.focus = input;
    ShRect field = {box.x + ShDp(12), box.y + ShDp(12), box.w - ShDp(24), ShDp(36)};
    if (ShIconReady()) {
        ShIcon((ShRect){field.x, field.y, ShDp(20), field.h}, SHI_SEARCH, 14, t->dim);
        field.x += ShDp(26), field.w -= ShDp(26);
    }
    if (ShTextBox(input, field, sh.query, sizeof(sh.query), "Oda, diyalog, rol ya da komut ara…")) sh.palette_select = 0;
    ShFill((ShRect){box.x + 1, box.y + ShDp(56), box.w - 2, 1}, t->border);
    ShResult results[SH_RESULTS];
    int count = ShResults(results, SH_RESULTS);
    if (shu.in.down_key && sh.palette_select < count - 1) ++sh.palette_select;
    if (shu.in.up && sh.palette_select > 0) --sh.palette_select;
    if (sh.palette_select >= count) sh.palette_select = count ? count - 1 : 0;
    for (int i = 0; i < count; ++i) {
        ShRect row = {box.x + ShDp(4), box.y + ShDp(62) + (f32)i * row_h, box.w - ShDp(8), row_h};
        u32 icon = results[i].kind == 1 ? ShTypeIcon(ed.project.entries[results[i].arg].type)
                   : results[i].arg < SH_ROLES ? sh_role_icons[results[i].arg]
                                               : SHI_CHEVRON_RIGHT;
        if (ShListItemIcon(ShId("palette.row", i), row, icon, 0, results[i].text, results[i].detail, i == sh.palette_select)) {
            ShRun(&results[i]);
            return;
        }
    }
    if (!count)
        ShTextIn(SH_FONT_BODY, (ShRect){box.x + ShDp(20), box.y + ShDp(64), box.w - ShDp(40), ShDp(30)}, 13, t->dim, "Sonuç yok",
                 SH_ALIGN_LEFT);
    if (shu.in.enter && count) {
        ShRun(&results[sh.palette_select]);
        return;
    }
    if (shu.in.escape || (shu.in.pressed && !ShHover(box))) {
        sh.palette = false;
        shu.focus = 0;
    }
}

// --- Baslangic ekrani --------------------------------------------------------------------------------------------------

static void ShStartScreen(f32 w, f32 h) {
    const ShTheme* t = &shu.theme;
    f32 margin = ShDp(40);
    f32 x = margin, y = ShDp(36);
    // Marka: pirinc karo + ad; altinda acik proje.
    ShRect mark = {x, y + ShDp(2), ShDp(34), ShDp(34)};
    ShFillRound(mark, 8, t->accent);
    ShTextIn(SH_FONT_BOLD, mark, 18, t->accent_text, "M", SH_ALIGN_CENTER);
    ShTextIn(SH_FONT_BOLD, (ShRect){x + ShDp(46), y - ShDp(2), w - 2 * margin - ShDp(46), ShLineHeight(22)}, 22, t->text,
             "MAG Engine", SH_ALIGN_LEFT);
    char line[200];
    if (ShProjectOpen())
        sprintf_s(line, sizeof(line), "Açık proje: %s", sh.project_name);
    else
        strcpy_s(line, sizeof(line), "Proje açık değil");
    ShTextIn(SH_FONT_BODY, (ShRect){x + ShDp(46), y + ShLineHeight(22) - ShDp(4), w - 2 * margin - ShDp(46), ShLineHeight(13)},
             13, t->dim, line, SH_ALIGN_LEFT);
    y += ShDp(36) + ShDp(36);

    // Sol sutun: proje islemleri ve son projeler. Dar pencerede ust uste.
    bool narrow = w < ShDp(900);
    f32 column = narrow ? w - 2 * margin : fminf(ShDp(280), w * 0.26f);
    f32 cy = y;
    if (ShButtonIcon(ShId("start.open", 0), (ShRect){x, cy, column, ShDp(38)}, SHI_FOLDER_OPEN, "Proje aç…", SH_BUTTON_PRIMARY,
                     false))
        sh.request = SH_REQ_OPEN_PROJECT;
    cy += ShDp(46);
    if (ShButtonIcon(ShId("start.new", 0), (ShRect){x, cy, column, ShDp(38)}, SHI_ADD, "Yeni proje…", SH_BUTTON_NORMAL, false))
        sh.request = SH_REQ_NEW_PROJECT;
    cy += ShDp(46);
    if (ShButtonIcon(ShId("start.guide", 0), (ShRect){x, cy, column, ShDp(38)}, SHI_BOOK, "Kullanım kılavuzu", SH_BUTTON_NORMAL, false))
        (void)ShGuideOpen();
    cy += ShDp(60);
    if (!narrow) {
        ShTextIn(SH_FONT_BOLD, (ShRect){x, cy, column, ShDp(22)}, 13, t->text, "Son projeler", SH_ALIGN_LEFT);
        cy += ShDp(28);
        for (int i = 0; i < sh.recent_count && cy + ShDp(34) < h - ShDp(60); ++i) {
            char name[128];
            ShProjectName(sh.recent[i], name, sizeof(name));
            if (ShListItemIcon(ShId("start.recent", i), (ShRect){x - ShDp(4), cy, column + ShDp(8), ShDp(32)}, SHI_FOLDER, 0, name,
                               NULL, false)) {
                sh.request = SH_REQ_RECENT;
                sh.request_arg = i;
            }
            cy += ShDp(34);
        }
        if (!sh.recent_count) ShTextIn(SH_FONT_BODY, (ShRect){x, cy, column, ShDp(24)}, 13, t->dim, "Henüz yok", SH_ALIGN_LEFT);
    }

    // Rol kartlari: genislige gore 2-4 sutun.
    f32 gx = narrow ? x : x + column + ShDp(48), gy = narrow ? cy : y;
    f32 gw = w - gx - margin;
    if (!narrow) ShFill((ShRect){gx - ShDp(24), y, 1, h - y - ShDp(64)}, t->border); // sutun ayiraci
    ShTextIn(SH_FONT_BOLD, (ShRect){gx, gy, gw, ShDp(22)}, 15, t->text, "Rolünü seç", SH_ALIGN_LEFT);
    gy += ShDp(24);
    ShTextIn(SH_FONT_BODY, (ShRect){gx, gy, gw, ShDp(20)}, 13, t->dim,
             "Her rolün kendi sade ekranı var; üstteki rol düğmesinden istediğin an değiştirebilirsin.", SH_ALIGN_LEFT);
    gy += ShDp(34);
    // Sutun sayisi: kart en az 200 dp genis ve 110 dp yuksek kalacak en cok sutun; olmazsa en yuksek karti veren.
    f32 gap = ShDp(16), avail = h - gy - ShDp(56);
    int columns = 2;
    f32 cw = 0, ch = 0, best = -1;
    for (int c = 4; c >= 2; --c) {
        f32 w_try = (gw - gap * (f32)(c - 1)) / (f32)c;
        int r_try = (SH_ROLES + c - 1) / c;
        f32 h_try = fminf(ShDp(170), (avail - gap * (f32)(r_try - 1)) / (f32)r_try);
        bool good = w_try >= ShDp(200) && h_try >= ShDp(110);
        if (good) {
            columns = c;
            cw = w_try;
            ch = h_try;
            break;
        }
        if (h_try > best) {
            best = h_try;
            columns = c;
            cw = w_try;
            ch = h_try;
        }
    }
    for (int k = 0; k < SH_ROLES; ++k) {
        const int i = sh_role_order[k];
        ShRect card = {gx + (f32)(k % columns) * (cw + gap), gy + (f32)(k / columns) * (ch + gap), cw, ch};
        sh.r_cards[i] = card;
        if (ShRoleCard(ShId("start.role", i), card, sh_roles[i].name, sh_roles[i].text, sh_roles[i].color, sh_role_icons[i]))
            ShOpenRole(i);
    }
    ShTextIn(SH_FONT_BODY, (ShRect){margin, h - ShDp(40), w - 2 * margin, ShDp(24)}, 12, t->dim,
             "Ctrl+P ile her şeyi ara: oda, diyalog, rol ya da komut.", SH_ALIGN_LEFT);
}

// --- Rol ekrani --------------------------------------------------------------------------------------------------------

// Yerlesim: ust serit; yanda varliklar; onizleme sagda, solda, altta ya da ayri pencerede; sorunlar calisma alaninin altinda
// (onizleme alttaysa varliklarin altinda). Olculer pencereye sigacak bicimde kisilir; calisma alani en az 240 dp kalir.
enum { SH_INNER_BROWSER = 15 }; // sh_inner yuvasi: seviye rolunun alt gorsel tarayicisi (dp)
static bool ShLevelBrowser(void) {
    return sh.role == SH_ROLE_LEVEL && ShProjectOpen() && lv.mode == LV_MODE_OBJECTS;
}
enum { SH_GAP = 4, SH_TOP = 46 }; // paneller arasi bosluk ve ust cubuk yuksekligi (dp)
static void ShRoleLayout(f32 w, f32 h, const ShPanels* p) {
    f32 gap = ShDp(SH_GAP), top = ShDp(SH_TOP);
    sh.r_top = (ShRect){0, 0, w, top};
    f32 body_y = top + gap, body_h = h - body_y - gap;
    f32 side = ShDp(p->side), preview = sh.preview == SH_PREVIEW_LEFT || sh.preview == SH_PREVIEW_RIGHT ? ShDp(p->preview) : 0;
    // Orta alan once genisligin %30'unu alir (onizleme ayiriciyla buyutulebilir); yan paneller en az 200/280 dp kalir; orta
    // en az 240 dp.
    f32 room = w - 4 * gap - fmaxf(ShDp(240), w * 0.3f);
    if (side + preview > room) {
        f32 k = room / (side + preview);
        side = fmaxf(side * k, fminf(side, ShDp(200)));
        preview = preview > 0 ? fmaxf(preview * k, fminf(preview, ShDp(280))) : 0;
    }
    room = w - 4 * gap - ShDp(240);
    if (side + preview > room) {
        f32 k = room / (side + preview);
        side *= k;
        preview *= k;
    }
    f32 bottom = fminf(ShDp(p->bottom), body_h * 0.4f);
    // Alt panel: seviye rolunun Nesneler kipinde gorsel tarayicisi (Unity'nin Project penceresi gibi, en az 260 dp);
    // senaristte sorunlar; obur rollerde ince serit (calisma alani buyuk kalsin).
    if (ShLevelBrowser())
        bottom = fminf(ShDp(sh_inner[SH_INNER_BROWSER] > 0 ? sh_inner[SH_INNER_BROWSER] : 260), body_h * 0.7f);
    else if (sh.role != SH_ROLE_STORY && ShProjectOpen())
        bottom = ShDp(28);
    f32 x = gap;
    if (sh.preview == SH_PREVIEW_LEFT) {
        sh.r_preview = (ShRect){x, body_y, preview, body_h};
        x += preview + gap;
    }
    sh.r_side = (ShRect){x, body_y, side, body_h};
    x += side + gap;
    f32 center_w = w - gap - x - (sh.preview == SH_PREVIEW_RIGHT ? preview + gap : 0);
    if (sh.preview == SH_PREVIEW_RIGHT) sh.r_preview = (ShRect){x + center_w + gap, body_y, preview, body_h};
    if (sh.preview == SH_PREVIEW_BOTTOM) {
        f32 ph = fminf(ShDp(p->preview) * 0.6f, body_h * 0.45f);
        sh.r_center = (ShRect){x, body_y, center_w, body_h - ph - gap};
        sh.r_preview = (ShRect){x, body_y + sh.r_center.h + gap, center_w, ph};
        sh.r_side.h = body_h - bottom - gap;
        sh.r_bottom = (ShRect){sh.r_side.x, sh.r_side.y + sh.r_side.h + gap, sh.r_side.w, bottom};
        return;
    }
    if (sh.preview == SH_PREVIEW_WINDOW) sh.r_preview = (ShRect){0, 0, 0, 0};
    sh.r_center = (ShRect){x, body_y, center_w, body_h - bottom - gap};
    sh.r_bottom = (ShRect){x, body_y + sh.r_center.h + gap, center_w, bottom};
}

// "Daha fazla" menusunun ogeleri (sira testlerde kullanilir: ShFieldRect(ShId("sh.menu", sira))).
enum { SH_MORE_CLASSIC, SH_MORE_START, SH_MORE_PUBLISH, SH_MORE_BACKUP, SH_MORE_REPORTS, SH_MORE_PLACE, SH_MORE_BIGGER = SH_MORE_PLACE + SH_PREVIEW_PLACES, SH_MORE_SMALLER, SH_MORE_RESET, SH_MORE_GUIDE, SH_MORE_HELP, SH_MORE_ITEMS };
static void ShTopBar(void) {
    const ShTheme* t = &shu.theme;
    const ShRoleInfo* role = &sh_roles[sh.role];
    ShRect bar = sh.r_top;
    ShFill(bar, t->header);
    f32 h = ShDp(32), y = (bar.h - h) * 0.5f, x = ShDp(8);
    // Marka: baslangic ekranina doner. Proje adi: proje menusu (klasor, paketle, yedekler, son projeler).
    const char* project = sh.project_name[0] ? sh.project_name : "MAG Engine";
    ShRect home = {x, y, ShDp(34), h};
    uint64_t home_id = ShId("top.home", 0);
    ShFieldSeen(home_id, home);
    if (ShClick(home_id, home)) sh.screen = SH_START;
    if (ShHover(home)) ShFillRound(home, 4, t->hover);
    ShRect mark = {home.x + ShDp(6), y + (h - ShDp(22)) * 0.5f, ShDp(22), ShDp(22)};
    ShFillRound(mark, 5, t->accent);
    ShTextIn(SH_FONT_BOLD, mark, 12, t->accent_text, "M", SH_ALIGN_CENTER);
    f32 pw = fminf(ShTextWidth(SH_FONT_BOLD, project, 13) + ShDp(2), ShDp(bar.w < ShDp(1200) ? 130.0f : 200.0f));
    home.w += ShProjectMenu((ShRect){home.x + home.w, y, pw + ShDp(30), h}, project);
    x = home.x + home.w + ShDp(4);
    ShTextIn(SH_FONT_BODY, (ShRect){x, y, ShDp(10), h}, 14, t->border, "/", SH_ALIGN_CENTER);
    x += ShDp(14);
    // Rol secici: simge, ad, ok; tiklayinca rol listesi.
    uint64_t roles_id = ShId("top.roles", 0);
    f32 rw = ShDp(34) + fminf(ShTextWidth(SH_FONT_BOLD, role->name, 13), ShDp(220)) + ShDp(26);
    ShRect pick = {x, y, rw, h};
    ShFieldSeen(roles_id, pick);
    bool menu_open = shf.popup == roles_id;
    if (ShClick(roles_id, pick)) {
        static const char* names[SH_ROLES];
        for (int i = 0; i < SH_ROLES; ++i) names[i] = sh_roles[sh_role_order[i]].name;
        ShFieldMenuOpen(roles_id, pick.x, pick.y + pick.h, names, SH_ROLES);
    }
    if (ShHover(pick) || menu_open) ShFillRound(pick, 4, menu_open ? t->pressed : t->hover);
    ShIcon((ShRect){pick.x + ShDp(8), y, ShDp(18), h}, sh_role_icons[sh.role], 14, role->color);
    ShTextIn(SH_FONT_BOLD, (ShRect){pick.x + ShDp(32), y, rw - ShDp(56), h}, 13, t->text, role->name, SH_ALIGN_LEFT);
    ShFieldChevron((ShRect){pick.x + rw - ShDp(22), y, ShDp(16), h}, t->dim);
    int picked = -1;
    if (ShFieldMenuPicked(roles_id, &picked) && picked >= 0 && picked < SH_ROLES) ShOpenRole(sh_role_order[picked]);
    x += rw + ShDp(12);
    // Sag: daha fazla menusu (klasik gorunum, baslangic, onizleme yeri, yazi boyu).
    uint64_t more_id = ShId("top.more", 0);
    ShRect more = {bar.w - ShDp(8) - h, y, h, h};
    ShFieldSeen(more_id, more);
    if (ShButtonIcon(more_id, more, SHI_MORE, NULL, SH_BUTTON_QUIET, shf.popup == more_id)) {
        static char items[SH_MORE_ITEMS][64];
        static const char* list[SH_MORE_ITEMS];
        int now = sh.ui_scale ? sh.ui_scale : SH_UI_SCALE;
        strcpy_s(items[SH_MORE_CLASSIC], 64, "Klasik görünüm");
        strcpy_s(items[SH_MORE_START], 64, "Başlangıç ekranı");
        strcpy_s(items[SH_MORE_PUBLISH], 64, "Oyunu paketle (dist)");
        strcpy_s(items[SH_MORE_BACKUP], 64, "Yedekler…");
        strcpy_s(items[SH_MORE_REPORTS], 64, "Hata raporları klasörü");
        for (int i = 0; i < SH_PREVIEW_PLACES; ++i)
            sprintf_s(items[SH_MORE_PLACE + i], 64, "%s  %s", i == sh.preview ? "✓" : "   ", sh_preview_names[i]);
        sprintf_s(items[SH_MORE_BIGGER], 64, "Yazıyı büyüt  (%%%d)", now);
        strcpy_s(items[SH_MORE_SMALLER], 64, "Yazıyı küçült");
        strcpy_s(items[SH_MORE_RESET], 64, "Panelleri varsayılana döndür");
        strcpy_s(items[SH_MORE_GUIDE], 64, "Kullanım kılavuzu");
        strcpy_s(items[SH_MORE_HELP], 64, "Kısayollar\tF1");
        for (int i = 0; i < SH_MORE_ITEMS; ++i) list[i] = items[i];
        ShFieldMenuOpen(more_id, bar.w - ShDp(8) - ShDp(220), more.y + more.h, list, SH_MORE_ITEMS);
    }
    if (ShFieldMenuPicked(more_id, &picked)) {
        int now = sh.ui_scale ? sh.ui_scale : SH_UI_SCALE, next = now;
        if (picked == SH_MORE_CLASSIC) {
            sh.request = SH_REQ_CLASSIC;
            sh.request_arg = role->classic;
        } else if (picked == SH_MORE_START)
            sh.screen = SH_START;
        else if (picked == SH_MORE_PUBLISH && ShProjectOpen())
            (void)ShPublish();
        else if (picked == SH_MORE_BACKUP && ShProjectOpen())
            (void)ShBackupOpen(NULL);
        else if (picked == SH_MORE_REPORTS)
            ShCrashFolderOpen();
        else if (picked >= SH_MORE_PLACE && picked < SH_MORE_PLACE + SH_PREVIEW_PLACES) {
            sh.preview = picked - SH_MORE_PLACE;
            ShSettingsSave();
        } else if (picked == SH_MORE_BIGGER)
            next = now + 15;
        else if (picked == SH_MORE_SMALLER)
            next = now - 15;
        else if (picked == SH_MORE_RESET) { // bu rolun panelleri, ic ayiricilar ve kapatilmis bolumler
            ShPanelsDefault(&sh.panels[sh.role]);
            memset(sh_inner, 0, sizeof(sh_inner));
            sh_section_count = 0;
            ShSettingsSave();
            ShToast("Paneller varsayılan ölçülerine döndü.");
        } else if (picked == SH_MORE_GUIDE)
            (void)ShGuideOpen();
        else if (picked == SH_MORE_HELP)
            ShPanelOpen(SHW_HELP);
        next = next < 85 ? 85 : next > 190 ? 190 : next;
        if (next != now) {
            sh.ui_scale = next;
            ShSettingsSave();
        }
    }
    // Sag grup: Oyna, kayit durumu, geri al / yinele, sorunlar, bildirimler, notlar.
    f32 right = more.x - ShDp(4);
    const bool wide = bar.w > ShDp(1280); // darda yalniz simgeler
    if (ShProjectOpen()) right = ShBarActions(right, y, h, wide);
    // 27.5b: Geri al / Yinele dugmeleri (Ctrl+Z / Ctrl+Y ile ayni); yapilacak adim yoksa soluk.
    if (ShProjectOpen()) {
        for (int k = 1; k >= 0; --k) {
            bool redo = k == 1, any = EdUndoNext(redo) != ED_UNDO_NONE;
            uint64_t id = ShId(redo ? "top.redo" : "top.undo", 0);
            ShRect b = {right - h, y, h, h};
            ShFieldSeen(id, b);
            bool clicked = ShClick(id, b);
            if (any && ShHover(b)) ShFillRound(b, 4, shu.active == id ? t->pressed : t->hover);
            ShIcon(b, redo ? SHI_REDO : SHI_UNDO, 14, any ? t->text : ShMix(t->dim, t->header, 0.5f));
            if (clicked && any) ShUndo(redo);
            right = b.x - ShDp(2);
        }
        right = ShBarAlerts(right - ShDp(4), y, h);
    }
    // Ekip notlari (kullanici istegi): arama kutusunun saginda, her rolde; sayi bulunulan yerin notlari.
    if (ShProjectOpen()) {
        char label[32];
        int here = ShNotesCount(0);
        if (here) snprintf(label, sizeof(label), "Notlar %d", here);
        else snprintf(label, sizeof(label), "Notlar");
        if (!wide) label[0] = 0;
        f32 nw = wide ? ShButtonIconWidth(label) : h;
        uint64_t notes_id = ShId("top.notes", 0);
        ShRect nb = {right - nw, y, nw, h};
        if (nb.x > x + ShDp(160)) {
            ShFieldSeen(notes_id, nb);
            if (ShButtonIcon(notes_id, nb, SHI_CHAT, wide ? label : NULL, SH_BUTTON_QUIET, shn.open)) {
                if (shn.open) shn.open = false;
                else ShNotesOpen(0);
            }
            right = nb.x - ShDp(4);
        }
    }
    // Ortada arama kutusu (Ctrl+P paleti).
    right -= ShDp(6);
    f32 sw = fminf(ShDp(440), right - x);
    f32 sx = fmaxf(x, (bar.w - sw) * 0.5f);
    if (sx + sw > right) sw = right - sx;
    uint64_t search_id = ShId("top.search", 0);
    if (sw > ShDp(150)) {
        ShRect search = {sx, y, sw, h};
        ShFieldSeen(search_id, search);
        if (ShClick(search_id, search)) {
            sh.palette = true;
            sh.query[0] = 0;
            sh.palette_select = 0;
        }
        bool hover = ShHover(search);
        ShFillRound(search, 4, hover ? ShMix(t->border, 0xFFFFFF, 0.08f) : t->border);
        ShFillRound(ShInset(search, 1), 3, hover ? ShMix(t->panel, 0xFFFFFF, 0.02f) : t->panel);
        f32 tx = search.x + ShDp(10);
        if (ShIconReady()) {
            ShIcon((ShRect){tx, y, ShDp(16), h}, SHI_SEARCH, 13, t->dim);
            tx += ShDp(24);
        }
        f32 key_w = ShTextWidth(SH_FONT_BODY, "Ctrl P", 11) + ShDp(12);
        bool key = sw > ShDp(260);
        ShPvLine((ShRect){tx, y, search.x + search.w - tx - (key ? key_w + ShDp(14) : ShDp(8)), h}, 13, t->dim,
                 "Ara: oda, diyalog, komut…");
        if (key) {
            ShRect cap = {search.x + search.w - key_w - ShDp(7), y + ShDp(7), key_w, h - ShDp(14)};
            ShFillRound(cap, 3, t->border);
            ShFillRound(ShInset(cap, 1), 2, t->panel_alt);
            ShTextIn(SH_FONT_BODY, cap, 11, t->dim, "Ctrl P", SH_ALIGN_CENTER);
        }
    } else if (right - x > h) {
        ShRect search = {right - h, y, h, h};
        ShFieldSeen(search_id, search);
        if (ShButtonIcon(search_id, search, SHI_SEARCH, NULL, SH_BUTTON_QUIET, false)) {
            sh.palette = true;
            sh.query[0] = 0;
            sh.palette_select = 0;
        }
    }
}

// Varliklar: rolun turleri sirasiyla gruplar (baslik + okunur adlar, tur simgesi). Teker kaydirir.
// Varlik listesinden surukle-birak: seviye tuvaline gorsel (nesne olur, nesnenin ustune birakilinca gorseli degisir)
// ya da sablon (yaratik). Hayalet en ustte, ShRoleScreen'in sonunda.
static int sh_drag_asset = -1;
static f32 sh_drag_x, sh_drag_y;
static void ShAssetsPanel(void) {
    const ShTheme* t = &shu.theme;
    int total = 0;
    if (ShProjectOpen())
        for (int i = 0; i < ed.project.count; ++i) total += ShRoleOwns(sh.role, ed.project.entries[i].type);
    char note[16] = "";
    if (total) sprintf_s(note, sizeof(note), "%d", total);
    ShRect inner = ShPanel(sh.r_side, "Varlıklar");
    const ShRoleInfo* role = &sh_roles[sh.role];
    // 27.5b: baslikta + (rolun yeni icerik turleri) ve sayi.
    static int new_types[16];
    int new_count = 0;
    if (ShProjectOpen())
        for (int k = 0; k < role->type_count && new_count < 16; ++k)
            if (EdCanCreate((MagContentType)role->types[k])) new_types[new_count++] = role->types[k];
    f32 head_right = sh.r_side.x + sh.r_side.w - ShDp(8);
    if (new_count) {
        uint64_t add_id = ShId("assets.add", 0);
        ShRect add = {head_right - ShDp(28), sh.r_side.y + ShDp(4), ShDp(28), ShDp(SH_PANEL_HEAD) - ShDp(8)};
        ShFieldSeen(add_id, add);
        if (ShButtonIcon(add_id, add, SHI_ADD, NULL, SH_BUTTON_QUIET, shf.popup == add_id)) {
            static char names[16][64];
            static const char* items[16];
            for (int k = 0; k < new_count; ++k) {
                sprintf_s(names[k], 64, "Yeni %s…", ShNewLabel(new_types[k]));
                items[k] = names[k];
            }
            ShFieldMenuOpen(add_id, add.x + add.w - ShDp(220), add.y + add.h, items, new_count);
        }
        int picked = -1;
        if (ShFieldMenuPicked(add_id, &picked) && picked >= 0 && picked < new_count) ShAskNew(new_types[picked]);
        head_right = add.x - ShDp(4);
    }
    if (note[0]) {
        f32 nw = ShTextWidth(SH_FONT_BODY, note, 12) + ShDp(2);
        ShTextIn(SH_FONT_BODY, (ShRect){head_right - nw, sh.r_side.y, nw, ShDp(SH_PANEL_HEAD)}, 12, t->dim, note, SH_ALIGN_RIGHT);
    }
    if (!ShProjectOpen()) {
        ShTextWrap(SH_FONT_BODY, ShInset(inner, 12), 13, t->dim, "Proje açık değil. Başlangıç ekranından bir proje aç.", 3);
        return;
    }
    if (!total) {
        ShTextWrap(SH_FONT_BODY, ShInset(inner, 12), 13, t->dim, new_count ? "Bu role ait içerik yok. Başlıktaki + ile ekle." : "Bu rolün kendi içerik türü yok. Bir şeyi bulup açmak için Ctrl+P.", 3);
        return;
    }
    ShRect list = {inner.x, inner.y, inner.w, inner.h - ShDp(6)};
    f32 row_h = ShDp(28), head_h = ShDp(26), content = 0;
    // Arama (Ctrl+F): ada ve kimlige gore suzer; Enter ilk sonuca gider, Esc temizler.
    if (total > 8 || sh.asset_query[0] || shu.focus == ShId("assets.find", 0) || shu.in.find) {
        const uint64_t find = ShId("assets.find", 0);
        const ShRect box = {list.x + ShDp(8), list.y + ShDp(2), list.w - ShDp(16), ShDp(28)};
        if (shu.in.find && sh.role != SH_ROLE_STORY && sh.role != SH_ROLE_CODE) shu.focus = find, shu.in.find = false; // o rollerin kendi aramasi var
        if (shu.focus == find && shu.in.escape) shu.in.escape = false, sh.asset_query[0] = 0, shu.focus = 0;
        if (shu.focus == find && shu.in.enter) {
            shu.in.enter = false;
            for (int k = 0, done = 0; k < role->type_count && !done; ++k)
                for (int i = 0; i < ed.project.count && !done; ++i)
                    if (ed.project.entries[i].type == (MagContentType)role->types[k] && ShAssetMatch(i)) done = ShGoAsset(i);
            shu.focus = 0;
        }
        ShFieldSeen(find, box);
        if (ShTextBox(find, box, sh.asset_query, sizeof(sh.asset_query), "Ara (Ctrl+F)")) sh.asset_scroll = 0;
        list.y += ShDp(34), list.h -= ShDp(34);
    }
    // 27.5b: sag tik menusu ve kisayollar (fare listedeyken; secili varlik).
    static int menu_asset = -1;
    uint64_t menu_id = ShId("assets.menu", 0);
    enum { AM_OPEN, AM_RENAME, AM_DUPLICATE, AM_USES, AM_EXPORT, AM_LINE, AM_DELETE, AM_PALETTE, AM_RELIEF, AM_REIMPORT, AM_COUNT };
    int action = -1;
    if (ShFieldMenuPicked(menu_id, &action) && menu_asset >= 0 && menu_asset < ed.project.count) {
        if (action == AM_OPEN)
            (void)ShGoAsset(menu_asset);
        else if (action == AM_USES)
            ShUsesOpen(menu_asset);
        else if (action == AM_EXPORT)
            (void)ShSaveAll(true), EdExportAsset(menu_asset); // diskteki hal okunur
        else if (action == AM_PALETTE)
            (void)ShPaletteOpen(menu_asset, 1, NULL, NULL);
        else if (action == AM_RELIEF) {
            const int image = EdReliefImageOf(menu_asset);
            const bool had = image >= 0 && EdReliefAsset(image) >= 0;
            const bool ok = image >= 0 && (had ? EdReliefLink(image, -1, 100) : EdReliefMake(image));
            ShToast(!ok ? (image < 0 ? "Çizimi okunamadı." : ed.error)
                    : had ? "Kabartı bağı kalktı; resmi projede duruyor. Ctrl+Z geri alır."
                          : "Kabartı çizimden üretildi: karanlık odada ışık çizimin eğimine göre vurur.");
        } else if (action == AM_REIMPORT)
            sh.request = SH_REQ_REIMPORT_IMAGE, sh.request_arg = menu_asset;
        else if (action == AM_RENAME)
            ShAskRename(menu_asset);
        else if (action == AM_DUPLICATE)
            ShAskDuplicate(menu_asset);
        else if (action == AM_DELETE)
            ShAskDelete(menu_asset);
    }
    if (ShHover(list) && shu.focus == 0 && sh.selected_asset >= 0 && sh.selected_asset < ed.project.count) {
        ShInput* in = &shu.in;
        if (in->del) ShAskDelete(sh.selected_asset);
        if (in->f2) ShAskRename(sh.selected_asset);
        if (in->duplicate) ShAskDuplicate(sh.selected_asset);
        in->del = in->f2 = in->duplicate = false; // orta ekrana gitmez
    }
    for (int k = 0; k < role->type_count; ++k) {
        int n = 0;
        for (int i = 0; i < ed.project.count; ++i) n += ed.project.entries[i].type == (MagContentType)role->types[k] && ShAssetMatch(i);
        if (n) content += head_h + (f32)n * row_h + ShDp(6);
    }
    if (ShHover(list) && shu.in.wheel) sh.asset_scroll -= shu.in.wheel * row_h * 3;
    if (sh.asset_scroll > content - list.h) sh.asset_scroll = content - list.h;
    if (sh.asset_scroll < 0) sh.asset_scroll = 0;
    f32 y = list.y - sh.asset_scroll;
    for (int k = 0; k < role->type_count; ++k) {
        int type = role->types[k], n = 0;
        for (int i = 0; i < ed.project.count; ++i) n += ed.project.entries[i].type == (MagContentType)type && ShAssetMatch(i);
        if (!n) continue;
        if (y >= list.y - 0.5f && y + head_h <= list.y + list.h + 0.5f) {
            char count[12];
            sprintf_s(count, sizeof(count), "%d", n);
            ShTextIn(SH_FONT_BOLD, (ShRect){list.x + ShDp(14), y + ShDp(4), list.w - ShDp(60), head_h - ShDp(4)}, 12, t->dim,
                     ShTypeGroup(type), SH_ALIGN_LEFT);
            ShTextIn(SH_FONT_BODY, (ShRect){list.x + list.w - ShDp(54), y + ShDp(4), ShDp(40), head_h - ShDp(4)}, 11,
                     ShMix(t->dim, t->panel, 0.35f), count, SH_ALIGN_RIGHT);
        }
        y += head_h;
        for (int i = 0; i < ed.project.count; ++i) {
            if (ed.project.entries[i].type != (MagContentType)type || !ShAssetMatch(i)) continue;
            ShRect row = {list.x, y, list.w, row_h};
            y += row_h;
            if (row.y < list.y - 0.5f || row.y + row.h > list.y + list.h + 0.5f) continue;
            char name[96];
            ShFriendlyName(ed.project.entries[i].id, name, sizeof(name));
            if (ShHover(row) && ShHover(list) && shu.in.pressed) sh_drag_asset = i, sh_drag_x = shu.in.mx, sh_drag_y = shu.in.my;
            if (ShHover(row) && ShHover(list) && shu.in.rpressed) { // sag tik: sec + menu
                sh.selected_asset = menu_asset = i;
                static const char* items[AM_COUNT] = {"Aç", "Yeniden adlandır\tF2", "Çoğalt\tCtrl+D", "Nerede kullanılıyor…", "Yapay zekâ için paketle…", "-", "Sil\tDelete", "Paletler (renk değiştir)…", "", "Dosyadan yenile…"};
                const bool drawing = type == MAG_CONTENT_IMAGE || type == MAG_CONTENT_ANIMATION; // paleti yalniz cizimin olur
                items[AM_RELIEF] = drawing && EdReliefAsset(EdReliefImageOf(i)) >= 0 ? "Kabartıyı kaldır" : "Kabartı üret (ışıkta hacim)";
                ShFieldMenuOpen(menu_id, shu.in.mx, shu.in.my, items, type == MAG_CONTENT_IMAGE ? AM_COUNT : drawing ? AM_REIMPORT : AM_PALETTE);
                shu.in.rpressed = false;
            }
            const bool part = type == MAG_CONTENT_UI && EdUiIsComponent(i); // ekran degil, ekranlarda kullanilan parca
            if (ShListItemIcon(ShId("assets.row", i), row, part ? SHI_CUBE : ShTypeIcon(type), 0, name, part ? "bileşen" : NULL,
                               sh.selected_asset == i)) {
                if (sh.role == SH_ROLE_LEVEL && type == MAG_CONTENT_TEMPLATE)
                    LoSelectTemplate(i, ""); // seviye: sablonun paneli (zaten seciliyse de)
                else if (shu.in.double_click && sh.selected_asset == i)
                    (void)ShGoAsset(i);
                sh.selected_asset = i;
                if (ed.project.entries[i].type == MAG_CONTENT_ROOM) ShPvSetRoom(ed.project.entries[i].file); // onizleme bu odada
            }
        }
        y += ShDp(6);
    }
    if (content <= 0) ShPvLine((ShRect){list.x + ShDp(14), list.y, list.w - ShDp(24), ShDp(24)}, 12, t->dim, "Aramaya uyan içerik yok.");
    if (content > list.h) { // kaydirma cubugu
        f32 bh = fmaxf(ShDp(24), list.h * list.h / content), by = list.y + (list.h - bh) * sh.asset_scroll / (content - list.h);
        ShFillRound((ShRect){list.x + list.w - ShDp(5), by, ShDp(3), bh}, 1.5f, t->border);
    }
}

static void ShCenterPanel(void) {
    const ShTheme* t = &shu.theme;
    const ShRoleInfo* role = &sh_roles[sh.role];
    // Rol ekranlari basliksiz panelde (rol adi ust cubukta; ekranin kendi sekmeleri en ustte).
    ShRect area = ShInset(sh.r_center, 8);
    if (sh.role == SH_ROLE_LEVEL && ShProjectOpen()) { // 25.4a: oda ve tilemap boyama
        ShPanel(sh.r_center, NULL);
        LvLevelScreen(area, &sh.selected_asset);
        return;
    }
    if (sh.role == SH_ROLE_ANIMATION && ShProjectOpen()) { // 25.5a: hareket kutuphanesi, buyuk onizleme, zaman cizelgesi
        ShPanel(sh.r_center, NULL);
        AnScreen(area, &sh.selected_asset);
        return;
    }
    if (sh.role == SH_ROLE_STORY && ShProjectOpen()) { // 25.6a: diyalog tuvali, ozellikler
        ShPanel(sh.r_center, NULL);
        StScreen(area, &sh.selected_asset);
        return;
    }
    if (sh.role == SH_ROLE_SOUND && ShProjectOpen()) { // 25.7e: ses kutuphanesi, oda sesi, karistirici
        ShPanel(sh.r_center, NULL);
        SoScreen(area, &sh.selected_asset);
        return;
    }
    if (sh.role == SH_ROLE_UI && ShProjectOpen()) { // 25.9: ekranlar, tuval, ozellikler, HUD
        ShPanel(sh.r_center, NULL);
        UiScreen(area, &sh.selected_asset);
        return;
    }
    if (sh.role == SH_ROLE_CODE && ShProjectOpen()) { // 25.8: kod, hata ayiklama, API, sablonlar
        ShPanel(sh.r_center, NULL);
        CdScreen(area);
        return;
    }
    if (sh.role == SH_ROLE_TEST && ShProjectOpen()) { // 25.8: botlar, bulgular, isi haritasi, gerileme
        ShPanel(sh.r_center, NULL);
        TsScreen(area, &sh.selected_asset);
        return;
    }
    if (sh.role == SH_ROLE_CINEMA && ShProjectOpen()) { // Eksikler 8: ara sahneler
        ShPanel(sh.r_center, NULL);
        CvScreen(area, &sh.selected_asset);
        return;
    }
    ShRect inner = ShPanel(sh.r_center, NULL);
    // Proje acik degil: sade bos durum (rol simgesi, ad, aciklama, proje ac).
    ShRect text = ShInset(inner, 32);
    f32 y = text.y + ShDp(20);
    ShRect tile = {text.x, y, ShDp(44), ShDp(44)};
    ShFillRound(tile, 10, ShMix(t->panel, role->color, 0.16f));
    ShIcon(tile, sh_role_icons[sh.role], 21, role->color);
    y += ShDp(58);
    ShTextIn(SH_FONT_BOLD, (ShRect){text.x, y, text.w, ShLineHeight(20)}, 20, t->text, role->name, SH_ALIGN_LEFT);
    y += ShLineHeight(20) + ShDp(4);
    y += ShTextWrap(SH_FONT_BODY, (ShRect){text.x, y, text.w, ShDp(60)}, 14, t->dim, role->text, 3) + ShDp(18);
    f32 bw = fminf(ShDp(220), text.w);
    if (ShButtonIcon(ShId("center.open", 0), (ShRect){text.x, y, bw, ShDp(38)}, SHI_FOLDER_OPEN, "Proje aç…", SH_BUTTON_PRIMARY,
                     false))
        sh.request = SH_REQ_OPEN_PROJECT;
}

static void ShPreviewPanel(void) {
    if (sh.preview == SH_PREVIEW_WINDOW) return;
    ShRect inner = ShPanel(sh.r_preview, NULL); // denetim satiri basliktir
    ShPreviewView(ShInset(inner, 7));
}

static void ShProblemsPanel(void) {
    const ShTheme* t = &shu.theme;
    if (ShLevelBrowser()) {
        LoImages(sh.r_bottom);
        return;
    }
    if (sh.r_bottom.h < ShDp(40)) { // ince durum seridi
        ShRect r = sh.r_bottom;
        ShFillRound(r, 6, t->panel);
        bool bad = ed_problem_count > 0;
        char text[64];
        if (bad)
            sprintf_s(text, sizeof(text), "%d sorun", ed_problem_count);
        else
            strcpy_s(text, sizeof(text), "Sorun yok");
        f32 x = r.x + ShDp(10);
        if (ShIconReady()) {
            ShIcon((ShRect){x, r.y, ShDp(14), r.h}, bad ? SHI_WARNING : SHI_CHECK, 11, bad ? 0xE5C07B : 0x6CC28A);
            x += ShDp(20);
        }
        const uint64_t id = ShId("problems.strip", 0);
        ShTextIn(SH_FONT_BODY, (ShRect){x, r.y, r.x + r.w - x - ShDp(10), r.h}, 12, ShHover(r) ? t->text : t->dim, text, SH_ALIGN_LEFT);
        if (ShClick(id, r) && ShProjectOpen()) ShPanelOpen(SHW_PROBLEMS);
        return;
    }
    if (sh.role == SH_ROLE_STORY && ShProjectOpen()) { // 25.6a: tiklayinca dugume gider (sekmeler baslik)
        StProblemsPanel(ShInset(ShPanel(sh.r_bottom, NULL), 8));
        return;
    }
    ShRect inner = ShInset(ShPanel(sh.r_bottom, "Sorunlar"), 8);
    if (!ShProjectOpen()) return;
    if (!shw.open) ShPanelScroll(inner);
    ShProblemsList(inner, false);
}

// Ayiricilar: panel kenarlarindan suruklenir; birakilinca olcu kaydedilir.
static void ShSplitters(void) {
    ShPanels* p = &sh.panels[sh.role];
    f32 gap = ShDp(SH_GAP);
    bool dragging = shu.active != 0;
    ShSplitter(ShId("split.side", 0), (ShRect){sh.r_side.x + sh.r_side.w, sh.r_side.y, gap, sh.r_side.h}, true, &p->side, 160,
               600, 1.0f);
    if (sh.preview == SH_PREVIEW_RIGHT)
        ShSplitter(ShId("split.preview", 0), (ShRect){sh.r_preview.x - gap, sh.r_preview.y, gap, sh.r_preview.h}, true,
                   &p->preview, 200, 2400, -1.0f);
    if (sh.preview == SH_PREVIEW_LEFT)
        ShSplitter(ShId("split.preview", 0), (ShRect){sh.r_preview.x + sh.r_preview.w, sh.r_preview.y, gap, sh.r_preview.h}, true,
                   &p->preview, 200, 2400, 1.0f);
    if (ShLevelBrowser()) { // gorsel tarayicisinin kendi yuksekligi (ic ayiricilarla kaydedilir)
        f32 value = sh.r_bottom.h / shu.scale;
        uint64_t id = ShId("split.browser", 0);
        bool was = shu.active == id;
        if (ShSplitter(id, (ShRect){sh.r_bottom.x, sh.r_bottom.y - gap, sh.r_bottom.w, gap}, false, &value, 110, 900, -1.0f))
            sh_inner[SH_INNER_BROWSER] = value;
        if (was && shu.active != id) sh_inner_dirty = true;
    } else if (sh.r_bottom.h >= ShDp(40))
        ShSplitter(ShId("split.bottom", 0), (ShRect){sh.r_bottom.x, sh.r_bottom.y - gap, sh.r_bottom.w, gap}, false, &p->bottom, 80,
                   500, -1.0f);
    if ((dragging && shu.in.released) || sh_inner_dirty || sh_sections_dirty) {
        sh_inner_dirty = sh_sections_dirty = false;
        ShSettingsSave();
    }
}

static void ShAssetDrag(void) {
    if (sh_drag_asset < 0) return;
    if (sh_drag_asset >= ed.project.count) {
        sh_drag_asset = -1;
        return;
    }
    const MagContent* c = &ed.project.entries[sh_drag_asset];
    bool moved = fabsf(shu.in.mx - sh_drag_x) + fabsf(shu.in.my - sh_drag_y) > ShDp(8);
    bool droppable = sh.role == SH_ROLE_LEVEL && ed.loaded && (c->type == MAG_CONTENT_IMAGE || c->type == MAG_CONTENT_TEMPLATE);
    const bool cinema = sh.role == SH_ROLE_CINEMA && ed_cine.ok && (c->type == MAG_CONTENT_IMAGE || c->type == MAG_CONTENT_ANIMATION || c->type == MAG_CONTENT_SOUND);
    droppable |= cinema;
    if (moved && shu.in.down && droppable) {
        char ref[80], name[96];
        sprintf_s(ref, sizeof(ref), "@%s", c->id);
        ShRect g = {shu.in.mx - ShDp(24), shu.in.my - ShDp(24), ShDp(48), ShDp(48)};
        if (c->type == MAG_CONTENT_IMAGE)
            ShThumb(g, ref);
        else {
            ShFriendlyName(c->id, name, sizeof(name));
            ShRect b = {shu.in.mx + ShDp(8), shu.in.my - ShDp(12), ShDp(140), ShDp(24)};
            ShFillRound(b, 4, shu.theme.accent);
            ShPvLine(ShInset(b, 4), 12, shu.theme.accent_text, name);
        }
    }
    if (shu.in.released || !shu.in.down) {
        if (moved && cinema && (ShHover(cv.canvas_rect) || ShHover(cv.tl_rect))) (void)CvDropAsset(sh_drag_asset, shu.in.mx, shu.in.my);
        if (moved && droppable && !cinema && ShHover(lv.canvas_rect) && (lv.mode == LV_MODE_OBJECTS || lv.mode == LV_MODE_TILES)) {
            f32 wx = LoWorldX(shu.in.mx), wy = LoWorldY(shu.in.my);
            lv.mode = LV_MODE_OBJECTS;
            if (c->type == MAG_CONTENT_IMAGE)
                LoPlaceImage(sh_drag_asset, wx, wy);
            else {
                lo.place = LO_PLACE_SPAWN, lo.place_arg = sh_drag_asset;
                LoPlace(wx, wy);
            }
        }
        sh_drag_asset = -1;
    }
}
static void ShRoleScreen(f32 w, f32 h) {
    ShRoleLayout(w, h, &sh.panels[sh.role]);
    ShTopBar();
    ShAssetsPanel();
    ShCenterPanel();
    ShPreviewPanel();
    ShProblemsPanel();
    ShSplitters();
    ShAssetDrag();
}

// --- Kare --------------------------------------------------------------------------------------------------------------

// Explorer'dan birakilan dosya (25.4d): rol ekranina gider (seviye: PNG; animator: Aseprite/PNG).
static void ShDropFile(const wchar_t* path, f32 x, f32 y) {
    if (sh.screen != SH_ROLE || !ShProjectOpen()) return;
    if (LdbPackageFile(path)) { // 25.11d: paket her rolde ice aktarilir
        (void)LdbImportFile(path);
        return;
    }
    if (EdPlaytestFile(path)) { // 23.3b: oyuncu test kaydi her rolde projeye girer
        ShToast(EdPlaytestImport(path) ? "Oyuncu kaydı eklendi: Test ekranında ve seviyede (Isı) görünür." : ed.error);
        return;
    }
    if (sh.role == SH_ROLE_LEVEL) LoDropFile(path, x, y);
    DWORD attributes = GetFileAttributesW(path);
    if (sh.role == SH_ROLE_ANIMATION && attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)) { // hazir animasyon klasoru
        // klasorde birden cok Aseprite dosyasi varsa tek karakter (ayni tuvaldekiler; foy/portre atlanir).
        static wchar_t found[16][1024];
        const wchar_t* list[16];
        int n = 0;
        wchar_t pattern[1100];
        swprintf_s(pattern, 1100, L"%ls\\*.aseprite", path);
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(pattern, &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n < 16) {
                    swprintf_s(found[n], 1024, L"%ls\\%ls", path, fd.cFileName);
                    list[n] = found[n];
                    ++n;
                }
            while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        if (n >= 2 && AnImportAsepriteMany(list, n, -1) >= 0) {
            if (AnIsCharacter(an.anim)) sh.selected_asset = an.anim;
            return;
        }
        an.advanced = false; // karakter ekle karti basit akista
        (void)AnCharFiles(&path, 1);
        return;
    }
    if (sh.role == SH_ROLE_ANIMATION && AnDropFile(path, x, y) && AnIsCharacter(an.anim)) sh.selected_asset = an.anim;
    if (sh.role == SH_ROLE_SOUND) (void)SoDropFile(path); // 25.7e
    if (sh.role == SH_ROLE_CINEMA) (void)CvDropFile(path);
    if (sh.role == SH_ROLE_STORY) (void)StDropFile(path);
}
// Gorsel yerinde yenilenir (kimlik ve kullanildigi yerler ayni kalir). Kare ya da karo sayfasinin boyu degistiyse soyler.
static bool ShReimportImage(int asset, const wchar_t* path) {
    if (asset < 0 || asset >= ed.project.count) return false;
    char ref[128], text[240];
    sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    const MagImage* im = MagImageAt(MagLoadImage(ref));
    const int w = im ? im->width : 0, h = im ? im->height : 0, user = EdImageSheetUser(asset);
    if (!EdReimportImage(asset, path)) {
        ShToast(ed.error);
        return false;
    }
    im = MagImageAt(MagLoadImage(ref));
    const bool resized = im && w && (im->width != w || im->height != h);
    if (resized && user >= 0) {
        snprintf(text, sizeof(text), "%.60s yenilendi ama boyu değişti (%d × %d → %d × %d): %.60s karelerini kontrol et. Ctrl+Z geri alır.",
                 ed.project.entries[asset].id, w, h, im->width, im->height, ed.project.entries[user].id);
        ShNewsAdd(text, true, true);
    } else {
        snprintf(text, sizeof(text), "%.60s yenilendi; kullanıldığı her yerde yeni hâli görünür.", ed.project.entries[asset].id);
        ShToast(text);
    }
    return true;
}
// Birden cok dosya (25.5g): animator (basit akis) hepsini siniflar; diger ekranlar ilk dosyayi alir.
static void ShDropFiles(const wchar_t* const* paths, int n, f32 x, f32 y) {
    if (n < 1 || sh.screen != SH_ROLE || !ShProjectOpen()) return;
    if (LdbPackageFile(paths[0])) { // 25.11d: birakilan paketler
        for (int i = 0; i < n; ++i)
            if (LdbPackageFile(paths[i])) (void)LdbImportFile(paths[i]);
        return;
    }
    if (sh.role == SH_ROLE_ANIMATION && an.edit == AN_EDIT_LAYERS && AnLayerFiles(paths, n)) return; // 28.4: katman olur
    if (sh.role == SH_ROLE_ANIMATION && n >= 2) { // birden cok Aseprite dosyasi tek karakter
        bool all = true;
        for (int i = 0; i < n; ++i) all = all && AnAsepritePath(paths[i]);
        if (all) {
            if (AnImportAsepriteMany(paths, n, -1) >= 0 && AnIsCharacter(an.anim)) sh.selected_asset = an.anim;
            return;
        }
    }
    if (sh.role == SH_ROLE_ANIMATION && !an.advanced) {
        (void)AnCharFiles(paths, n);
        return;
    }
    if (sh.role == SH_ROLE_LEVEL) { // 25.7b: cok PNG katmanli sahne
        (void)LoDropFiles(paths, n, x, y);
        return;
    }
    if (sh.role == SH_ROLE_SOUND) { // 25.7e: her ses dosyasi
        for (int i = 0; i < n; ++i) (void)SoDropFile(paths[i]);
        return;
    }
    if (sh.role == SH_ROLE_STORY) { // her PNG acik karakterin bir duygusu
        for (int i = 0; i < n; ++i) (void)StDropFile(paths[i]);
        return;
    }
    if (sh.role == SH_ROLE_CINEMA) { // her PNG bir katman, her ses bir isaret
        for (int i = 0; i < n; ++i) (void)CvDropFile(paths[i]);
        return;
    }
    ShDropFile(paths[0], x, y);
}
// Butun kabuk karesi. Palet aciksa alttaki ekran girdi almaz.
static void ShFrameOnce(GameOffscreenBuffer* target, const ShInput* in, f32 scale) {
    sh_live = 0;
    ++mag_recolor_frame; // editorun dogrudan cizimleri: onceki karenin paletli hucreleri bosaltilabilir (images.c)
    if (an.edit && (sh.role != SH_ROLE_ANIMATION || sh.screen != SH_ROLE)) AnEditMode(an.edit); // bekleyen kareler basilir
    if (!sh.loaded_settings) {
        ShSettingsLoad();
        sh.selected_asset = -1;
    }
    if (!shu.fonts[SH_FONT_BODY].ok) ShFontsLoad();
    sh.project_name[0] = 0;
    if (ShProjectOpen() && ed_manifest_path[0]) {
        char path[512];
        if (WideCharToMultiByte(CP_UTF8, 0, ed_manifest_path, -1, path, sizeof(path), NULL, NULL))
            ShProjectName(path, sh.project_name, sizeof(sh.project_name));
    }
    // Canli onizleme (25.2a): rol ekraninda kendiliginden calisir; baslangic ekraninda durur. Kip role gore (25.2b).
    sh_section_scope = sh.screen == SH_ROLE ? sh.role : SH_ROLES;
    if (sh.screen == SH_ROLE && ShProjectOpen() && !ed.playing && !sh_pv.play_game) ShPvRole(sh_roles[sh.role].preview, sh.selected_asset);
    sh_pv_edit = sh.screen == SH_ROLE && sh.role == SH_ROLE_LEVEL  ? LoPreviewEdit // karede nesne tasima (25.4)
                 : sh.screen == SH_ROLE && sh.role == SH_ROLE_CODE ? CmPreviewPick // oyunda tikla: kod karti (27.5g)
                 : sh.screen == SH_ROLE && sh.role == SH_ROLE_UI   ? UiPreviewPick // pencereye sag tik: kaynagi
                                                                   : NULL;
    if (sh.screen == SH_ROLE && ShProjectOpen() && !sh_pv.running && !ed.playing) {
        if (sh_pv.failed && sh_pv.revision != ed_revision) sh_pv.failed = false;
        if (!sh_pv.failed) ShPvStart();
    } else if (sh.screen != SH_ROLE && sh_pv.running)
        ShPvStop();
    // Ortak Geri al / Yinele (25.1b zinciri; 25.4a kabukta): tilemap vurusu, oda ve dosya adimlari.
    if ((in->undo || in->redo) && !sh.palette && !shn.open && !shb.open && !shw.open && !ShAskOpen()) { // palet penceresinde de calisir
        if (!sha.id || shu.focus != sha.id) ShUndo(in->redo);
        else if (!ShAreaUndo(in->redo)) { // yazi alaninda: yazinin kendi adimlari; kodda projeye tasmaz
            if (sha.code) ShToast(in->redo ? "Yinelenecek yazı yok." : "Bu dosyada geri alınacak yazı yok (projenin adımları üst çubuktaki Geri al'da).");
            else ShUndo(in->redo);
        }
    }
    ShWatch();
    ShInput quiet = *in;
    bool asking = ShAskOpen(); // 27.5b: onay penceresi girdinin sahibi
    if (asking) {
        memset(&quiet, 0, sizeof(quiet));
        quiet.mx = -1;
        quiet.my = -1;
    }
    if (in->ctrl_p && !asking) {
        sh.palette = !sh.palette;
        sh.query[0] = 0;
        sh.palette_select = 0;
        shu.focus = 0;
    }
    if (sh.palette) shn.open = shb.open = shp.open = false, shw.open = SHW_NONE;
    if (sh.screen != SH_ROLE || !ShProjectOpen()) shp.open = false;
    if (sh.screen != SH_ROLE || shn.open || shb.open || shp.open) shw.open = SHW_NONE;
    if (shp.open) shn.open = false;
    if (!asking && !sh.palette && !shb.open) { // her rolde: Ctrl+S, F5, Shift+F5, F1
        if (in->save && sh.screen == SH_ROLE) {
            const bool code = sh.role == SH_ROLE_CODE && cdv.view == 1; // kod ekrani kendisi kaydeder ve denetler
            if (!code) (void)ShSaveAll(false);
        }
        if (in->play && ShProjectOpen()) (void)ShPlay(SH_PLAY_GAME);
        if (in->play_room && ShProjectOpen()) (void)ShPlay(SH_PLAY_ROOM);
        if (in->help && sh.screen == SH_ROLE) shn.open = false, ShPanelOpen(SHW_HELP);
    }
    ShExportFrame();
    if (shw.open) { // sorunlar, bildirimler, kullanimlar, kisayollar: alttaki ekran girdi almaz
        memset(&quiet, 0, sizeof(quiet));
        quiet.mx = -1;
        quiet.my = -1;
    }
    if (shb.open) { // yedekler penceresi: alttaki ekran girdi almaz
        shn.open = false;
        memset(&quiet, 0, sizeof(quiet));
        quiet.mx = -1;
        quiet.my = -1;
    }
    if (sh.palette || shn.open) { // notlar paneli acikken alttaki ekran girdi almaz (ust cubugun Notlar dugmesi haric)
        ShRect nb = ShFieldRect(ShId("top.notes", 0));
        bool on_button = shn.open && !sh.palette && in->mx >= nb.x && in->my >= nb.y && in->mx < nb.x + nb.w && in->my < nb.y + nb.h;
        if (!on_button) {
            memset(&quiet, 0, sizeof(quiet));
            quiet.mx = -1;
            quiet.my = -1;
        }
    }
    // Esc: kendi Esc'i olmayan ekranlarda da secimi birakir (yazi alani, liste ve suruklemenin Esc'i onlarindir).
    if (quiet.escape && sh.screen == SH_ROLE && !shu.focus && !shf.popup && !shcp.owner && !shu.active) {
        if (sh.role == SH_ROLE_SOUND)
            SoPlay(-1); // calan ses durur
        else if (sh.role == SH_ROLE_ANIMATION)
            an.sheet_view = false;
        else if (sh.role == SH_ROLE_TEST)
            test_view.sel = -1;
    }
    // Notlarin "burasi": ekranlar AnNotes ile yazar; yazmayan ekranda rolun kendisi.
    if (sh.screen == SH_ROLE) {
        char key[32];
        snprintf(key, sizeof(key), "role:%s", sh_roles[sh.role].name);
        ShNotesContext(key, sh_roles[sh.role].name);
    }
    ShInput modal = {0};
    const bool palette_window = shp.open && !asking && !shb.open;
    const bool panel_window = shw.open && !palette_window && !asking && !shb.open && !sh.palette && !shn.open && sh.screen == SH_ROLE;
    ShBegin(target, palette_window || panel_window ? in : &quiet, scale);
    ShFieldsBegin(); // acik secim listesi tiklamayi once alir
    if (palette_window || panel_window) { // palet ve ortak pencereler: liste ve renk paneli onundur, alttaki ekran girdi almaz
        modal = shu.in;
        memset(&shu.in, 0, sizeof(shu.in));
        shu.in.mx = shu.in.my = -1;
    }
    f32 w = (f32)target->width, h = (f32)target->height;
    if (sh.screen == SH_START)
        ShStartScreen(w, h);
    else
        ShRoleScreen(w, h);
    if (sh.palette) {
        shu.in = *in;
        shu.in.ctrl_p = false;
        ShPalette(w, h);
    }
    if (shn.open && !sh.palette && sh.screen == SH_ROLE && ShProjectOpen()) {
        ShRect nb = ShFieldRect(ShId("top.notes", 0));
        shu.in = *in;
        if (shu.in.pressed && ShHover(nb)) shu.in.pressed = false; // dugme kendisi kapatir
        ShNotesPanel(w, h);
    } else if (sh.screen != SH_ROLE)
        shn.open = false;
    ShNotesFrameEnd();
    if (shw.open && !sh.palette && sh.screen == SH_ROLE) {
        shu.in = panel_window ? modal : *in;
        ShPanelDraw(w, h);
    }
    if (shb.open && !sh.palette) {
        if (!shb.closed_project && !ShProjectOpen()) shb.open = false;
        else {
            shu.in = *in;
            ShBackupPanel(w, h);
        }
    }
    if (palette_window && !sh.palette) {
        shu.in = modal;
        ShPalettePanel(w, h);
    }
    if (sh_folder_want) {
        sh_folder_want = false;
        sh.request = SH_REQ_FOLDER;
    }
    if (lv.want_import) { // seviye ekrani: gorsel iceri alma penceresi (win32_shell.c)
        lv.want_import = false;
        sh.request = SH_REQ_IMPORT_IMAGE;
    }
    if (lv.want_map) {
        lv.want_map = false;
        sh.request = SH_REQ_IMPORT_MAP;
    }
    if (test_view.go_level >= 0) { // test: isi haritasini seviye ekraninda goster
        sh.role = SH_ROLE_LEVEL;
        sh.selected_asset = test_view.go_level;
        test_view.go_level = -1;
    }
    if (ldb.want_export || ldb.want_import) { // veritabani: paket dosyasi secimi (win32_shell.c)
        sh.request = ldb.want_export ? SH_REQ_EXPORT_PACKAGE : SH_REQ_IMPORT_PACKAGE;
        ldb.want_export = ldb.want_import = false;
    }
    if (uiv.want_font) { // UI: yazi tipi dosyasi (win32_shell.c)
        uiv.want_font = false;
        sh.request = SH_REQ_IMPORT_FONT;
    }
    if (so.want_import) { // ses: WAV/OGG secimi (win32_shell.c)
        so.want_import = false;
        sh.request = SH_REQ_IMPORT_SOUND;
    }
    if (so.want_play[0]) { // ses: dinle ya da durdur ("-")
        strcpy_s(sh_sound, sizeof(sh_sound), strcmp(so.want_play, "-") ? so.want_play : "");
        so.want_play[0] = 0;
        sh.request = SH_REQ_PLAY_SOUND;
    }
    if (st.want_play[0]) { // senarist: satirin sesi (Eksikler 18)
        strcpy_s(sh_sound, sizeof(sh_sound), st.want_play);
        st.want_play[0] = 0;
        sh.request = SH_REQ_PLAY_SOUND;
    }
    if (st.want_sound) {
        st.want_sound = false;
        sh.request = SH_REQ_IMPORT_SOUND;
    }
    if (uiv.want_play[0]) { // UI: secilen arayuz sesi
        strcpy_s(sh_sound, sizeof(sh_sound), uiv.want_play);
        uiv.want_play[0] = 0;
        sh.request = SH_REQ_PLAY_SOUND;
    }
    if (cv.want_play[0]) { // sinematik: isaretin sesi
        strcpy_s(sh_sound, sizeof(sh_sound), cv.want_play);
        cv.want_play[0] = 0;
        sh.request = SH_REQ_PLAY_SOUND;
    }
    if (cv.want_image) { // sinematik: PNG secimi (win32_shell.c)
        cv.want_image = false;
        sh.request = SH_REQ_IMPORT_IMAGE;
    }
    if (cv.want_select >= 0) sh.selected_asset = cv.want_select, cv.want_select = -1;
    if (cv.want_preview) { // sinematik: oyunda buradan izle
        cv.want_preview = false;
        sh_pv.cine_from = cv.preview_from;
        sh_pv.paused = false;
        (void)ShPvStartAt(NULL, false, 0, 0);
    }
    if (aw_goto_asset >= 0) { // veritabani: basarimlar ekrani UI rolunde
        const int go = aw_goto_asset;
        aw_goto_asset = -1;
        (void)ShGoAsset(go);
    }
    if (ui_goto_role >= 0) { // UI: motorun cizdigi ekranin ayari baska rolde
        sh.role = ui_goto_role;
        ui_goto_role = -1;
    }
    if (lo_goto_cinema >= 0) { // seviye: odanin ara sahnesi
        ShOpenRole(SH_ROLE_CINEMA);
        sh.selected_asset = lo_goto_cinema;
        lo_goto_cinema = -1;
    }
    if (st.go > 0) { // senarist: sinematik, animasyon ...
        const int go = st.go - 1;
        st.go = 0;
        (void)ShGoAsset(go);
    }
    if (stb.want_image) { // senarist: portre secimi (win32_shell.c)
        stb.want_image = false;
        sh.request = SH_REQ_IMPORT_IMAGE;
    }
    if (brd.goto_asset >= 0) { // senarist: panodan odaya ya da sinematige
        const int go = brd.goto_asset;
        brd.goto_asset = -1;
        (void)ShGoAsset(go);
    }
    if (lo_goto_anim >= 0) { // seviye: oyuncunun animasyonu animatorde
        sh.role = SH_ROLE_ANIMATION;
        sh.selected_asset = lo_goto_anim;
        lo_goto_anim = -1;
    }
    if (ts_goto_level >= 0) { // test: bot bulgusundan seviyeye (27.6)
        sh.role = SH_ROLE_LEVEL;
        sh.selected_asset = ts_goto_level;
        ts_goto_level = -1;
    }
    if (wv_go_asset >= 0) { // dunya paneli: degisikligin nedeni kendi ekraninda
        const int asset = wv_go_asset;
        wv_go_asset = -1;
        (void)ShGoLine(asset, wv_go_line, NULL);
    }
    if (wv_uses[0]) { // dunya paneli: bayragi ya da sayiyi kim yaziyor, kim okuyor
        ShNameUsesOpen(wv_uses);
        wv_uses[0] = 0;
    }
    if (ts_go_asset >= 0) { // test: kapsamadaki yer kendi ekraninda
        const int asset = ts_go_asset;
        ts_go_asset = -1;
        (void)ShGoLine(asset, ts_go_line, NULL);
    }
    if (stb.want_storyboard) { // senarist: film seridi penceresi (win32_storyboard.c)
        stb.want_storyboard = false;
        sh.request = SH_REQ_STORYBOARD;
    }
    if (lv.want_scene) { // seviye: katmanli sahne icin coklu PNG secimi (win32_shell.c)
        lv.want_scene = false;
        sh.request = SH_REQ_IMPORT_SCENE;
    }
    if (an.want_sound[0]) { // animator: karenin sesini dinle
        strcpy_s(sh_sound, sizeof(sh_sound), an.want_sound);
        an.want_sound[0] = 0;
        sh.request = SH_REQ_PLAY_SOUND;
    }
    if (lv.want_sound[0]) { // seviye: malzemenin adim sesini dinle (win32_shell.c calar)
        strcpy_s(sh_sound, sizeof(sh_sound), lv.want_sound);
        lv.want_sound[0] = 0;
        sh.request = SH_REQ_PLAY_SOUND;
    }
    if (an.want_import) { // animator sihirbazi: Aseprite ya da PNG secimi (win32_shell.c)
        sh.request = SH_REQ_IMPORT_CHARACTER;
        sh.request_arg = an.want_import;
        an.want_import = 0;
    }
    ShFieldsEnd(); // secim listesi en ustte
    if (asking && ShAskOpen()) {
        shu.in = *in;
        ShAskDraw(w, h);
    }
    if (shd.finished) { // silinen/eklenen varlik: secim guncellenir (siralar kaymis olabilir)
        shd.finished = false;
        if (shd.result != -2) sh.selected_asset = shd.result >= 0 && shd.result < ed.project.count ? shd.result : -1;
        UiAfterAsk(shd.result);
        shd.result = -2;
        LoWorldForget();
    }
    ShToastDraw(w, h);
    ShEnd();
}
// Yazilmakta olan alani hemen kaydet: ekran ayni kalirken girdisiz bir kare (alan shf.flush'i gorur). Boylece tiklama,
// Tab, geri al, rol degisimi ve pencere kapanisi yazilani baska bir ogeye yazmaz ve dusurmez.
static void ShFieldsFlush(GameOffscreenBuffer* target, f32 scale) {
    static bool busy;
    if (busy || !shf.edit || !shf.dirty || !target || !target->memory) return;
    busy = true;
    ShInput quiet = {0};
    quiet.mx = quiet.my = -1;
    shf.flush = true;
    ShFrameOnce(target, &quiet, scale);
    shf.flush = false;
    EdJournalBreak(); // kendi geri al adimi
    busy = false;
}
static void ShFrame(GameOffscreenBuffer* target, const ShInput* in, f32 scale) {
    if (in->pressed || in->rpressed || in->mpressed || in->wheel || in->undo || in->redo || in->tab || in->ctrl_p || in->save || in->f2)
        ShFieldsFlush(target, scale);
    ShFrameOnce(target, in, scale);
}
