// Canli onizleme (Asama 25.2a): kabugun onizleme panelinde oyunun kendisi calisir.
//
// Motor tek oturumludur. Onizleme ed.playing'i kullanmaz, bu yuzden duzenleme kilitlenmez (klasik Oynat ed.playing ile
// duzenlemeyi durdurur). Bir sey degisince onizleme kendini yeniler: belge ya da proje dosyasi editorde degisince
// ed_revision artar; editor disinda degisen dosyalar yarim saniyede bir dosya ozetiyle yakalanir. Yenileme ayni odada,
// oyuncunun ayni konumunda yeniden baslatir. Acik oda belgesi kaydedilmemisse onizleme belgedeki hali gosterir.
// Duraklat, kare kare ilerle, geri sar (gecmisten ReplaySeek) ve bastan baslat. Pencere bilmez: girdi ve sure
// win32_shell.c'den gelir.
//
// Rol kipleri (25.2b): seviye tasarimcisi secili odada oyun (oyun kamerasi ya da surukleyerek serbest kamera); animator
// karakteri tek basina zemin izgarasinda secili durumda oynatir; senarist secili diyalogu oyunun icinde baslatir; ses
// odada calar ve calan sesleri listeler; UI/UX secili ekrani secilen cozunurlukte acar; yazilimci ve test oyunu
// girisinden (oyunun kendi ilk odasindan) baslatir.

#define SH_PV_W 960
#define SH_PV_H 540
#define SH_PV_POLL_MS 500
enum { SH_PV_GAME, SH_PV_ENTRY, SH_PV_STAGE, SH_PV_DIALOGUE, SH_PV_SOUND, SH_PV_SCREEN, SH_PV_CINEMA, SH_PV_MODES };
static const int sh_pv_sizes[][2] = {{960, 540}, {1280, 720}, {1920, 1080}, {1366, 768},
                                     {800, 600}, {640, 360},  {480, 270},   {320, 180}};
static const char* sh_pv_size_names[] = {"Oyun", "1280 × 720", "1920 × 1080", "1366 × 768",
                                         "800 × 600", "640 × 360",  "480 × 270",   "320 × 180"};
enum { SH_PV_SIZES = 8 }; // onizleme cozunurlugu her kipte (25.6+: secilir ve kalici; animator sahnesi 320 x 180)
// 0 "Oyun": projenin cozunurlugu (ayar resolution), ayar yoksa 960 x 540. Digerleri sabit.
static void ShPvSizeOf(int index, int* w, int* h) {
    if (index < 0 || index >= SH_PV_SIZES) index = 0;
    *w = sh_pv_sizes[index][0], *h = sh_pv_sizes[index][1];
    if (index == 0) (void)EdGameResolution(w, h);
}
static const char* sh_pv_clips[] = {"Bekleme", "Yürüme", "Koşma", "Saldırı", "Hasar alma", "Ölüm",
                                    "Kaçınma", "Alma",   "Açma",  "Konuşma", "Düşme",      "Tırmanma"};

typedef struct {
    bool running, paused, focus, failed, step_once;
    GameOffscreenBuffer frame;
    unsigned revision; // baslatildigi andaki ed_revision
    uint64_t files; // baslatildigi andaki proje dosyalari ozeti
    ULONGLONG last_poll;
    double accumulator;
    int restarts, steps;
    char room[256]; // baslangic odasi (dosya); bossa acik oda ya da ilk oda
    int mode, clip, size; // rol kipi; animator durumu (MAG_ANIM_*); UI cozunurlugu (sh_pv_sizes)
    char talk_from[48]; // senarist: diyalog bu dugumden baslar (bos: giris)
    char scene[16]; // hikaye panosu: oyun bu sahnenin baslangic haliyle baslar (bos: yeni oyun)
    int scene_play; // panodan oynat: 0 rolun kipi, 1 oda, 2 konusma, 3 sinematik
    int cine_from; // sinematik: sahne bu andan (ms) oynar
    char asset[256]; // kipin icerigi (dosya): animasyon, diyalog ya da ekran
    bool free_camera; // seviye tasarimcisi: kamera oyuncuyu izlemez, surukleyerek gezilir
    f32 cam_x, cam_y;
    char status[200]; // son durum ya da hata
    int break_hits; // 25.8: kesme noktasinda durma sayaci (kod ekrani yeni durmayi bundan anlar)
    bool wait_dll; // C girisi: oyun DLL'i derleniyor, bitince yuklenip baslar
    ULONGLONG dll_checked;
    int scale; // karenin panelde olcegi SH_PV_FIT / SH_PV_INTEGER / SH_PV_ONE (kalici)
    bool play_game; // ust cubugun Oynat'i: tam ekranda oyunun kendisi; bitince rolun kipine donulur (shell.c)
    bool metrics; // kare suresi, komut, bellek (goz menusu)
    int speed; // yuzde (0: 100); 25 agir cekim, 400 hizli
    // Eksikler 13: bot onizlemede oynar (Test rolu): canli izlenir ya da bir ana kadar hizli sarilir (bot_until: adim sayisi).
    bool bot, bot_held, bot_view, rules_ready;
    int bot_until;
    uint64_t bot_seed;
    GameInput bot_input;
    BotResult bot_result;
    int stage_dir; // animator sahnesi: karakterin baktigi yon 0..7 (animatorde secilen); -1 yonler sirayla doner
} ShPreview;
static ShPreview sh_pv;
// Olcek kipleri: Sigdir (panele sigar; kuculurken alan ortalamasi, yazilar okunur kalir), Tam kat (piksel mukemmel: en
// buyuk tam sayi kat; panel kareden kucukse sigdirir), 1:1 (bir oyun pikseli bir ekran pikseli; tasan kisim kesilir).
enum { SH_PV_FIT, SH_PV_INTEGER, SH_PV_ONE, SH_PV_SCALES };
static const char* sh_pv_scale_names[SH_PV_SCALES] = {"Sığdır", "Tam kat (piksel net)", "1:1"};
static f32 sh_pv_shown_k = 1; // son cizimin olcegi (etikette yuzde)
// Pencere istekleri (win32_shell.c karsilar): tam ekran ve ayri pencere; sh_pv_windowed / sh_pv_fullscreen durumu yansitir.
static bool sh_pv_save; // onizlemenin kabuk ayari degisti (shell.c yazar)
static bool sh_pv_want_full, sh_pv_want_window, sh_pv_windowed, sh_pv_fullscreen;

// Proje klasorundeki dosyalarin adi, boyu ve degisme zamani (.editor ve gecici dosyalar haric).
static uint64_t ShPvHashDir(uint64_t h, const wchar_t* dir, int depth) {
    if (depth > 8) return h;
    wchar_t pattern[1100];
    swprintf_s(pattern, 1100, L"%ls\\*", dir);
    WIN32_FIND_DATAW f;
    HANDLE find = FindFirstFileW(pattern, &f);
    if (find == INVALID_HANDLE_VALUE) return h;
    do {
        if (f.cFileName[0] == L'.') continue; // ".", "..", ".editor"
        if (wcsstr(f.cFileName, L".tmp")) continue;
        for (const wchar_t* c = f.cFileName; *c; ++c) {
            h ^= (uint64_t)*c;
            h *= UINT64_C(1099511628211);
        }
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            wchar_t sub[1100];
            swprintf_s(sub, 1100, L"%ls\\%ls", dir, f.cFileName);
            h = ShPvHashDir(h, sub, depth + 1);
        } else {
            uint64_t v[3] = {f.nFileSizeLow, f.ftLastWriteTime.dwLowDateTime, f.ftLastWriteTime.dwHighDateTime};
            for (int i = 0; i < 3; ++i) {
                h ^= v[i];
                h *= UINT64_C(1099511628211);
            }
        }
    } while (FindNextFileW(find, &f));
    FindClose(find);
    return h;
}
static uint64_t ShPvFiles(void) {
    return mag_editor_root[0] ? ShPvHashDir(UINT64_C(14695981039346656037), mag_editor_root, 0) : 0;
}

// Oda tutamacinin dosyasi (EdRoomHandle'in tersi).
static const char* ShPvRoomFile(int handle) {
    int ordinal = MAG_ROOM_BASE - handle, n = 0;
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM && n++ == ordinal) return ed.project.entries[i].file;
    return NULL;
}
static const char* ShPvDefaultRoom(void) {
    if (sh_pv.room[0] && EdFindAsset(sh_pv.room) >= 0) return sh_pv.room;
    if (ed.loaded) return ed.file;
    for (int i = 0; i < ed.project.count; ++i)
        if (ed.project.entries[i].type == MAG_CONTENT_ROOM) return ed.project.entries[i].file;
    return NULL;
}

static void ShPvFail(const char* text) {
    sh_pv.running = false;
    sh_pv.failed = true;
    (void)_snprintf_s(sh_pv.status, sizeof(sh_pv.status), _TRUNCATE, "%s", text);
    mag_editor_override_name[0] = 0;
    ed_play_room[0] = 0;
    ed_play_from_start = ed_play_narrative = false;
    ed_play_stage = ed_play_tick = NULL;
}

// Korumali adim: oyunun kodu cokerse onizleme durur, yeri yazilir; editor acik kalir (editor_guard.c).
static bool ShPvEngineStep(const GameInput* input) {
    EdWorldBegin(); // dunya durumu: ne degisti, neden (Eksikler 14)
    const bool stepped = EdGuardStep(input);
    EdWorldEnd();
    if (stepped) return true;
    if (ed_guard_text[0]) {
        ShPvFail(ed_guard_text);
        ed_guard_text[0] = 0;
    }
    return false;
}

// --- Rol kipleri -------------------------------------------------------------------------------------------------------

// Animator sahnesi: bos oda, 16 piksellik zemin izgarasi, ortada karakter secili durumu dongude oynatir.
static void ShPvStageRoom(void) {
    int w = sh_pv.frame.width, h = sh_pv.frame.height;
    RoomSize(w, h);
    Background(0x161B21);
    Player((f32)w * 0.5f, (f32)h * 0.66f);
    MagCameraFollow();
    if (PlayerAnimation(sh_pv.asset)) (void)PlayClip(sh_pv.clip);
}
static void ShPvStageTick(void) {
    // Yon: animatorde secilen tek yon ya da "Tum yonler"de 1,5 saniyede bir sonraki (8 yonlu sayfada caprazlar da).
    if (mag_player_pose.enabled) {
        const MagAnimSet* set = &mag_anim_sets[mag_player_pose.set];
        int ways = set->directions == 8 ? 8 : 4, d = sh_pv.stage_dir;
        static const int turn[8] = {0, 5, 2, 7, 3, 6, 1, 4}; // on, sag-on, sag, sag-arka, arka, sol-arka, sol, sol-on
        if (d < 0) d = ways == 8 ? turn[(int)(mag_sim_tick / 90) % 8] : (int)(mag_sim_tick / 90) % 4;
        if (d >= ways) d = d == 4 || d == 6 ? 1 : 2;
        mag_direction = d < 4 ? d : d == 4 || d == 6 ? 1 : 2;
        mag_player_pose.direction = d;
    }
    // Zemin cizgisi karakterin ayaginda, dikey izgara govdesinin ortasinda (ekran koordinati).
    f32 w = (f32)sh_pv.frame.width, h = (f32)sh_pv.frame.height;
    f32 zoom = MagCameraZoom();
    f32 floor = mag_player.active ? floorf((mag_player.y + mag_player.height - MagRenderCameraY()) * zoom) : h * 0.66f;
    f32 middle = mag_player.active ? floorf((mag_player.x + mag_player.width * 0.5f - MagRenderCameraX()) * zoom) : w * 0.5f;
    for (f32 x = fmodf(middle, 16); x < w; x += 16) Rect(x, 0, 1, h, 0x1F262E);
    for (f32 y = fmodf(floor, 16); y < h; y += 16) Rect(0, y, w, 1, 0x1F262E);
    Rect(0, floor, w, 1, 0x3A4552);
    if (ClipDone()) (void)PlayClip(sh_pv.clip);
}
// Animator sahnesinin boyu: karakter cercevenin %60'ini kaplar (en az 320 x 180, 16:9). Buyuk karede (Kate 240 px,
// native) sahne kucuk kalinca karakter kirpiliyordu.
static void ShPvStageSize(int* w, int* h) {
    *w = 320, *h = 180;
    int a = sh_pv.asset[0] ? EdFindAsset(sh_pv.asset) : -1;
    wchar_t path[1024];
    static char text[MAG_ANIM_TEXT_BYTES];
    static MagAnimSet set;
    char image[256];
    if (a < 0 || !MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text)) ||
        !MagParseAnim(text, &set, image) || set.height <= 0)
        return;
    f32 k = set.scale ? (f32)set.scale / 100.0f : 1.0f;
    f32 tall = set.native ? (f32)set.height * (f32)ed_art_scale * k : 48.0f * k;
    int need = (int)ceilf(tall / 0.6f);
    if (need <= 180) return;
    if (need > 1080) need = 1080;
    *h = (need + 8) / 9 * 9;
    *w = *h * 16 / 9;
}
// Animator: sonraki tanimli durum (animasyonda olmayan durumlar atlanir).
static void ShPvNextClip(void) {
    if (!mag_player_pose.enabled) return;
    const MagAnimSet* set = &mag_anim_sets[mag_player_pose.set];
    for (int k = 1; k <= MAG_ANIM_COUNT; ++k) {
        int c = (sh_pv.clip + k) % MAG_ANIM_COUNT;
        if (set->clips[c].defined) {
            sh_pv.clip = c;
            (void)PlayClip(c);
            return;
        }
    }
}
// Diyalogun oyundaki numarasi (dosyadaki "id|N").
static int ShPvDialogueSlot(const char* file) {
    wchar_t path[1024];
    static char text[ED_TEXT_BYTES];
    if (!MagEditorAssetPath(file, path, 1024) || !EdRead(path, text, sizeof(text))) return -1;
    const char* p = strstr(text, "\nid|");
    return p ? atoi(p + 4) : -1;
}
// Kipin baslangic islemi: diyalogu baslat, ekrani ac, serbest kamerayi yerine koy.
static void ShPvModeStart(void) {
    if (!sh_pv.running) return;
    if (sh_pv.scene_play) { // hikaye panosundan: sahnenin kendi konusmasi ya da sinematigi
        const int s = EdBoardFind(sh_pv.scene), what = s < 0 ? -1 : EdBoardAsset(s, sh_pv.scene_play == 3 ? ED_BREF_CINEMA : ED_BREF_TALK);
        bool ok = sh_pv.scene_play == 1;
        if (what >= 0 && sh_pv.scene_play == 2) ok = MagTalkFrom(ShPvDialogueSlot(ed.project.entries[what].file), NULL);
        if (what >= 0 && sh_pv.scene_play == 3) ok = MagCinemaFrom(what, 0);
        if (ok && sh_pv.scene_play != 1) (void)ShPvEngineStep(NULL);
        if (!ok) strcpy_s(sh_pv.status, sizeof(sh_pv.status), sh_pv.scene_play == 2 ? "Sahnenin konuşması başlatılamadı." : "Sahnenin sinematiği başlatılamadı.");
        return;
    }
    int a = sh_pv.asset[0] ? EdFindAsset(sh_pv.asset) : -1;
    if (sh_pv.mode == SH_PV_DIALOGUE) {
        int slot = a >= 0 ? ShPvDialogueSlot(sh_pv.asset) : -1;
        if (slot < 0)
            strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Diyalog seç: önizleme onu oyunun içinde oynatır.");
        else {
            if (MagTalkFrom(slot, sh_pv.talk_from))
                (void)ShPvEngineStep(NULL);
            else
                strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Diyalog başlatılamadı (geçersiz ya da oyun hazır değil).");
        }
    }
    if (sh_pv.mode == SH_PV_SCREEN) {
        char ref[96];
        if (a < 0)
            strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Ekran seç: önizleme onu bu çözünürlükte açar.");
        else {
            sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[a].id);
            if (Screen(ref))
                (void)ShPvEngineStep(NULL);
            else
                strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Ekran açılamadı.");
        }
    }
    if (sh_pv.mode == SH_PV_CINEMA) {
        if (a < 0)
            strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Sahne seç: önizleme onu oyunun içinde oynatır.");
        else if (MagCinemaFrom(a, sh_pv.cine_from))
            (void)ShPvEngineStep(NULL);
        else
            strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Sahne oynatılamadı (dosyası hatalı ya da oyun hazır değil).");
    }
    if (sh_pv.mode == SH_PV_GAME && sh_pv.free_camera) (void)CameraPan(sh_pv.cam_x, sh_pv.cam_y, 0);
}
static bool ShPvStartAt(const char* room, bool keep, f32 x, f32 y);
static void ShFieldMenuOpen(uint64_t id, f32 x, f32 y, const char* const* items, int count); // shell_fields.c
static bool ShFieldMenuPicked(uint64_t id, int* picked);
// Kabuk her karede rolun kipini ve secili icerigi bildirir; degisince onizleme yeniden baslar.
static void ShPvRole(int mode, int asset) {
    static const int types[SH_PV_MODES] = {-1, -1, MAG_CONTENT_ANIMATION, MAG_CONTENT_DIALOGUE, -1, MAG_CONTENT_UI, MAG_CONTENT_CINEMA};
    char file[256] = "";
    int type = mode >= 0 && mode < SH_PV_MODES ? types[mode] : -1;
    if (type >= 0) {
        if (asset >= 0 && asset < ed.project.count && ed.project.entries[asset].type == type)
            strcpy_s(file, sizeof(file), ed.project.entries[asset].file);
        else if (mode == sh_pv.mode && sh_pv.asset[0] && EdFindAsset(sh_pv.asset) >= 0)
            strcpy_s(file, sizeof(file), sh_pv.asset);
        else
            for (int i = 0; i < ed.project.count; ++i)
                if (ed.project.entries[i].type == type) {
                    strcpy_s(file, sizeof(file), ed.project.entries[i].file);
                    break;
                }
    }
    // Animasyonu olmayan projede (kart/parti oyunu) animator sahnesi yerine oyunun kendisi oynar.
    if (mode == SH_PV_STAGE && !file[0]) mode = SH_PV_ENTRY;
    if (mode == sh_pv.mode && !strcmp(file, sh_pv.asset)) return;
    if (mode != sh_pv.mode) {
        sh_pv.clip = 0;
        sh_pv.free_camera = false;
    }
    if (mode != sh_pv.mode) sh_pv.scene[0] = 0; // baska rol: yeni oyun
    if (sh_pv.scene_play) sh_pv.scene[0] = 0, sh_pv.scene_play = 0; // panodan oynatma, baska icerik secilince biter
    sh_pv.mode = mode;
    strcpy_s(sh_pv.asset, sizeof(sh_pv.asset), file);
    sh_pv.failed = false;
    if (sh_pv.running || sh_pv.frame.memory) {
        sh_pv.paused = false;
        (void)ShPvStartAt(sh_pv.room[0] ? sh_pv.room : NULL, false, 0, 0);
    }
}

static void ShPvDraw(void) {
    if (!sh_pv.running) return;
    if (!EdGuardDraw(&sh_pv.frame)) {
        ShPvFail(ed_guard_text[0] ? ed_guard_text : "Önizleme çizilemedi.");
        ed_guard_text[0] = 0;
    }
}

static void ShPvBotEnd(void) { // bot birakti: oyun oldugu yerde durur, oyuncu devam edebilir
    if (!sh_pv.bot) return;
    sh_pv.bot = sh_pv.bot_held = false;
    sh_pv.bot_until = 0;
    BotStyleSet(BOT_MIXED);
    MagUserHome(NULL);
}
// Onizlemeyi baslatir. keep: oyuncu ayni odada ayni konumdan devam etsin (yenileme); degilse odanin baslangici.
static void ShPvSceneReady(void) {
    const int s = EdBoardFind(sh_pv.scene), bad = EdBoardApply(s);
    if (bad) snprintf(sh_pv.status, sizeof(sh_pv.status), "Sahnenin %d başlangıç değeri uygulanamadı: panoda kırmızı satıra bak.", bad);
}
static bool ShPvStartAt(const char* room, bool keep, f32 x, f32 y) {
    static wchar_t project[1024]; // baska proje acildi: eski oyunun son karesi kalmasin
    if (wcscmp(project, ed_manifest_path)) {
        wcscpy_s(project, 1024, ed_manifest_path);
        if (sh_pv.frame.memory) memset(sh_pv.frame.memory, 0, (size_t)sh_pv.frame.height * (size_t)sh_pv.frame.pitch);
    }
    sh_pv.revision = ed_revision;
    sh_pv.files = ShPvFiles();
    sh_pv.last_poll = GetTickCount64();
    sh_pv.failed = false;
    sh_pv.status[0] = 0;
    sh_pv.accumulator = 0;
    ShPvBotEnd();
    const bool bot_view = sh_pv.bot_view;
    sh_pv.bot_view = false;
    sh_pv.rules_ready = false;
    if (ed.playing) return false; // klasik Oynat calisiyor
    if (!ed_manifest_path[0] || !ed.project.count) {
        ShPvFail("Proje açık değil.");
        return false;
    }
    // C girisi (26 Ekim): onizleme oyun DLL'ini kendisi derler ve yukler (eskiden yalniz klasik Oynat yukluyordu; odasiz
    // C oyunu kabukta bos gorunuyordu). Derleme arka planda; bitince ShPvTick yukleyip baslatir.
    if (ed.entry == ED_ENTRY_C && sh_pv.mode != SH_PV_STAGE && (!ed_game_start || ed_dll.building || EdDllSourceTime() > ed_dll.source)) {
        if (sh_pv.wait_dll) return strcpy_s(sh_pv.status, sizeof(sh_pv.status), "C oyunu derleniyor…"), false;
        if (!ed_dll.building && EdDllFresh()) {
            ed_dll.source = EdDllSourceTime();
            if (!EdDllLoad()) {
                ShPvFail(ed.error[0] ? ed.error : "C oyun DLL'i yüklenemedi.");
                return false;
            }
        } else {
            if (!ed_dll.building && !EdDllBuild(false)) {
                ShPvFail(ed.error[0] ? ed.error : "C oyunu derlenemedi.");
                return false;
            }
            sh_pv.wait_dll = true;
            strcpy_s(sh_pv.status, sizeof(sh_pv.status), "C oyunu derleniyor…");
            return false;
        }
    }
    if (!room || EdFindAsset(room) < 0) room = ShPvDefaultRoom();
    char scene_room[80];
    if (sh_pv.mode == SH_PV_CINEMA) { // sahne kendi odasinda, oyuncu baslangic yerinde baslar
        keep = false;
        EdCineRoomOf(sh_pv.asset, scene_room, sizeof(scene_room));
        int in = scene_room[0] ? EdFindAsset(scene_room) : -1;
        if (in >= 0 && ed.project.entries[in].type == MAG_CONTENT_ROOM) room = ed.project.entries[in].file;
    }
    // Odasiz oyun (kart/parti oyunu): betik ya da yuklu C girisi oda olmadan kendi girisinden oynar.
    bool entry = (ed.entry == ED_ENTRY_SCRIPT && EdFindAsset("@script.main") >= 0) || (ed.entry == ED_ENTRY_C && ed_game_start);
    if (!room && (!entry || sh_pv.mode == SH_PV_STAGE)) {
        ShPvFail(ed.entry == ED_ENTRY_C && !ed_game_start ? "Projede oda yok; C oyunu derlenmemiş (Yazılımcı · Derle)." : "Projede oda yok.");
        return false;
    }
    // Animator sahnesi kucuk cozunurlukte cizilir ve buyutulur: karakter paneli doldurur, pikseller net kalir.
    if (sh_pv.size < 0 || sh_pv.size >= SH_PV_SIZES) sh_pv.size = 0;
    // Proje cozunurlugu sabitse (ayar resolution) oyun hep onda cizer; baska boy yalniz UI ekraninda denenir.
    int gw_, gh_;
    if (sh_pv.size && sh_pv.mode != SH_PV_SCREEN && EdGameResolution(&gw_, &gh_)) sh_pv.size = 0;
    int fw = 320, fh = 180;
    if (sh_pv.mode != SH_PV_STAGE) ShPvSizeOf(sh_pv.size, &fw, &fh);
    else ShPvStageSize(&fw, &fh);
    // Odasiz oyun (kart/parti oyunu) ekrani oyun penceresinin boyunda (1280 x 720) cizer: kamera yok, kucuk karede kesilirdi.
    if ((!room || bot_view) && sh_pv.mode != SH_PV_STAGE) { // botlar da oyunu pencere boyunda oynar
        fw = 1280, fh = 720;
        (void)EdGameResolution(&fw, &fh); // projenin cozunurlugu varsa o
    }
    if (!sh_pv.frame.memory || sh_pv.frame.width != fw || sh_pv.frame.height != fh) {
        void* memory = realloc(sh_pv.frame.memory, (size_t)fw * (size_t)fh * 4);
        if (!memory) {
            ShPvFail("Bellek yetmedi.");
            return false;
        }
        memset(memory, 0, (size_t)fw * (size_t)fh * 4);
        sh_pv.frame = (GameOffscreenBuffer){memory, fw, fh, fw * 4};
    }
    // Animator sahnesi: karakter tek basina; oyunun kodu calismaz.
    ed_play_stage = ed_play_tick = NULL;
    ed_play_from_start = sh_pv.mode == SH_PV_ENTRY && !keep && !sh_pv.scene_play;
    ed_play_ready = sh_pv.scene[0] && sh_pv.mode != SH_PV_STAGE ? ShPvSceneReady : NULL;
    ed_play_narrative = sh_pv.mode == SH_PV_DIALOGUE || ed_play_ready || (sh_pv.mode == SH_PV_CINEMA && EdCineOfType(MAG_CONTENT_CHARACTER) >= 0); // konusan adlari
    if (sh_pv.mode == SH_PV_STAGE) {
        if (!sh_pv.asset[0] || EdFindAsset(sh_pv.asset) < 0) {
            ShPvFail("Projede animasyon yok: Animatör önizlemesi için bir animasyon seç.");
            return false;
        }
        ed_play_stage = ShPvStageRoom;
        ed_play_tick = ShPvStageTick;
    }
    strcpy_s(ed_play_room, sizeof(ed_play_room), room ? room : "");
    // Giris: script.main varsa oyunun kodu, C girisi DLL yukluyse oyun DLL'i, yoksa oda onizlemesi.
    int script = EdFindAsset("@script.main");
    ed.play_c = ed.entry == ED_ENTRY_C && ed_game_start && !ed_play_stage;
    ed.play_entry = ed.entry == ED_ENTRY_SCRIPT && script >= 0 && !ed_play_stage ? script : -1;
    bool same = ed.loaded && room && !strcmp(ed.file, room);
    mag_editor_override_name[0] = 0;
    if (ed.play_entry >= 0 || ed.play_c) {
        if (same && EdDirty() && EdSerialize(&ed.doc, mag_editor_override_text, sizeof(mag_editor_override_text)))
            strcpy_s(mag_editor_override_name, sizeof(mag_editor_override_name), room);
    } else if (same)
        ed.play_doc = ed.doc;
    else {
        wchar_t path[1024];
        static char text[ED_TEXT_BYTES];
        MagLayout d;
        if (!MagEditorAssetPath(room, path, 1024) || !EdRead(path, text, sizeof(text)) || !EdRoomUnfoldText(text, sizeof(text)) ||
            !MagParseLayout(text, &d)) {
            ShPvFail("Oda okunamadı.");
            return false;
        }
        ed.play_doc = d;
    }
    MagDataSession(false);
    ClearError();
    if (!EdGuardStart(fw, fh)) {
        ShPvFail(ed_guard_text[0] ? ed_guard_text : "Önizleme başlatılamadı.");
        ed_guard_text[0] = 0;
        return false;
    }
    if (MagScriptError()[0]) {
        char text[200];
        sprintf_s(text, sizeof(text), "Betik: %.180s", MagScriptError());
        ShPvFail(text);
        return false;
    }
    sh_pv.running = true;
    // Oyunun Start'i kendi odasina gidebilir: onizleme istenen odada baslar (yazilimci/test girisin kendi odasinda).
    int want = room ? EdRoomHandle(EdFindAsset(room)) : Here();
    if (!ed_play_stage && !ed_play_from_start && Here() != want && Room(want) && !ShPvEngineStep(NULL)) return false;
    if (keep && !ed_play_stage && Place(PLAYER, x, y) && !ShPvEngineStep(NULL)) return false;
    if (ed.entry == ED_ENTRY_C && !ed.play_c && !ed_play_stage)
        strcpy_s(sh_pv.status, sizeof(sh_pv.status), "C oyun DLL'i yüklü değil: oda önizlemesi.");
    if (!keep && ed_play_ready) { // sahnede oyuncunun yeri verildiyse orada
        const int s = EdBoardFind(sh_pv.scene);
        if (s >= 0 && ed_board.scene[s].at && EdBoardAsset(s, ED_BREF_ROOM) == EdFindAsset(room ? room : "") &&
            Place(PLAYER, (f32)ed_board.scene[s].x, (f32)ed_board.scene[s].y) && !ShPvEngineStep(NULL))
            return false;
    }
    {
        const int s = sh_pv.scene[0] ? EdBoardFind(sh_pv.scene) : -1;
        EdReportStart(s >= 0 ? ed_board.scene[s].title : "Yeni oyun");
        EdWorldStart();
    }
    EdReportBegin(); // konusmanin ilk dugumu de rapora girer
    ShPvModeStart();
    EdReportEnd();
    sh_pv.steps = 0;
    ShPvDraw();
    return sh_pv.running;
}
// Hikaye panosu: sahneyi baslangic haliyle oynatir. how: 1 odadan, 2 konusmadan, 3 sinematikten.
static bool ShPvPlayScene(int scene, int how) {
    EdBoardLoad();
    if (scene < 0 || scene >= ed_board.scenes) return EdFail("Sahne yok.");
    const int need = how == 2 ? ED_BREF_TALK : how == 3 ? ED_BREF_CINEMA : ED_BREF_ROOM, room = EdBoardAsset(scene, ED_BREF_ROOM);
    if (EdBoardAsset(scene, need) < 0) return EdFail(how == 2 ? "Bu sahnenin konuşması yok: sağda ekle ya da bağla." : how == 3 ? "Bu sahnenin sinematiği yok: sağda ekle ya da bağla." : "Bu sahnenin odası yok: sağda ekle ya da bağla.");
    strcpy_s(sh_pv.scene, sizeof(sh_pv.scene), ed_board.scene[scene].id);
    sh_pv.scene_play = how;
    sh_pv.paused = false;
    return ShPvStartAt(room >= 0 ? ed.project.entries[room].file : sh_pv.room[0] ? sh_pv.room : NULL, false, 0, 0) || EdFail(sh_pv.status);
}
static bool ShPvStart(void) {
    return ShPvStartAt(NULL, false, 0, 0);
}
static void ShPvStop(void) {
    if (!sh_pv.running) return;
    ShPvBotEnd();
    sh_pv.running = sh_pv.paused = sh_pv.focus = false;
    mag_editor_override_name[0] = 0;
    ed_play_room[0] = 0;
    ed_play_from_start = ed_play_narrative = false;
    ed_play_stage = ed_play_tick = NULL;
    ed_play_ready = NULL;
    ed.play_c = false;
    MagDataSession(false);
}
// Yenileme: ayni oda, ayni oyuncu konumu.
static bool ShPvReload(void) {
    const char* room = sh_pv.running ? ShPvRoomFile(Here()) : NULL;
    char keep[256] = "";
    if (room) strcpy_s(keep, sizeof(keep), room);
    bool had = sh_pv.running;
    f32 x = had ? Get(PLAYER, X) : 0, y = had ? Get(PLAYER, Y) : 0;
    bool paused = sh_pv.paused;
    ++sh_pv.restarts;
    bool ok = ShPvStartAt(keep[0] ? keep : NULL, had && keep[0], x, y);
    sh_pv.paused = paused && ok;
    return ok;
}
// Baslangic odasini degistirir (seviye tasarimcisi varliklardan oda secince); onizleme o odanin basindan baslar.
static bool ShPvSetRoom(const char* file) {
    strcpy_s(sh_pv.room, sizeof(sh_pv.room), file ? file : "");
    return ShPvStartAt(sh_pv.room[0] ? sh_pv.room : NULL, false, 0, 0);
}
static bool ShPvRestart(void) {
    bool paused = sh_pv.paused;
    const int scene = sh_pv.scene_play ? EdBoardFind(sh_pv.scene) : -1;
    bool ok = scene >= 0 ? ShPvPlayScene(scene, sh_pv.scene_play) : ShPvStartAt(sh_pv.room[0] ? sh_pv.room : NULL, false, 0, 0);
    sh_pv.paused = paused && ok;
    return ok;
}
static void ShPvPause(bool paused) {
    sh_pv.paused = paused && sh_pv.running;
    sh_pv.accumulator = 0;
}
static void ShPvStep(void) {
    if (sh_pv.running && sh_pv.paused) sh_pv.step_once = true;
}
// Gecmisten geri sarar (60 adim = 1 saniye) ve duraklatir; arama arka planda tamamlanir (ShPvTick).
static bool ShPvSeek(i64 to) { // onizleme o adimda durur
    if (!sh_pv.running || SaveBusy()) return false;
    if (to < 0) to = 0;
    if (to > ReplayLength()) to = ReplayLength();
    ShPvBotEnd();
    sh_pv.rules_ready = false;
    sh_pv.paused = true;
    if (!ReplaySeek(to)) {
        strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Geri sarılamadı (geçmiş yok).");
        return false;
    }
    return true;
}
static bool ShPvRewind(int seconds) {
    return ShPvSeek(ReplayStep() - (i64)seconds * 60);
}
static bool ShPvChanged(void) {
    if (sh_pv.revision == ed_quiet_from && ed_revision == ed_quiet_to) sh_pv.revision = ed_revision; // yalniz test dosyasi yazildi
    if (sh_pv.revision != ed_revision) return true;
    ULONGLONG now = GetTickCount64();
    if (now - sh_pv.last_poll < SH_PV_POLL_MS) return false;
    sh_pv.last_poll = now;
    uint64_t files = ShPvFiles();
    if (files == sh_pv.files) return false;
    sh_pv.files = files;
    return true;
}
// Bir kare: degisiklik varsa yenile, arka plan islerini (kayit, arama) yurut, sure kadar 60 Hz adim at, kareyi ciz.
// input: odak onizlemedeyse klavye; elapsed: saniye. Donus: kare degisti mi (yeniden cizim gerekir).
// C girisi: derleme bitince DLL yuklenir ve onizleme baslar; oyun calisirken kaynak degisirse yeniden derlenir.
static bool ShPvDll(void) {
    if (ed.entry != ED_ENTRY_C) return false;
    if (ed_dll.building) {
        (void)EdDllPoll();
        if (ed_dll.building) return sh_pv.wait_dll;
    }
    if (!sh_pv.wait_dll) {
        ULONGLONG now = GetTickCount64();
        if (!sh_pv.running || !ed_game_start || now - sh_pv.dll_checked < 700) return false;
        sh_pv.dll_checked = now;
        if (EdDllSourceTime() <= ed_dll.source) return false;
        if (!EdDllBuild(false)) return false;
        sh_pv.wait_dll = true;
        strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Kod değişti: derleniyor…");
        return false; // eski kod derleme bitene kadar oynar
    }
    sh_pv.wait_dll = false;
    if (ed_dll.last < 0) {
        ShPvFail(ed.error[0] ? ed.error : "C derlemesi başarısız: build/game/build.log");
        return true;
    }
    if (sh_pv.running) ShPvStop();
    if (!EdDllLoad()) {
        ShPvFail(ed.error[0] ? ed.error : "C oyun DLL'i yüklenemedi.");
        return true;
    }
    (void)ShPvStartAt(sh_pv.room[0] ? sh_pv.room : NULL, false, 0, 0);
    return true;
}
// Fare oyuna (oyun penceresindeki gibi): konum karenin pikselinde; tiklar onizleme odaktayken ve karenin icinde basilinca.
// Gorunum (ShPreviewView) yazar, kare (ShPvTick) girdiye aktarir; iki kare arasindaki kisa tik da kaybolmaz (press).
static struct {
    f32 x, y;
    bool inside, left, right, left_press, right_press;
} sh_pv_mouse;
static EnginePad sh_pv_pad; // oyun kolu: platform doldurur (win32_shell.c)
static bool sh_pv_pad_live, sh_pv_pad_was; // live: klavye ve kol su an oyunda (pencere onde, onizleme odakta)
static void ShPvMouseInput(GameInput* in) {
    in->mouse_x = sh_pv_mouse.x;
    in->mouse_y = sh_pv_mouse.y;
    in->mouse_inside = sh_pv_mouse.inside;
    if (sh_pv_mouse.left_press) Engine_SetMouseLeft(in, true);
    if (sh_pv_mouse.right_press) Engine_SetButton(&in->keys[KEY_MOUSE_RIGHT], true);
    sh_pv_mouse.left_press = sh_pv_mouse.right_press = false;
    Engine_SetMouseLeft(in, sh_pv_mouse.left || Engine_PadHolds(KEY_MOUSE_LEFT));
    Engine_SetButton(&in->keys[KEY_MOUSE_RIGHT], sh_pv_mouse.right || Engine_PadHolds(KEY_MOUSE_RIGHT));
}
// Kabuk girdisinden (panel, ayri pencere ya da tam ekran: hangisi ciziyorsa) farenin karedeki yeri ve tuslari.
static void ShPvMouseTrack(ShRect screen, ShRect seen) {
    if (!sh_pv.running || screen.w <= 0 || screen.h <= 0 || sh_pv.frame.width <= 0) return;
    sh_pv_mouse.x = (shu.in.mx - screen.x) * (f32)sh_pv.frame.width / screen.w;
    sh_pv_mouse.y = (shu.in.my - screen.y) * (f32)sh_pv.frame.height / screen.h;
    sh_pv_mouse.inside = ShHover(seen);
    bool own = sh_pv.focus && sh_pv_mouse.inside;
    if (own && shu.in.pressed) sh_pv_mouse.left_press = true;
    if (own && shu.in.rpressed) sh_pv_mouse.right_press = true;
    sh_pv_mouse.left = sh_pv.focus && shu.in.down && (sh_pv_mouse.left || own);
    sh_pv_mouse.right = sh_pv.focus && shu.in.rdown && (sh_pv_mouse.right || own);
}
static void ShNewsAdd(const char* text, bool bad, bool alert); // shell_dialog.c
// --- Bot ve test kurallari (Eksikler 13) -------------------------------------------------------------------------------
static const char* const sh_bot_names[BOT_STYLES] = {"Karışık", "Keşifçi", "Tamamlayıcı", "Hızlı", "Dövüşçü", "Kaotik"};
static const char* const sh_edge_names[BOT_EDGES] = {"",           "can 1 ile",         "boş çantayla", "dolu çantayla", "bütün bayraklar açık", "rastgele değerlerle",
                                                     "rastgele odadan", "arada kaydet-yükle"};
static const char* ShBotName(int code) { // "Keşifçi, can 1 ile" (kisa omurlu)
    static char out[4][72];
    static int turn;
    char* s = out[turn++ & 3];
    if (!BotCodeOk(code)) return sh_bot_names[BOT_MIXED];
    snprintf(s, 72, "%s%s%s", sh_bot_names[code & 15], code >> 4 ? ", " : "", sh_edge_names[code >> 4]);
    return s;
}
// Botun bir adimi. Donus: adim atildi (kayit/yukleme surerken atilmaz, ayni girdi sonra denenir).
static bool ShPvBotStep(void) {
    if (!sh_pv.bot_held) sh_pv.bot_input = BotRunInput(), sh_pv.bot_held = true;
    const bool controls = mag_time_controls;
    if (bot_style != BOT_MIXED) mag_time_controls = false; // isciler de oyle oynar
    const bool ok = ShPvEngineStep(&sh_pv.bot_input);
    mag_time_controls = controls;
    if (!ok) return false;
    sh_pv.bot_held = false;
    ++sh_pv.steps;
    char message[200], text[200];
    const char* kind = BotRunAfter(&sh_pv.bot_input, &sh_pv.bot_result, message, sizeof(message));
    const double now = (double)bot_run.t / 60.0;
    if (sh_pv.bot_until ? bot_run.t < sh_pv.bot_until : !kind && !sh_pv.bot_result.goal) {
        if (!sh_pv.bot_until && bot_run.t % 60 == 0)
            snprintf(sh_pv.status, sizeof(sh_pv.status), "Bot oynuyor (%s, tohum %llu): %.0f sn", ShBotName(BotStyleCode()), (unsigned long long)sh_pv.bot_seed, now);
        else if (bot_run.t % 60 == 0)
            snprintf(sh_pv.status, sizeof(sh_pv.status), "Bulgunun anına sarılıyor: %.0f / %.0f sn", now, (double)sh_pv.bot_until / 60.0);
        return true;
    }
    if (kind) (void)EdExplainSay(message, text, sizeof(text));
    if (sh_pv.bot_until)
        snprintf(sh_pv.status, sizeof(sh_pv.status), "Tohum %llu, %.1f sn: bulgunun anı. Geri sar, kare kare ilerle ya da oynat ve buradan sen oyna.", (unsigned long long)sh_pv.bot_seed, now);
    else if (kind) snprintf(sh_pv.status, sizeof(sh_pv.status), "Bot buldu (%.1f sn): %.150s", now, text);
    else snprintf(sh_pv.status, sizeof(sh_pv.status), "Bot hedefe vardı: %.1f sn. Oynat: buradan sen oyna.", now);
    ShPvBotEnd();
    sh_pv.paused = true;
    sh_pv.accumulator = 0;
    return true;
}
// Bot onizlemede oynamaya baslar; oyun kendi girisinden, isci botlarin pencere boyunda. until > 0: o adima kadar hizli sarilir.
// Kayitlari <proje>/build/bots/onizleme klasorune yazilir (kullanicinin kayitlari korunur).
static bool ShPvBotStart(uint64_t seed, int style, const char* profile, const char* goal, int until) {
    wchar_t home[1100];
    sh_pv.scene[0] = 0, sh_pv.scene_play = 0;
    sh_pv.bot_view = true;
    const int mode = sh_pv.mode;
    sh_pv.mode = SH_PV_ENTRY;
    MagSettingsOverride(profile && profile[0] ? profile : "");
    bool ok = ShPvStartAt(NULL, false, 0, 0);
    if (ok && EdBotsPath(L"build\\bots\\onizleme", home) && wcslen(home) < 690) {
        (void)EdMakeDirs(home);
        EdBotClean(home);
        MagUserHome(home);
    }
    ClearError();
    ok = ok && EdGuardStart(sh_pv.frame.width, sh_pv.frame.height); // oyun bos kayitla yeniden kurulur: iscideki gibi
    MagSettingsOverride("");
    sh_pv.mode = mode;
    if (!ok) {
        MagUserHome(NULL);
        return EdFail(sh_pv.status[0] ? sh_pv.status : "Oyun başlamadı.");
    }
    bot_view_w = sh_pv.frame.width, bot_view_h = sh_pv.frame.height;
    bot_heat = NULL;
    BotStyleSet(EdBotStyleOf(style, seed));
    (void)BotGoalSet(goal ? goal : "");
    BotRunBegin(seed);
    ClearError();
    memset(&sh_pv.bot_result, 0, sizeof(sh_pv.bot_result));
    sh_pv.bot = true, sh_pv.bot_held = false;
    sh_pv.bot_until = until, sh_pv.bot_seed = seed;
    sh_pv.paused = false;
    return true;
}
// Hizli sarma: en cok ms milisaniye. Kayit/yukleme arka plan isi de burada yurur.
static void ShPvBotRush(int ms) {
    const ULONGLONG end = GetTickCount64() + (ULONGLONG)ms;
    while (sh_pv.bot && sh_pv.running && sh_pv.bot_until && GetTickCount64() < end) {
        if (SaveBusy()) {
            MagServiceSave(&sh_pv.frame);
            Sleep(1);
        } else if (!ShPvBotStep() && !SaveBusy())
            break;
    }
    ShPvDraw();
}
// Oynarken test kurallari: bozulan kural bildirilir ve Hata Merkezi'ne yazilir; oyun durmaz. Onizleme bir odanin ortasindan
// baslayabildigi icin ilk adimda zaten bozuk olanlar sorulmaz.
static void ShPvRules(void) {
    if (!sh_pv.rules_ready) {
        EdIntentsLoad();
        BotRulesStart();
        if (bot_rule_count) (void)BotRulesStep();
        sh_pv.rules_ready = true;
        return;
    }
    const int broken = bot_rule_count ? BotRulesStep() : -1;
    if (broken < 0) return;
    const BotRule* r = &bot_rules[broken];
    char text[240];
    EdBotFinding f = {0};
    snprintf(text, sizeof(text), "Test kuralı bozuldu: %s", r->title[0] ? r->title : r->id);
    ShNewsAdd(text, !r->warning, true);
    strcpy_s(f.kind, sizeof(f.kind), r->warning ? "warning" : "rule");
    strcpy_s(f.room, sizeof(f.room), BotRoomId(MAG_ROOM_BASE - Here()));
    snprintf(f.message, sizeof(f.message), "%s [%s]", r->title[0] ? r->title : r->id, r->id);
    EdIssueFound(&f, "preview");
    (void)EdIssuesSave();
}
static bool ShPvTick(GameInput* input, double elapsed) {
    if (ed.playing) return false;
    if (ShPvDll()) return true;
    if (ShPvChanged()) {
        if (sh_pv.running || sh_pv.failed) {
            ShPvReload();
            return true;
        }
        sh_pv.revision = ed_revision;
    }
    if (!sh_pv.running) return false;
    if (sh_pv.bot && sh_pv.bot_until) return ShPvBotRush(30), true;
    if (SaveBusy() || StoryBusy()) {
        MagServiceSave(&sh_pv.frame);
        MagStoryService();
        if (!SaveBusy() && !StoryBusy()) ShPvDraw();
        return true;
    }
    if (Engine_QuitRequested()) {
        ShPvStop();
        strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Oyun çıkış istedi: önizleme durdu.");
        return true;
    }
    static GameInput quiet;
    GameInput* in = input && sh_pv.focus ? input : &quiet;
    if (in == input) ShPvMouseInput(in);
    if (input && (sh_pv_pad.connected || sh_pv_pad_was)) // odak yoksa kolun tuslari birakilir (NULL)
        Engine_PadInput(input, in == input && sh_pv_pad_live ? &sh_pv_pad : NULL, (f32)elapsed);
    sh_pv_pad_was = sh_pv_pad.connected;
    int steps = 0;
    if (sh_pv.paused) {
        if (sh_pv.step_once) steps = 1;
        sh_pv.step_once = false;
    } else {
        const int speed = sh_pv.speed ? sh_pv.speed : 100, most = speed > 100 ? 6 * speed / 100 : 6;
        sh_pv.accumulator += (elapsed > 0.1 ? 0.1 : elapsed) * (double)speed / 100.0;
        while (sh_pv.accumulator >= 1.0 / 60.0 - 1e-9 && steps < most) {
            sh_pv.accumulator -= 1.0 / 60.0;
            ++steps;
        }
    }
    // Geri sarildiysa: kare kare kayitli gelecekten ilerler; oynatinca o andan yeni dal acilir (eski gelecek korunur).
    if (steps && !MagHistoryCanStep()) {
        if (sh_pv.paused && ReplayStep() < ReplayLength()) {
            (void)ReplaySeek(ReplayStep() + 1);
            return true;
        }
        if (!ReplayFork()) {
            strcpy_s(sh_pv.status, sizeof(sh_pv.status), "Yeni dal açılamadı.");
            return false;
        }
        ClearError();
    }
    const ULONGLONG began = GetTickCount64();
    for (int i = 0; i < steps; ++i) {
        if (i >= 6 && GetTickCount64() - began > 40) { // hizli oynatmada yavas makine: editor donmasin, kalan sure atilir
            sh_pv.accumulator = 0;
            break;
        }
        EdReportBegin();
        const bool live = sh_pv.bot, stepped = live ? ShPvBotStep() : ShPvEngineStep(in);
        EdReportEnd();
        if (!stepped) break;
        Engine_BeginInputFrame(in);
        if (live && sh_pv.paused) break; // buldu ya da hedefe vardi
        if (!live) ShPvRules();
        if (!live) ++sh_pv.steps;
        if (mag_script_break_hit) { // 25.8: kesme noktasi satiri calisti -> onizleme o karede durur
            mag_script_break_hit = false;
            MagScriptTraceStop();
            sh_pv.paused = true;
            sh_pv.accumulator = 0;
            ++sh_pv.break_hits;
            snprintf(sh_pv.status, sizeof(sh_pv.status), "%.190s", mag_script_break_text);
            break;
        }
    }
    if (sh_pv.running && MagScriptError()[0]) {
        char text[200];
        sprintf_s(text, sizeof(text), "Betik: %.180s", MagScriptError());
        strcpy_s(sh_pv.status, sizeof(sh_pv.status), text);
    }
    if (steps) ShPvDraw();
    return steps > 0;
}

// --- Gorunum (kabuk cizimi) --------------------------------------------------------------------------------------------

// Simgeler dikdortgenlerle: oynat, duraklat, kare, geri sar, bastan.
static void ShPvTriangle(ShRect r, bool left, u32 color) {
    int cols = (int)ceilf(r.w);
    for (int i = 0; i < cols; ++i) {
        f32 k = (f32)i / (f32)(cols > 1 ? cols - 1 : 1);
        f32 t = left ? k : 1.0f - k, hh = r.h * t;
        ShFill((ShRect){r.x + (f32)i, r.y + (r.h - hh) * 0.5f, 1, fmaxf(1, hh)}, color);
    }
}
enum { SH_ICON_PLAY, SH_ICON_PAUSE, SH_ICON_STEP, SH_ICON_REWIND, SH_ICON_RESTART };
static bool ShIconButton(uint64_t id, ShRect r, int icon, bool on) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    u32 fill = shu.active == id ? t->pressed : ShHover(r) ? t->hover : on ? t->accent_soft : 0;
    if (fill) ShFillRound(r, 4, fill);
    if (ShIconReady()) { // Windows simgeleri (5 Kasim 2026)
        static const u32 glyphs[5] = {SHI_PLAY, SHI_PAUSE, SHI_NEXT, SHI_REWIND, SHI_PREVIOUS};
        ShIcon(r, glyphs[icon >= 0 && icon < 5 ? icon : 0], 15, on ? t->accent : t->text);
        return clicked;
    }
    u32 c = t->text;
    f32 s = fminf(r.w, r.h) * 0.42f, cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
    ShRect box = {cx - s * 0.5f, cy - s * 0.5f, s, s};
    if (icon == SH_ICON_PLAY) ShPvTriangle((ShRect){box.x + s * 0.1f, box.y, s * 0.85f, s}, false, c);
    if (icon == SH_ICON_PAUSE) {
        ShFill((ShRect){box.x + s * 0.12f, box.y, s * 0.28f, s}, c);
        ShFill((ShRect){box.x + s * 0.6f, box.y, s * 0.28f, s}, c);
    }
    if (icon == SH_ICON_STEP) {
        ShPvTriangle((ShRect){box.x, box.y, s * 0.62f, s}, false, c);
        ShFill((ShRect){box.x + s * 0.74f, box.y, s * 0.22f, s}, c);
    }
    if (icon == SH_ICON_REWIND) {
        ShPvTriangle((ShRect){box.x, box.y, s * 0.5f, s}, true, c);
        ShPvTriangle((ShRect){box.x + s * 0.5f, box.y, s * 0.5f, s}, true, c);
    }
    if (icon == SH_ICON_RESTART) {
        ShFill((ShRect){box.x + s * 0.04f, box.y, s * 0.2f, s}, c);
        ShPvTriangle((ShRect){box.x + s * 0.3f, box.y, s * 0.66f, s}, true, c);
    }
    return clicked;
}

// Kucuk metin dugmesi (- +).
static bool ShIconButtonText(uint64_t id, ShRect r, const char* label) {
    bool clicked = ShClick(id, r);
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 4, shu.active == id ? t->pressed : ShHover(r) ? t->hover : t->panel_alt);
    if (ShIconReady() && (!strcmp(label, "-") || !strcmp(label, "+"))) // yakinlastir/uzaklastir simgeleri
        ShIcon(r, label[0] == '-' ? SHI_ZOOM_OUT : SHI_ZOOM_IN, 13, t->text);
    else
        ShTextIn(SH_FONT_BODY, r, 13, t->text, label, SH_ALIGN_CENTER);
    return clicked;
}
// Kip dugmesi: seviye tasarimcisinda kamera, animatorde durum, UI/UX'te cozunurluk.
static void ShPvModeButton(void) {
    if (sh_pv.mode == SH_PV_GAME && sh_pv.running) {
        sh_pv.free_camera = !sh_pv.free_camera;
        if (sh_pv.free_camera) {
            sh_pv.cam_x = MagCameraX();
            sh_pv.cam_y = MagCameraY();
            (void)CameraPan(sh_pv.cam_x, sh_pv.cam_y, 0);
        } else
            MagCameraFollow();
        ShPvDraw();
    } else if (sh_pv.mode == SH_PV_STAGE && sh_pv.running) {
        ShPvNextClip();
        if (sh_pv.paused) sh_pv.step_once = true;
    } else if (sh_pv.mode == SH_PV_SCREEN) {
        sh_pv.size = (sh_pv.size + 1) % SH_PV_SIZES;
        bool paused = sh_pv.paused;
        (void)ShPvStartAt(sh_pv.room[0] ? sh_pv.room : NULL, false, 0, 0);
        sh_pv.paused = paused && sh_pv.running;
    }
}
static ShRect sh_pv_screen; // son karenin ekrandaki yeri (testler ve odak)
static ShRect sh_pv_seen; // karenin panelde gorunen kismi (1:1'de kirpilir): tik ve odak buna gore
static void ShSettingsSave(void); // shell.c: onizleme cozunurlugu kalici
static bool ShFieldChoice(uint64_t id, ShRect r, const char* label, const char* shown, const char* const* items, int count,
                          int* picked); // shell_fields.c
static void (*sh_pv_edit)(void); // karede duzenleme (seviye rolu: nesne tasima, level_objects_screen.c); basiyi yiyebilir
// Onizlemede kamera olcegi (25.4d): oyunun kamerasi Set(CAMERA, ZOOM) ile; geri sarilinca kayittan doner.
static void ShPvZoom(f32 factor) {
    if (!sh_pv.running) return;
    f32 z = mag_camera_scale * factor;
    z = z < 0.25f ? 0.25f : z > 4 ? 4 : z;
    (void)Set(CAMERA, ZOOM, z);
    mag_camera_zoom_now = z * (mag_camera_zoom_now / (mag_camera_scale > 0 ? mag_camera_scale : 1)); // hemen gorunsun
    MagUpdateCamera();
    ShPvDraw();
}
// Serbest kamera: karede surukle; kamera dunya biriminde kayar (oda sinirinda durur).
static f32 sh_pv_drag_x, sh_pv_drag_y;
static void ShPvFreeCamera(void) {
    if (sh_pv.mode != SH_PV_GAME || !sh_pv.free_camera || !sh_pv.running) return;
    uint64_t id = ShId("pv.drag", 0);
    if (shu.in.pressed && ShHover(sh_pv_seen)) {
        shu.active = id;
        sh_pv_drag_x = shu.in.mx;
        sh_pv_drag_y = shu.in.my;
    }
    if (shu.active != id || !shu.in.down || sh_pv_screen.w < 1) return;
    f32 k = (f32)sh_pv.frame.width / sh_pv_screen.w / MagCameraZoom();
    f32 dx = (shu.in.mx - sh_pv_drag_x) * k, dy = (shu.in.my - sh_pv_drag_y) * k;
    if (dx == 0 && dy == 0) return;
    sh_pv_drag_x = shu.in.mx;
    sh_pv_drag_y = shu.in.my;
    (void)CameraPan(MagCameraX() - dx, MagCameraY() - dy, 0);
    sh_pv.cam_x = MagCameraX();
    sh_pv.cam_y = MagCameraY();
    ShPvDraw();
}
// Sigan kadar yazi (tasma sayilmaz): sigmazsa sondan kisaltilir.
static void ShPvLine(ShRect r, f32 size, u32 color, const char* text) {
    char line[512];
    size_t n = strnlen(text, sizeof(line) - 1); // uzun metin cokertmez: tampona sigani alinir
    while (n && n < strlen(text) && (text[n] & 0xC0) == 0x80) --n;
    memcpy(line, text, n);
    line[n] = 0;
    r.w += 1; // tam sigan yazi yuvarlamadan kesilmesin
    if (n && ShTextWidth(SH_FONT_BODY, line, size) > r.w) { // sigmayan: sondan kisalt, "…" ekle (5 Kasim 2026)
        char shown[520] = "";
        while (n) {
            do --n;
            while (n && (line[n] & 0xC0) == 0x80); // UTF-8 karakter sinirinda kes
            line[n] = 0;
            while (n && line[n - 1] == ' ') line[--n] = 0;
            snprintf(shown, sizeof(shown), "%s…", line);
            if (ShTextWidth(SH_FONT_BODY, shown, size) <= r.w) break;
        }
        if (n) ShTextIn(SH_FONT_BODY, r, size, color, shown, SH_ALIGN_LEFT);
        return;
    }
    if (n) ShTextIn(SH_FONT_BODY, r, size, color, line, SH_ALIGN_LEFT);
}
// Ses kipi: calan sesler (dosya, kanal, kazanc) ve kanal duzeyleri karenin altinda.
static void ShPvSoundList(ShRect area) {
    static const char* buses[4] = {"efekt", "müzik", "ortam", "arayüz"};
    f32 line = ShDp(18), y = area.y + area.h - ShDp(6);
    int rows = 0;
    for (int i = 0; i < MAG_VOICE_LIMIT; ++i) rows += mag_audio.voices[i].file[0] != 0;
    int fit = (int)((area.h * 0.5f) / line) - 1;
    if (fit < 1) return;
    if (rows > fit) rows = fit;
    f32 h = line * (f32)(rows + 1) + ShDp(8);
    ShRect box = {area.x, y - h, area.w, h};
    ShFill(box, 0x131313);
    char text[200];
    sprintf_s(text, sizeof(text), "Kanallar  efekt %d · müzik %d · ortam %d · arayüz %d", AudioLevel(0), AudioLevel(1),
              AudioLevel(2), AudioLevel(3));
    ShPvLine((ShRect){box.x + ShDp(8), box.y + ShDp(4), box.w - ShDp(16), line}, 11, shu.theme.dim, text);
    int shown = 0;
    for (int i = 0; i < MAG_VOICE_LIMIT && shown < rows; ++i) {
        const MagVoice* v = &mag_audio.voices[i];
        if (!v->file[0]) continue;
        const char* name = strrchr(v->file, '/');
        sprintf_s(text, sizeof(text), "%s  %s%s  %%%d", name ? name + 1 : v->file,
                  v->bus >= 0 && v->bus < 4 ? buses[v->bus] : "?", v->layer ? " katman" : "", v->gain / 10);
        ++shown;
        ShPvLine((ShRect){box.x + ShDp(8), box.y + ShDp(4) + line * (f32)shown, box.w - ShDp(16), line}, 12, shu.theme.text,
                 text);
    }
}

// Kareyi hedefin dikdortgenine olcekler (en-boy korunur; kip SH_PV_*). Buyurken en yakin komsu (pikseller net), kuculurken
// alan ortalamasi (ince yazi ve cizgi kaybolmaz). Donus: karenin tamami (1:1'de alandan buyuk olabilir; cizim alana kirpilir).
// Panelde kullanicinin yakinlastirmasi (tekerlek, orta tus; tam ekran ve oyun penceresi kullanmaz).
static ShZoom sh_pv_view;
static f32 ShPvBaseScale(ShRect area, int mode) {
    int fw = sh_pv.frame.width, fh = sh_pv.frame.height;
    if (fw < 1 || fh < 1) return 1;
    f32 fit = fminf(area.w / (f32)fw, area.h / (f32)fh), k = fit;
    if (mode == SH_PV_INTEGER && fit >= 1) k = floorf(fit);
    if (mode == SH_PV_ONE) k = 1;
    return k;
}
static ShRect ShPvBlitModeEx(ShRect area, int mode, const ShZoom* view) {
    GameOffscreenBuffer* dst = shu.target;
    int fw = sh_pv.frame.width, fh = sh_pv.frame.height;
    if (fw < 1 || fh < 1) return area;
    f32 k = ShPvBaseScale(area, mode);
    if (view && view->zoom > 0) k *= view->zoom;
    if ((f32)fw * k > 16384) k = 16384 / (f32)fw;
    if ((f32)fh * k > 16384) k = 16384 / (f32)fh;
    int w = (int)((f32)fw * k + 0.001f), h = (int)((f32)fh * k + 0.001f);
    int x0 = (int)floorf(area.x + (area.w - (f32)w) * 0.5f + (view ? view->x : 0)),
        y0 = (int)floorf(area.y + (area.h - (f32)h) * 0.5f + (view ? view->y : 0));
    ShRect at = {(f32)x0, (f32)y0, (f32)w, (f32)h};
    sh_pv_shown_k = k;
    if (!dst || !sh_pv.frame.memory || w < 2 || h < 2) return at;
    int cx0 = (int)fmaxf(area.x, 0), cy0 = (int)fmaxf(area.y, 0);
    int cx1 = (int)fminf(area.x + area.w, (f32)dst->width), cy1 = (int)fminf(area.y + area.h, (f32)dst->height);
    const u32* src = sh_pv.frame.memory;
    bool shrink = w < fw || h < fh;
    // Gorunen sutunlar ve kaynak araliklari bir kez (13 Aralik: kucultme satir satir, kaynak sirayla okunur; eskiden
    // her hedef piksel kutusunu ayri okuyordu, 1080p kare ~4,5 ms suruyordu).
    int i0 = cx0 - x0 > 0 ? cx0 - x0 : 0, i1 = cx1 - x0 < w ? cx1 - x0 : w;
    if (i1 <= i0) return at;
    static int* cols;
    static int cols_cap;
    if (cols_cap < w + 1) {
        int* c2 = (int*)realloc(cols, sizeof(int) * (size_t)(w + 1));
        if (!c2) return at;
        cols = c2;
        cols_cap = w + 1;
    }
    static unsigned recip[1025];
    if (!recip[1])
        for (unsigned n = 1; n <= 1024; ++n) recip[n] = (65536u + n - 1) / n;
    for (int i = i0; i <= i1; ++i) cols[i] = (int)((long long)i * fw / w);
    // Kucultme: kaynak satirlari sutun sutun toplanir (sirali, sik dongu), sonra hedef sutunlarin kutulari.
    int xs0 = cols[i0], xs1 = cols[i1] > cols[i1 - 1] ? cols[i1] : cols[i1 - 1] + 1;
    if (xs1 > fw) xs1 = fw;
    static unsigned *rs, *gs, *bs;
    static int src_cap;
    if (shrink && src_cap < fw) {
        unsigned* r2 = (unsigned*)realloc(rs, sizeof(unsigned) * (size_t)fw);
        if (r2) rs = r2;
        unsigned* g2 = (unsigned*)realloc(gs, sizeof(unsigned) * (size_t)fw);
        if (g2) gs = g2;
        unsigned* b2 = (unsigned*)realloc(bs, sizeof(unsigned) * (size_t)fw);
        if (b2) bs = b2;
        if (!r2 || !g2 || !b2) return at;
        src_cap = fw;
    }
    for (int j = 0; j < h; ++j) {
        int y = y0 + j;
        if (y < cy0 || y >= cy1) continue;
        u32* row = (u32*)((unsigned char*)dst->memory + (size_t)y * (size_t)dst->pitch);
        int sy0 = (int)((long long)j * fh / h), sy1 = (int)((long long)(j + 1) * fh / h);
        if (sy1 <= sy0) sy1 = sy0 + 1;
        if (sy1 > fh) sy1 = fh;
        if (!shrink) {
            const u32* line = src + (size_t)sy0 * (size_t)fw;
            for (int i = i0; i < i1; ++i) row[x0 + i] = line[cols[i]];
            continue;
        }
        size_t span = sizeof(unsigned) * (size_t)(xs1 - xs0);
        memset(rs + xs0, 0, span);
        memset(gs + xs0, 0, span);
        memset(bs + xs0, 0, span);
        for (int sy = sy0; sy < sy1; ++sy) {
            const u32* line = src + (size_t)sy * (size_t)fw;
            for (int sx = xs0; sx < xs1; ++sx) {
                u32 c = line[sx];
                rs[sx] += (c >> 16) & 255, gs[sx] += (c >> 8) & 255, bs[sx] += c & 255;
            }
        }
        unsigned rows = (unsigned)(sy1 - sy0);
        for (int i = i0; i < i1; ++i) { // bolme yerine ters carpma (piksel basina uc bolme kareyi yavaslatiyordu)
            int a0 = cols[i], a1 = cols[i + 1] > a0 ? cols[i + 1] : a0 + 1;
            if (a1 > fw) a1 = fw;
            unsigned r = 0, g = 0, b = 0, n = rows * (unsigned)(a1 - a0);
            for (int sx = a0; sx < a1; ++sx) r += rs[sx], g += gs[sx], b += bs[sx];
            if (!n) n = 1;
            if (n <= 1024) {
                unsigned inv = recip[n];
                r = (r * inv) >> 16, g = (g * inv) >> 16, b = (b * inv) >> 16;
            } else
                r /= n, g /= n, b /= n;
            row[x0 + i] = (r > 255 ? 255 : r) << 16 | (g > 255 ? 255 : g) << 8 | (b > 255 ? 255 : b);
        }
    }
    return at;
}
static ShRect ShPvBlitMode(ShRect area, int mode) { return ShPvBlitModeEx(area, mode, NULL); }
static ShRect ShPvBlit(ShRect area) {
    return ShPvBlitModeEx(area, sh_pv.scale, &sh_pv_view);
}
// Tekerlek: imlecin altindaki nokta yerinde kalacak bicimde yakinlas; orta tus: kaydir. Serbest kamerada tekerlek kameranin.
static void ShPvViewInput(ShRect area) {
    ShInput* in = &shu.in;
    ShZoom* z = &sh_pv_view;
    if (ShHover(area) && in->wheel) {
        f32 was = z->zoom > 0 ? z->zoom : 1, next = fminf(16, fmaxf(0.25f, was * (in->wheel > 0 ? 1.25f : 0.8f)));
        if (fabsf(next - 1) < 0.01f) next = 1;
        f32 cx = area.x + area.w * 0.5f + z->x, cy = area.y + area.h * 0.5f + z->y, ratio = next / was;
        cx = in->mx - (in->mx - cx) * ratio, cy = in->my - (in->my - cy) * ratio;
        z->zoom = next, z->x = cx - (area.x + area.w * 0.5f), z->y = cy - (area.y + area.h * 0.5f);
        in->wheel = 0;
    }
    // Orta tus hep kaydirir; sag tus oyun odakta degilken (odaktayken sag tus oyunundur).
    bool rp = in->rpressed;
    if (sh_pv.focus) in->rpressed = false;
    f32 dx, dy;
    if (ShDragPan(area, &z->drag, &dx, &dy)) z->x += dx, z->y += dy;
    if (sh_pv.focus) in->rpressed = rp;
    int fw = sh_pv.frame.width, fh = sh_pv.frame.height;
    if (fw > 0 && fh > 0) { // karenin en az 40 dp'si alanda kalir
        f32 k = ShPvBaseScale(area, sh_pv.scale) * (z->zoom > 0 ? z->zoom : 1), hw = (f32)fw * k * 0.5f, hh = (f32)fh * k * 0.5f;
        f32 lx = fmaxf(0, hw + area.w * 0.5f - ShDp(40)), ly = fmaxf(0, hh + area.h * 0.5f - ShDp(40));
        z->x = fmaxf(-lx, fminf(lx, z->x)), z->y = fmaxf(-ly, fminf(ly, z->y));
    }
}

// Hizli yol (13 Aralik): oyun karesi degisince yalniz onizleme alani yenilenir (win32_shell.c ShWin32FastPreview); butun
// editoru her oyun adiminda yeniden cizmek 8-18 ms suruyordu. Tam karede onizlemenin ustune sonradan baska bir sey cizildiyse
// (menu, pencere, surukleme, ipucu) ornekler tutmaz ve hizli yol bir sonraki tam kareye kadar kapanir.
static struct {
    ShRect area;
    const GameOffscreenBuffer* target;
    int n, xs, ys;
    f32 x0, y0, dx, dy;
    u32 samples[4096];
    bool valid, ok;
} sh_pv_fast;
static void ShPvFastSnapshot(ShRect area) {
    const GameOffscreenBuffer* b = shu.target;
    ShRect in = {sh_pv_seen.x + 2, sh_pv_seen.y + 2, sh_pv_seen.w - 4, sh_pv_seen.h - 4};
    sh_pv_fast.valid = false;
    if (!b || !b->memory || in.w < 16 || in.h < 16 || in.x < 0 || in.y < 0 || in.x + in.w > (f32)b->width || in.y + in.h > (f32)b->height)
        return;
    sh_pv_fast.area = area;
    sh_pv_fast.target = b;
    sh_pv_fast.xs = (int)fminf(64, in.w / 6), sh_pv_fast.ys = (int)fminf(64, in.h / 6);
    sh_pv_fast.x0 = in.x, sh_pv_fast.y0 = in.y;
    sh_pv_fast.dx = in.w / (f32)sh_pv_fast.xs, sh_pv_fast.dy = in.h / (f32)sh_pv_fast.ys;
    int n = 0;
    for (int j = 0; j < sh_pv_fast.ys; ++j)
        for (int i = 0; i < sh_pv_fast.xs; ++i) {
            int x = (int)(in.x + ((f32)i + 0.5f) * sh_pv_fast.dx), y = (int)(in.y + ((f32)j + 0.5f) * sh_pv_fast.dy);
            sh_pv_fast.samples[n++] = *(const u32*)((const unsigned char*)b->memory + (size_t)y * (size_t)b->pitch + (size_t)x * 4);
        }
    sh_pv_fast.n = n;
    sh_pv_fast.valid = true;
}
// Tam karenin sonunda: onizleme alani karenin kendisi mi kaldi?
static bool ShPvFastCheck(const GameOffscreenBuffer* b) {
    sh_pv_fast.ok = false;
    if (!sh_pv_fast.valid || b != sh_pv_fast.target || !sh_pv.running || sh_pv_fullscreen) return false;
    int n = 0;
    for (int j = 0; j < sh_pv_fast.ys; ++j)
        for (int i = 0; i < sh_pv_fast.xs; ++i) {
            int x = (int)(sh_pv_fast.x0 + ((f32)i + 0.5f) * sh_pv_fast.dx), y = (int)(sh_pv_fast.y0 + ((f32)j + 0.5f) * sh_pv_fast.dy);
            if (sh_pv_fast.samples[n++] != *(const u32*)((const unsigned char*)b->memory + (size_t)y * (size_t)b->pitch + (size_t)x * 4))
                return false;
        }
    return sh_pv_fast.ok = true;
}
// Onizleme gorunumu: ustte denetimler, altinda oyun karesi. Kareye tiklamak klavyeyi onizlemeye verir (Esc birakir).
// Basarim kutusu: karenin sol ustunde; hedef 60 adim/sn = adim + cizim 16,7 ms'nin altinda.
static void ShPvMetrics(ShRect area) {
    const MagMetrics* m = &mag_metrics;
    char line[6][96];
    const double frame = (m->step_avg_us + m->frame_avg_us) / 1000.0;
    sprintf_s(line[0], 96, "Kare %.1f ms / 16,7", frame);
    sprintf_s(line[1], 96, "Oyun %.2f ms (en çok %.1f)", m->step_avg_us / 1000.0, m->step_max_us / 1000.0);
    sprintf_s(line[2], 96, "Çizim %.2f ms · %d komut", m->frame_avg_us / 1000.0, m->commands);
    sprintf_s(line[3], 96, "Oyun dili %lld komut/adım", m->vm_last);
    sprintf_s(line[4], 96, "Oda %.1f ms · %d nesne", m->room_ms, mag_prop_count);
    sprintf_s(line[5], 96, "Görseller %.0f MB", (double)mag_image_bytes / 1048576.0);
    f32 w = 0, h = ShDp(18);
    for (int i = 0; i < 6; ++i) w = fmaxf(w, ShTextWidth(SH_FONT_BODY, line[i], 12));
    ShRect box = {area.x + ShDp(8), area.y + ShDp(8), w + ShDp(20), h * 6 + ShDp(12)};
    if (box.w > area.w - ShDp(16) || box.h > area.h - ShDp(16)) return;
    ShFillRound(box, 4, 0x14181C);
    for (int i = 0; i < 6; ++i)
        ShTextIn(SH_FONT_BODY, (ShRect){box.x + ShDp(10), box.y + ShDp(6) + h * (f32)i, w + ShDp(4), h}, 12,
                 i == 0 ? (frame > 16.7 ? 0xE06C75 : frame > 10 ? 0xE5C07B : 0x6CC28A) : 0xC9CED2, line[i], SH_ALIGN_LEFT);
    sh_pv_fast.valid = false; // kutu karenin ustunde: hizli yol onu silmesin
}
// Oyunun sesi (Eksikler 18): onizlemeye tiklanip oynanirken, tam ekranda, "Buradan oynat"ta ve Sinematik rolunde duyulur;
// dugme kapatir. Agir cekim, bot ve duraklatmada ses yok.
static bool sh_pv_mute;
static bool ShPvSoundOn(void) {
    return !sh_pv_mute && sh_pv.running && !sh_pv.paused && !sh_pv.bot && (!sh_pv.speed || sh_pv.speed == 100) &&
           (sh_pv.focus || sh_pv_fullscreen || sh_pv.talk_from[0] || sh_pv.mode == SH_PV_CINEMA);
}
static void ShPreviewView(ShRect r) {
    const ShTheme* t = &shu.theme;
    f32 bh = ShDp(30), gap = ShDp(4);
    f32 x = r.x;
    if (ShIconButton(ShId("pv.play", 0), (ShRect){x, r.y, bh, bh}, sh_pv.paused ? SH_ICON_PLAY : SH_ICON_PAUSE, sh_pv.paused))
        ShPvPause(!sh_pv.paused);
    x += bh + gap;
    if (ShIconButton(ShId("pv.step", 0), (ShRect){x, r.y, bh, bh}, SH_ICON_STEP, false)) {
        if (!sh_pv.paused) ShPvPause(true);
        ShPvStep();
    }
    x += bh + gap;
    if (ShIconButton(ShId("pv.rewind", 0), (ShRect){x, r.y, bh, bh}, SH_ICON_REWIND, false)) ShPvRewind(1);
    x += bh + gap;
    if (ShIconButton(ShId("pv.restart", 0), (ShRect){x, r.y, bh, bh}, SH_ICON_RESTART, false)) ShPvRestart();
    x += bh + gap;
    { // Goz: oyunda gorunmeyenler (carpisma, alan, dusman gorusu, adlar) ve oyun hizi
        static const int speeds[5] = {25, 50, 100, 200, 400};
        const uint64_t id = ShId("pv.view", 0);
        const ShRect at = {x, r.y, bh, bh};
        const int now = sh_pv.speed ? sh_pv.speed : 100;
        ShFieldSeen(id, at);
        if (ShButtonIcon(id, at, SHI_EYE, NULL, SH_BUTTON_QUIET, mag_debug_view != 0 || now != 100)) {
            static char text[14][64];
            static const char* items[14];
            static const char* views[4] = {"Çarpışma (duvar, nesne)", "Alanlar, kapılar, çukurlar", "Düşman görüşü ve menzili", "Nesne adları"};
            for (int k = 0; k < 4; ++k) sprintf_s(text[k], 64, "%s  %s", mag_debug_view & (1 << k) ? "✓" : "   ", views[k]);
            strcpy_s(text[4], 64, mag_debug_view == MAG_VIEW_ALL ? "     Hiçbirini gösterme" : "     Hepsini göster");
            strcpy_s(text[5], 64, "-");
            for (int k = 0; k < 5; ++k)
                sprintf_s(text[6 + k], 64, "%s  Hız %%%d%s", speeds[k] == now ? "✓" : "   ", speeds[k], k == 0 ? " (ağır çekim)" : k == 4 ? " (hızlı)" : "");
            strcpy_s(text[11], 64, "-");
            sprintf_s(text[12], 64, "%s  Başarım (kare süresi, bellek)", sh_pv.metrics ? "✓" : "   ");
            sprintf_s(text[13], 64, "%s  Oyunun sesi", sh_pv_mute ? "   " : "✓");
            for (int k = 0; k < 14; ++k) items[k] = text[k];
            ShFieldMenuOpen(id, at.x, at.y + at.h, items, 14);
        }
        int picked = -1;
        if (ShFieldMenuPicked(id, &picked)) {
            if (picked >= 0 && picked < 4) mag_debug_view ^= 1 << picked;
            if (picked == 4) mag_debug_view = mag_debug_view == MAG_VIEW_ALL ? 0 : MAG_VIEW_ALL;
            if (picked == 12) sh_pv.metrics = !sh_pv.metrics;
            if (picked == 13) sh_pv_mute = !sh_pv_mute, sh_pv_save = true;
            if (picked >= 6 && picked < 11) sh_pv.speed = speeds[picked - 6], sh_pv.accumulator = 0;
            if (picked >= 0 && picked <= 4) ShPvDraw(); // duraklatilmisken de hemen gorunur
        }
        x += bh;
    }
    if (r.w > ShDp(300)) { // hoparlor: oyunun sesi acik / kapali
        const ShRect at = {x + gap, r.y, bh, bh};
        ShFieldSeen(ShId("pv.sound", 0), at);
        if (ShButtonIcon(ShId("pv.sound", 0), at, sh_pv_mute ? SHI_MUTE : SHI_VOLUME, NULL, SH_BUTTON_QUIET, sh_pv_mute))
            sh_pv_mute = !sh_pv_mute, sh_pv_save = true;
        x += bh + gap;
    }
    x += ShDp(10);
    // Sagda: ayri pencere (ikinci monitore tasinabilir, boyutlanir) ve tam ekran (F11; Esc ya da F11 cikar).
    f32 right = r.x + r.w;
    if (r.w > ShDp(260)) {
        ShRect full = {right - bh, r.y, bh, bh}, win = {right - 2 * bh - gap, r.y, bh, bh};
        ShFieldSeen(ShId("pv.full", 0), full);
        ShFieldSeen(ShId("pv.window", 0), win);
        if (ShButtonIcon(ShId("pv.full", 0), full, SHI_FULLSCREEN, "", SH_BUTTON_NORMAL, false)) sh_pv_want_full = true;
        if (ShButtonIcon(ShId("pv.window", 0), win, SHI_NEW_WINDOW, "", SH_BUTTON_NORMAL, sh_pv_windowed)) sh_pv_want_window = true;
        right = win.x - ShDp(6);
    }
    char line[200];
    if (sh_pv.status[0])
        strcpy_s(line, sizeof(line), sh_pv.status);
    else if (!sh_pv.running)
        strcpy_s(line, sizeof(line), "Durdu");
    else if (sh_pv.paused)
        strcpy_s(line, sizeof(line), "Duraklatıldı");
    else if (sh_pv.speed && sh_pv.speed != 100)
        sprintf_s(line, sizeof(line), "%.1f sn · hız %%%d", (double)ReplayStep() / 60.0, sh_pv.speed);
    else
        sprintf_s(line, sizeof(line), "%.1f sn", (double)ReplayStep() / 60.0);
    ShRect info = {x, r.y, right - x, bh};
    if (info.w > ShDp(40)) {
        if (ShTextWidth(SH_FONT_BODY, line, 12) > info.w) line[0] = 0; // dar panelde yazi yok (tasma olmaz)
        if (sh_pv.running && !sh_pv.paused && !sh_pv.status[0] && line[0]) { // calisiyor: yesil nokta
            ShFillRound((ShRect){info.x, info.y + info.h * 0.5f - ShDp(3), ShDp(6), ShDp(6)}, 3, 0x6CC28A);
            info.x += ShDp(12), info.w -= ShDp(12);
        }
        ShTextIn(SH_FONT_BODY, info, 12, sh_pv.status[0] ? 0xE5C07B : t->dim, line, SH_ALIGN_LEFT);
    }
    f32 top = r.y + bh + ShDp(6);
    char label[64] = "";
    if (sh_pv.mode == SH_PV_GAME) strcpy_s(label, sizeof(label), sh_pv.free_camera ? "Serbest kamera" : "Oyun kamerası");
    if (sh_pv.mode == SH_PV_STAGE && sh_pv.clip >= 0 && sh_pv.clip < MAG_ANIM_COUNT)
        sprintf_s(label, sizeof(label), "Durum: %s", sh_pv_clips[sh_pv.clip]);
    if (sh_pv.mode == SH_PV_SCREEN) {
        int sw_, sh_;
        ShPvSizeOf(sh_pv.size, &sw_, &sh_);
        sprintf_s(label, sizeof(label), "%d × %d", sw_, sh_);
    }
    if (sh_pv.running && r.h > ShDp(120)) {
        // Olcek (en sagda, her kipte): Sigdir / Tam kat / 1:1 ve gorunen yuzde.
        f32 scw = ShDp(128), avail = r.w;
        if (r.w > ShDp(300)) {
            char shown_scale[48];
            int picked = -1;
            snprintf(shown_scale, sizeof(shown_scale), "%s · %%%d", sh_pv.scale == SH_PV_INTEGER ? "Tam kat" : sh_pv_scale_names[sh_pv.scale],
                     (int)(sh_pv_shown_k * 100.0f + 0.5f));
            if (ShFieldChoice(ShId("pv.scale", 0), (ShRect){r.x + r.w - scw, top, scw, ShDp(28)}, NULL, shown_scale,
                              sh_pv_scale_names, SH_PV_SCALES, &picked) &&
                picked >= 0 && picked < SH_PV_SCALES && picked != sh_pv.scale) {
                sh_pv.scale = picked;
                ShSettingsSave();
            }
            avail -= scw + ShDp(8);
        }
        // Ic cozunurluk (her kipte, animator sahnesi haric): proje cozunurlugu sabitse yalniz UI ekraninda denenir.
        int gw0, gh0;
        bool fixed = sh_pv.mode != SH_PV_SCREEN && EdGameResolution(&gw0, &gh0);
        f32 sw = sh_pv.mode == SH_PV_STAGE || fixed ? 0 : ShDp(112);
        if (sw > 0 && avail - sw - ShDp(8) > ShDp(40)) {
            avail -= sw + ShDp(8);
            int picked = -1, gw, gh;
            char game[40], shown[24];
            const char* names[SH_PV_SIZES];
            ShPvSizeOf(0, &gw, &gh);
            sprintf_s(game, sizeof(game), "Oyun · %d × %d", gw, gh); // listede; kutuda yalniz boyut
            sprintf_s(shown, sizeof(shown), "%d × %d", gw, gh);
            for (int i = 0; i < SH_PV_SIZES; ++i) names[i] = i ? sh_pv_size_names[i] : game;
            f32 size_x = r.x + avail + ShDp(8); // olcek seciminin solunda
            if (ShFieldChoice(ShId("pv.size", 0), (ShRect){size_x, top, sw, ShDp(28)}, NULL,
                              sh_pv.size > 0 && sh_pv.size < SH_PV_SIZES ? names[sh_pv.size] : shown, names,
                              SH_PV_SIZES, &picked) &&
                picked >= 0 && picked < SH_PV_SIZES && picked != sh_pv.size) {
                sh_pv.size = picked;
                bool paused = sh_pv.paused;
                (void)ShPvStartAt(sh_pv.room[0] ? sh_pv.room : NULL, false, 0, 0);
                sh_pv.paused = paused && sh_pv.running;
                ShSettingsSave();
            }
        }
        f32 zoom_w = sh_pv.mode == SH_PV_GAME ? ShDp(116) : 0;
        f32 mw = fminf(ShDp(200), avail - zoom_w);
        if (mw < ShDp(110)) zoom_w = 0, mw = fminf(ShDp(200), avail);
        u32 mode_icon = sh_pv.mode == SH_PV_GAME ? SHI_CAMERA : sh_pv.mode == SH_PV_STAGE ? SHI_WALK : SHI_MONITOR;
        if (label[0] && mw >= ShButtonIconWidth(label) + ShDp(8) &&
            ShButtonIcon(ShId("pv.mode", 0), (ShRect){r.x, top, fminf(mw, ShButtonIconWidth(label) + ShDp(10)), ShDp(28)},
                         mode_icon, label, SH_BUTTON_NORMAL, false))
            ShPvModeButton();
        if (label[0] && mw >= ShButtonIconWidth(label) + ShDp(8)) mw = fminf(mw, ShButtonIconWidth(label) + ShDp(10));
        if (zoom_w > 0) { // kamera olcegi: - yuzde +
            f32 b = ShDp(26), x0 = r.x + mw + ShDp(8);
            if (ShIconButtonText(ShId("pv.zout", 0), (ShRect){x0, top + ShDp(1), b, b}, "-")) ShPvZoom(0.8f);
            char z[16];
            sprintf_s(z, sizeof(z), "%%%d", (int)(mag_camera_scale * 100.0f + 0.5f));
            ShTextIn(SH_FONT_BODY, (ShRect){x0 + b, top, ShDp(48), ShDp(28)}, 12, t->dim, z, SH_ALIGN_CENTER);
            if (ShIconButtonText(ShId("pv.zin", 0), (ShRect){x0 + b + ShDp(48), top + ShDp(1), b, b}, "+")) ShPvZoom(1.25f);
        }
        top += ShDp(34);
    }
    ShRect area = {r.x, top, r.w, r.y + r.h - top};
    ShFillRound(area, 4, 0x0E0E0E);
    sh_pv_fast.valid = false;
    if (sh_pv.mode == SH_PV_GAME && sh_pv.running && sh_pv.free_camera && ShHover(sh_pv_seen) &&
        shu.in.wheel) { // serbest kamerada teker kameranin
        ShPvZoom(shu.in.wheel > 0 ? 1.25f : 0.8f);
        shu.in.wheel = 0;
    }
    if (sh_pv.running || sh_pv.frame.memory) ShPvViewInput(area); // cizimden once: yakinlastirma ayni karede gorunur
    if (sh_pv.running || sh_pv.frame.memory) {
        sh_pv_screen = ShPvBlit(area);
        f32 ox0 = fmaxf(sh_pv_screen.x, area.x), oy0 = fmaxf(sh_pv_screen.y, area.y);
        ShRect seen = {ox0, oy0, fminf(sh_pv_screen.x + sh_pv_screen.w, area.x + area.w) - ox0,
                       fminf(sh_pv_screen.y + sh_pv_screen.h, area.y + area.h) - oy0};
        sh_pv_seen = seen;
        ShPvFastSnapshot(area);
        if (sh_pv.focus && !sh_pv_fullscreen) ShOutline(seen, t->accent);
        if (ShZoomed(&sh_pv_view)) { // dugme karenin ustunde: hizli yol onu silmesin
            ShZoomBadge(&sh_pv_view, area, "pv.zoomfit");
            sh_pv_fast.valid = false;
        }
        if (sh_pv.metrics) ShPvMetrics(seen);
    } else
        sh_pv_screen = sh_pv_seen = area;
    if (sh_pv_edit && (sh_pv.mode == SH_PV_GAME || sh_pv.mode == SH_PV_SCREEN) && sh_pv.running) sh_pv_edit();
    ShPvFreeCamera();
    if (sh_pv.mode == SH_PV_SOUND && sh_pv.running) ShPvSoundList(sh_pv_screen);
    if (shu.in.pressed) sh_pv.focus = sh_pv.running && ShHover(sh_pv_seen);
    if (!sh_pv_fullscreen) ShPvMouseTrack(sh_pv_screen, sh_pv_seen); // tam ekranda fareyi o pencere yazar
    if (!sh_pv.running && area.h > ShDp(60)) {
        ShRect text = ShInset(area, 16);
        const char* why = !ed_manifest_path[0] || !ed.project.count ? "Proje açılınca oyunun kendisi burada canlı çalışır."
                          : sh_pv.failed ? "Önizleme durdu. Hata düzelince kendiliğinden yeniden başlar."
                                         : "Önizleme açılıyor…";
        ShTextWrap(SH_FONT_BODY, text, 13, t->dim, why, ShLinesFor(text.h, 13));
    }
}
