// UI/UX rolu ekrani (Asama 25.9). Solda ekranlar (HUD isaretli), yeni ekran, hazir ekranlar, hazir HUD; ortada tuval:
// ekran secilen cozunurlukte motorun kendi cizimiyle; ogeye tikla sec, surukle tasi, sag alt tutamac boyutla (birakinca
// yazilir), Delete sil, Ctrl+D cogalt, oklar 4 px (Shift 16). Sagda ozellikler: oge secili degilse ekranin kendisi (tasarim
// olcusu, modal, P ile kapanir, HUD, tema, yazi tipi, oge ve HUD ogesi ekle, tasma); secili ogenin her alani (ad, kutu,
// ankraj, hiza, metin, boyut, eylem, bag, gorsel, kaynak, satir, en cok, renk, ebeveyn, gorunmez, odak sirasi), hizala,
// cogalt, sil. Onizleme ekrani oyunun icinde acar. Model: editor_ui_edit.c.
static const int ui_sizes[][2] = {{1280, 720}, {1920, 1080}, {960, 540}, {640, 360}, {800, 600}};
static const char* ui_size_names[] = {"1280 × 720", "1920 × 1080", "960 × 540", "640 × 360", "800 × 600"};
enum { UI_LIST = SH_POPUP_ITEMS }; // secicilerin en cok ogesi (gorsel, font, deger ...)
static struct {
    int asset, sel, res, drag;
    f32 drag_x, drag_y, scale;
    int box[4]; // surukleme basindaki x y w h (tasarim birimi)
    int moved[4];
    ShRect canvas;
    f32 list_scroll, form_scroll, form_content;
    char new_name[40], status[240];
    GameOffscreenBuffer frame;
    bool gallery; // tum ekranlar (kucuk resimlerle); bir ekran acilinca kapanir
    int goto_asset, goto_item; // onizlemede sag tik: acilacak ekran ve oge (UiScreen uygular; -1 yok)
    bool game;        // oyunun arayuz ayarlari (ui_item_form.c UiGameView)
    int page;         // tuvalde gorunen sayfa (1..)
    char want_play[96]; // dinletilecek ses (kabuk)
    bool texts;       // motorun yazilari (ayar 'text KIMLIK metin')
    int slot, engine; // secili hazir yuva (projede yoksa sablonu gosterilir) ya da motorun cizdigi ekran; -1 yok
    f32 gallery_scroll, gallery_content, game_scroll;
    bool want_font; // dosyadan yazi tipi (kabuk dosya secer: SH_REQ_IMPORT_FONT)
    bool font_game; // secilen dosya acik ekrana degil oyunun geneline
    ShZoom zoom; // tuvalin yakinlastirmasi (tekerlek, orta tus); ekran, yuva ya da cozunurluk degisince sigar
    int zoom_key;
} uiv = {.asset = -1, .sel = -1, .gallery = true, .slot = -1, .engine = -1, .goto_asset = -1, .goto_item = -1, .page = 1};
// ui_item_form.c (Eksikler 9)
static bool UiChoiceForm(AnRows* L, const MagScreenItem* it);
static bool UiGaugeForm(AnRows* L, const MagScreenItem* it);
static bool UiListLook(AnRows* L, const MagScreenItem* it);
static bool UiAskForm(AnRows* L, const MagScreenItem* it);
static bool UiButtonPictures(AnRows* L, const MagScreenItem* it);
static bool UiSeenForm(AnRows* L, const MagScreenDef* d, const MagScreenItem* it);
static bool UiRollForm(AnRows* L, const MagScreenItem* it);
static bool UiMapFloors(AnRows* L, const MagScreenItem* it);
static bool UiScreenMore(AnRows* L, const MagScreenDef* d);
static void UiPageBar(ShRect r);
static int UiAddItem(int kind, int parent);
// ui_tree.c (28.4)
static void UiPickSync(void);
static void UiPickSet(const int* list, int n);
static const MagScreenDef* UiShown(void);
static void UiCanvasInput(ShRect r, f32 s, bool hover);
static void UiCanvasMarks(ShRect r);
static void UiKeys(void);
static void UiMenuOpen(int hit, f32 x, f32 y);
static void UiMenuPicked(void);
static int UiHitAt(f32 px, f32 py);
static int UiWhole(int hit, bool deeper);
static bool UiPicked(int i);
static void UiTree(ShRect r);
static bool UiManyForm(AnRows* L);
static bool UiUseForm(AnRows* L, const MagScreenDef* d);
static void UiComponentForm(AnRows* L);
static bool UiNavForm(AnRows* L, const MagScreenDef* d);
static int UiListTab(ShRect r);
static int UiSelected(void);
static void UiGameView(ShRect r, int* selected);
static void UiBindName(const char* b, char* out, size_t cap);
static void UiActionName(const char* a, char* out, size_t cap);
static int UiNicePick(AnRows* L, const char* id, const char* label, const char* now, const char* const* values, int n,
                      void (*name)(const char*, char*, size_t));
static const char* const ui_kind_labels[SC_KINDS] = {"Panel",     "Metin", "Görsel",    "Düğme",  "Aç/kapa",  "Kaydırıcı",
                                                     "Liste",     "Gösterge", "Harita", "Seçim", "Akan yazı"};
// Oyunun ekran yuvalari: hazir sablon adi, ayar anahtari (oyunda nerede acilir; NULL: baska ekrandan acilir).
static const struct {
    const char *label, *ready, *setting, *what;
} ui_slots[] = {
    {"Ana menü", "main_menu", "menu", "Oyun açılınca görünür (ayar: menu)."},
    {"Duraklatma", "pause", "pause", "Oyunda P ile açılır (ayar: pause)."},
    {"Ayarlar", "settings", NULL, "Ses, yazı hızı, arayüz ölçeği, dil. Menülerden açılır."},
    {"Kaydet / Yükle", "saves", NULL, "Kayıt yuvaları. Duraklatmadan açılır."},
    {"Envanter", "inventory", NULL, "Eşya listesi ve birleştirme. Duraklatmadan açılır."},
    {"Eşya inceleme", "item", NULL, "Seçili eşyanın resmi, adı, açıklaması. Envanterden açılır."},
    {"Görevler", "quests", NULL, "Görev günlüğü. Duraklatmadan açılır."},
    {"Defter", "journal", NULL, "Karakterin notları (JournalAdd). Görevlerden açılır; ekle ve bir düğmeyle bağla."},
    {"Harita", "map", "map", "Oyunda M ile açılır; gezilen odalar (ayar: map)."},
    {"HUD", "hud", "hud", "Oyun sırasında hep görünür, girdi almaz (ayar: hud)."},
    {"Ölüm ekranı", "death", "death", "Oyuncu ölünce açılır (ayar: death)."},
    {"Tuşlar", "keys", NULL, "Oyuncu tuşlarını değiştirir. Ayarlardan açılır."},
    {"Izgara çanta", "bag", NULL, "Sekmeli, resimli çanta. Ekle; ekranın ayarlarında açan tuşunu seç (örnek: I)."},
    {"Başarımlar", "awards", NULL, "Kazanılan ve kilitli başarımlar. Başarımları Seviye rolünde, Veritabanı, Başarımlar sekmesinde yazarsın."},
    {"Jenerik", "credits", NULL, "Akan yazı. Oyun bitince olay sayfasından ya da bir düğmeyle aç."},
};
enum { UI_SLOTS = sizeof(ui_slots) / sizeof(ui_slots[0]) };
// Motorun kendi cizdigi ekranlar: UI dosyasi degil; nerede degistigi ve hangi rolde.
static const struct {
    const char *label, *where;
    int role, window; // window: MAG_WIN_* (ayar window_<ad>; can/silah paneli ayrica combat_hud false ile gizlenir)
} ui_engine[] = {
    {"Konuşma kutusu", "Diyalog (Talk) sırasında: konuşan, metin, seçenekler. Metni Senarist yazar.", 2, MAG_WIN_TALK},
    {"Kısa konuşma (Say)", "Kodda Say / SayAs ile açılan tek satırlık konuşma kutusu.", 5, MAG_WIN_SAY},
    {"Oda başlığı ve durum", "Odaya girince başlık; kodda UITitle / MagUIStatus. Büyük portrede gizlenir.", 0, MAG_WIN_TITLE},
    {"İpucu satırı", "Ekranın altındaki kısa yardım. Kodda UIHint(\"...\").", 5, MAG_WIN_HINT},
    {"İncele yazısı", "Oyuncu incelenebilir bir şeyin yanındayken görünen \"E: incele\" yazısı.", 0, MAG_WIN_INSPECT},
    {"Can ve silah göstergesi", "Sağ üstte can, dayanıklılık, silah (dövüşlü oyunlarda). Yazıları: Motorun yazıları (HUD_, WEAPON_).", 0, MAG_WIN_COMBAT},
    {"Belge okuyucu", "Eşyanın page kaydı ya da oda kaydı read ile açılır; sayfa sayfa okunur.", 2, MAG_WIN_READER},
    {"Envanter (motorun)", "Oyunun kendi Envanter ekranı yoksa çanta bu pencerede açılır.", 0, MAG_WIN_INVENTORY},
    {"Mini oyunlar", "Kilit açma, belge karşılaştırma ve parça hizalama. Seviye'de nesnenin mini kaydıyla açılır.", 0, MAG_WIN_MINI},
    {"Saklanma yazısı", "Oyuncu saklanma yerindeyken ekranın altında çıkar (oda kaydı hide).", 0, MAG_WIN_HIDDEN},
    {"Kaçış yazısı", "Kovalama sürerken ekranın üstünde çıkar (oda kaydı chase).", 0, MAG_WIN_CHASE},
    {"Konuşma balonu", "Yanından geçerken karakterin başının üstünde çıkan kısa laf (oda kaydı bark).", 0, MAG_WIN_BARK},
    {"Boss ve yenilgi yazısı", "Can ve silah panelinin altında: boss'un aşaması, can bitince yenilgi.", 0, MAG_WIN_BOSS},
    {"İnceleme kutusu", "Bir şeye bakınca çıkan konuşansız yazı (olay sayfası: Yazıyla incele; kodda Inspect, LookAt).", 0, MAG_WIN_NOTE},
    {"Tuş istemi", "Oyuncuya tuşu öğreten kısa yazı; tuşa basınca kapanır (olay sayfası: Tuş istemi göster; kodda Tip).", 0, MAG_WIN_TIP},
    {"Onay kutusu", "Bir düğmenin \"Önce sor\" yazısı doluysa basınca çıkan soru.", 4, MAG_WIN_CONFIRM},
    {"Kayıt bildirimi", "Oyun kaydedilirken, kaydedilince ve bir kayıt açılamayınca sol altta kısa süre çıkar.", 4, MAG_WIN_SAVE},
    {"Konuşma geçmişi", "Oyuncu konuşurken TAB'a basınca (ya da bir düğmenin \"Konuşma geçmişini aç\" işiyle) açılır: söylenen son 64 satır.", 2, MAG_WIN_HISTORY},
    {"Ses altyazısı", "Oyuncu seçenekten açınca çalan sesin yazısı sağda çıkar. Yazılar Ses rolünde, her sesin Altyazı bölümünde.", 3, MAG_WIN_SOUND},
    {"Başarım bildirimi", "Başarım kazanılınca ekranın üstünde kısa süre çıkar. Başarımlar Seviye rolünde: Veritabanı, Başarımlar.", 0, MAG_WIN_AWARD},
    {"Ara sahne yazısı", "Ara sahnede alt yazı, seçim ve \"geçmek için\" yazısı. Metinleri Sinematik rolünde yazılır.", 7, MAG_WIN_CAPTION},
};
enum { UI_ENGINE = sizeof(ui_engine) / sizeof(ui_engine[0]) };
static const char* const ui_role_names[] = {"Seviye Tasarımcısı", "Animatör", "Senarist", "Ses", "UI/UX", "Yazılımcı", "Test", "Sinematik"}; // SH_ROLE_*
static int ui_goto_role = -1; // motorun cizdigi ekranin rolune git (shell.c; sira SH_ROLE_*: 0 seviye 2 senarist 5 yazilimci 7 sinematik)
// Yuvalarin durumu (ed_revision ile onbellek): bagli ekran (ayar) ve projedeki ekran (ayar ya da hazir ad).
static struct {
    unsigned revision;
    int project_count;
    int bound[UI_SLOTS], asset[UI_SLOTS];
} ui_slot_cache = {0xFFFFFFFFu};
static void UiSlotsRefresh(void) {
    if (ui_slot_cache.revision == ed_revision && ui_slot_cache.project_count == ed.project.count) return;
    ui_slot_cache.revision = ed_revision, ui_slot_cache.project_count = ed.project.count;
    for (int s = 0; s < UI_SLOTS; ++s) {
        char value[96], ref[80];
        int bound = -1;
        if (ui_slots[s].setting && EdSettingValue(ui_slots[s].setting, value, sizeof(value)) && value[0] == '@') {
            bound = EdFindAsset(value);
            if (bound >= 0 && ed.project.entries[bound].type != MAG_CONTENT_UI) bound = -1;
        }
        snprintf(ref, sizeof(ref), "@ui.%s", ui_slots[s].ready);
        ui_slot_cache.bound[s] = bound;
        ui_slot_cache.asset[s] = bound >= 0 ? bound : EdFindAsset(ref);
    }
}
// Yuvanin projedeki ekrani: ayar baglanmissa o, yoksa hazir adla kayitli ekran; yoksa -1.
static int UiSlotAsset(int s) {
    UiSlotsRefresh();
    return ui_slot_cache.asset[s];
}
// Ekran bir yuvaya ayarla bagli mi (oyunda orada acilir): yuva sirasi ya da -1.
static int UiAssetSlot(int asset) {
    UiSlotsRefresh();
    for (int s = 0; s < UI_SLOTS; ++s)
        if (asset >= 0 && ui_slot_cache.bound[s] == asset) return s;
    return -1;
}
// Ekranin tanimi: projedeki dosyadan ya da (asset < 0) yuvanin hazir sablonundan.
static bool UiDefOf(int asset, int slot, MagScreenDef* d) {
    static char text[EX_BYTES];
    wchar_t path[1024];
    if (asset >= 0)
        return MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdRead(path, text, sizeof(text)) &&
               EdScreenParseText(text, d, ed.project.entries[asset].id);
    return slot >= 0 && EdReadyScreenText(ui_slots[slot].ready, text, sizeof(text)) && EdScreenParseText(text, d, ui_slots[slot].ready);
}
// Projenin motor yazilari (ayar text) cizim suresince gecerli; yazilmakta olan alan kaydedilmeden once de gorunur.
static void UiTextsIn(void);
static void UiTextsOut(void);
static int ui_render_focus = -1; // tuval: odakli cizilen oge (secili halinin renkleri)
static bool ui_show_focus, ui_show_empty; // oge panelindeki "tuvalde goster" dugmeleri
// Tanimi tampona motorun kendi cizimiyle (w x h cozunurlukte); listeler ve yer tutucular ornek degerlerle dolu.
static void UiRender(GameOffscreenBuffer* b, const MagScreenDef* d, int w, int h) {
    if (!AnBuffer(b, w, h)) return;
    u32* px = (u32*)b->memory;
    for (int i = 0; i < w * h; ++i) px[i] = 0x1B2128;
    GameOffscreenBuffer* old = mag_buffer;
    mag_project = ed.project;
    mag_buffer = b;
    MagImageTarget(b);
    const int keep_hits = mag_ui_hit_count; // tuvalin kutulari onizlemenin listesine karismaz
    UiTextsIn();
    mag_screen_sample = true;
    MagScreenDrawDef(d, (f32)w, (f32)h, ui_render_focus, MAG_SCREEN_SAMPLE);
    mag_screen_sample = false;
    UiTextsOut();
    mag_ui_hit_count = keep_hits;
    mag_buffer = old;
    MagImageTarget(old);
}
// Tamponu hedef dikdortgene (en yakin komsu, oran korunur).
static void UiBlit(const GameOffscreenBuffer* b, ShRect r) {
    GameOffscreenBuffer* dst = shu.target;
    if (!b->memory || r.w < 2 || r.h < 2) return;
    int x0 = (int)r.x, y0 = (int)r.y, w = (int)r.w, h = (int)r.h;
    for (int y = 0; y < h; ++y) {
        int ty = y0 + y, sy = (int)((f32)y * (f32)b->height / (f32)h);
        if (ty < 0 || ty >= dst->height || sy >= b->height) continue;
        u32* to = (u32*)dst->memory + (size_t)ty * (size_t)(dst->pitch / 4);
        const u32* from = (const u32*)b->memory + (size_t)sy * (size_t)b->width;
        for (int x = 0; x < w; ++x) {
            int tx = x0 + x, sx = (int)((f32)x * (f32)b->width / (f32)w);
            if (tx >= 0 && tx < dst->width && sx < b->width) to[tx] = from[sx];
        }
    }
}
// Kucuk resim onbellegi: anahtar (varlik ya da -2 - yuva) + ed_revision. Tasarim 640x360'ta cizilir, karta kucultulur.
static struct {
    int key;
    unsigned revision;
    bool ok;
    GameOffscreenBuffer px;
} ui_thumbs[48];
static void UiThumb(ShRect r, int asset, int slot) {
    int key = asset >= 0 ? asset : -2 - slot, at = -1, free_at = -1;
    for (int i = 0; i < 48; ++i) {
        if (ui_thumbs[i].px.memory && ui_thumbs[i].key == key) at = i;
        if (!ui_thumbs[i].px.memory && free_at < 0) free_at = i;
    }
    if (at < 0) at = free_at >= 0 ? free_at : (key & 0x7FFFFFFF) % 48;
    if (!ui_thumbs[at].px.memory || ui_thumbs[at].key != key || ui_thumbs[at].revision != ed_revision) {
        static MagScreenDef d;
        ui_thumbs[at].key = key, ui_thumbs[at].revision = ed_revision;
        ui_thumbs[at].ok = UiDefOf(asset, slot, &d);
        if (ui_thumbs[at].ok) UiRender(&ui_thumbs[at].px, &d, 640, 360);
        else AnBuffer(&ui_thumbs[at].px, 4, 4);
    }
    ShFillRound(r, 4, 0x101418);
    f32 k = fminf(r.w / 640.0f, r.h / 360.0f);
    ShRect in = {r.x + (r.w - 640.0f * k) * 0.5f, r.y + (r.h - 360.0f * k) * 0.5f, 640.0f * k, 360.0f * k};
    if (ui_thumbs[at].ok) UiBlit(&ui_thumbs[at].px, in);
    else ShPvLine(ShInset(r, 8), 12, 0xE06C75, "Okunamadı");
}
// Yuva ac: projede varsa ekran duzenlenir, yoksa hazir sablon gosterilir (Projeye ekle).
static void UiOpenSlot(int s, int* selected) {
    int a = UiSlotAsset(s);
    uiv.gallery = false, uiv.engine = -1, uiv.sel = -1, uiv.page = 1;
    if (a >= 0) uiv.asset = a, uiv.slot = -1, *selected = a;
    else uiv.asset = -1, uiv.slot = s;
}
static void UiOpenAsset(int a, int* selected) {
    if (uiv.asset != a) uiv.status[0] = 0; // onceki ekranin yazisi
    uiv.gallery = false, uiv.engine = -1, uiv.slot = -1, uiv.sel = -1, uiv.asset = a, uiv.page = 1, *selected = a;
}
// Tum ekranlar: oyunun yuvalari, projenin diger ekranlari, motorun cizdikleri; kartlar kucuk resimli, tikla ac.
static void UiGallery(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 10);
    if (ShHover(area) && shu.in.wheel) uiv.gallery_scroll -= shu.in.wheel * ShDp(80);
    if (uiv.gallery_scroll > uiv.gallery_content - area.h) uiv.gallery_scroll = uiv.gallery_content - area.h;
    if (uiv.gallery_scroll < 0) uiv.gallery_scroll = 0;
    f32 card_w = ShDp(220), gap = ShDp(10);
    int cols = (int)((area.w + gap) / (card_w + gap));
    if (cols < 1) cols = 1;
    card_w = (area.w - gap * (f32)(cols - 1)) / (f32)cols;
    f32 thumb_h = card_w * 9.0f / 16.0f, card_h = thumb_h + ShDp(46), y = area.y - uiv.gallery_scroll;
    bool shown_any = false;
    for (int pass = 0; pass < 4; ++pass) {
        const int section = pass == 3 ? 2 : pass == 2 ? 1 : pass; // 2: bilesenler (ekranlar gibi kart)
        int ids[96], n = 0;
        if (section == 0)
            for (int s = 0; s < UI_SLOTS; ++s) ids[n++] = s;
        else if (section == 1) {
            for (int a = 0; a < ed.project.count && n < 96; ++a) {
                if (ed.project.entries[a].type != MAG_CONTENT_UI || EdUiIsComponent(a) != (pass == 2)) continue;
                bool slot = false;
                for (int s = 0; s < UI_SLOTS && !slot; ++s) slot = UiSlotAsset(s) == a;
                if (!slot) ids[n++] = a;
            }
            if (!n) continue;
        } else
            for (int e = 0; e < UI_ENGINE; ++e) ids[n++] = e;
        static const char* heads[3] = {"Oyunun ekranları", "Projenin diğer ekranları", "Motorun kendi çizdikleri"};
        if (y + ShDp(24) > area.y && y < area.y + area.h) ShFieldHeader((ShRect){area.x, y, area.w, ShDp(22)}, pass == 2 ? "Bileşenler" : heads[section]);
        y += ShDp(28);
        f32 ch = section == 2 ? ShDp(74) : card_h;
        for (int i = 0; i < n; ++i) {
            ShRect c = {area.x + (f32)(i % cols) * (card_w + gap), y + (f32)(i / cols) * (ch + gap), card_w, ch};
            if (c.y + c.h <= area.y || c.y >= area.y + area.h) continue;
            if (c.y < area.y || c.y + c.h > area.y + area.h) continue; // yarim kart cizilmez
            shown_any = true;
            uint64_t id = ShId(section == 0 ? "ui.gslot" : section == 1 ? "ui.gscreen" : "ui.gengine", ids[i]);
            bool hover = ShHover(c);
            ShFillRound(c, 6, hover ? t->hover : t->panel);
            ShFieldSeen(id, c);
            const char *name = "", *chip = "";
            u32 chip_color = t->dim;
            char label[96];
            if (section == 0) {
                int a = UiSlotAsset(ids[i]);
                UiThumb((ShRect){c.x + ShDp(6), c.y + ShDp(6), c.w - ShDp(12), thumb_h - ShDp(6)}, a, ids[i]);
                name = ui_slots[ids[i]].label;
                chip = a >= 0 ? (ui_slots[ids[i]].setting && UiAssetSlot(a) == ids[i] ? "Oyunda" : "Projede") : "Hazır şablon";
                chip_color = a >= 0 ? 0x6CC28A : t->dim;
            } else if (section == 1) {
                UiThumb((ShRect){c.x + ShDp(6), c.y + ShDp(6), c.w - ShDp(12), thumb_h - ShDp(6)}, ids[i], -1);
                ShFriendlyName(ed.project.entries[ids[i]].id, label, sizeof(label));
                name = label;
                chip = pass == 2 ? "Ekranlarda kullanılan parça" : "Kodla açılır: Screen(\"@ui...\")";
            } else {
                name = ui_engine[ids[i]].label;
                chip = "Motorun";
            }
            f32 ty = section == 2 ? c.y + ShDp(8) : c.y + thumb_h + ShDp(4);
            ShTextIn(SH_FONT_BOLD, (ShRect){c.x + ShDp(10), ty, c.w - ShDp(20), ShDp(20)}, 13, t->text, name, SH_ALIGN_LEFT);
            ShPvLine((ShRect){c.x + ShDp(10), ty + ShDp(20), c.w - ShDp(20), ShDp(18)}, 11, chip_color, chip);
            if (section == 2)
                ShPvLine((ShRect){c.x + ShDp(10), ty + ShDp(38), c.w - ShDp(20), ShDp(18)}, 11, t->dim, ui_engine[ids[i]].where);
            if (ShClick(id, c)) {
                if (section == 0) UiOpenSlot(ids[i], selected);
                else if (section == 1) UiOpenAsset(ids[i], selected);
                else uiv.gallery = false, uiv.engine = ids[i], uiv.slot = -1, uiv.asset = -1;
            }
        }
        y += (f32)((n + cols - 1) / cols) * (ch + gap) + ShDp(8);
    }
    (void)shown_any;
    uiv.gallery_content = y + uiv.gallery_scroll - area.y;
}
static void UiStatus(bool ok, const char* text) { strncpy_s(uiv.status, sizeof(uiv.status), ok ? text : EdExplained(ed.error), _TRUNCATE); }
static int UiScreens(int* out, int cap) {
    int n = 0;
    for (int a = 0; a < ed.project.count && n < cap; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_UI) out[n++] = a;
    return n;
}
// Ogenin tuvaldeki kutusu (tasarim -> cozunurluk -> tuval).
static ShRect UiItemRect(int i, const int* override_box) {
    const MagScreenDef* d = &ed_ui.def;
    static MagScreenDef tmp;
    const MagScreenDef* use = d;
    if (override_box) {
        tmp = *d;
        tmp.item[i].x = (f32)override_box[0], tmp.item[i].y = (f32)override_box[1], tmp.item[i].w = (f32)override_box[2], tmp.item[i].h = (f32)override_box[3];
        use = &tmp;
    }
    MagScreenRect view = MagScreenView(use, (f32)ui_sizes[uiv.res][0], (f32)ui_sizes[uiv.res][1]);
    MagScreenRect b = MagScreenBox(use, i, view);
    return (ShRect){uiv.canvas.x + b.x * uiv.scale, uiv.canvas.y + b.y * uiv.scale, b.w * uiv.scale, b.h * uiv.scale};
}
static f32 UiDesignScale(void) { // bir tasarim birimi kac tuval pikseli
    MagScreenRect view = MagScreenView(&ed_ui.def, (f32)ui_sizes[uiv.res][0], (f32)ui_sizes[uiv.res][1]);
    return view.s * uiv.scale;
}
// Tuvalin yakinlastirmasi: gosterilen ekran ya da cozunurluk degisince sigdirilmis gorunume doner.
static ShRect UiZoomView(ShRect r, int rw, int rh, f32* s) {
    int key = ((uiv.asset + 2) * 64 + (uiv.slot + 2)) * 64 + (uiv.engine + 2) + uiv.res * 1000003;
    if (uiv.zoom_key != key) uiv.zoom_key = key, ShZoomReset(&uiv.zoom);
    return ShZoomView(&uiv.zoom, r, (f32)rw, (f32)rh, 8, s);
}
static void UiCanvasBody(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, 0x101418);
    int rw = ui_sizes[uiv.res][0], rh = ui_sizes[uiv.res][1];
    f32 s;
    uiv.canvas = UiZoomView(r, rw, rh, &s);
    uiv.scale = s;
    if (!ed_ui.ok) {
        ShBroken(r, uiv.asset, ed_ui.def.error);
        return;
    }
    // Motorun cizimi kendi tamponunda (cozunurlukte), tuvale en yakin komsuyla; yalniz tuval alaninin ici.
    if (uiv.sel >= 0 && uiv.sel < ed_ui.def.count) {
        const MagScreenItem* shown = &ed_ui.def.item[uiv.sel];
        if (ui_show_focus && MagScreenFocusable(shown)) ui_render_focus = uiv.sel;
        if (shown->kind == SC_LIST && (ui_show_empty || shu.focus == ShId("ui.empty", 0))) mag_screen_empty = uiv.sel;
    }
    if (uiv.drag && !shu.in.down && !ShHover(r) && !shu.in.released) uiv.drag = 0; // birakma baska yerde kacti
    if (uiv.page < 1 || uiv.page > 20) uiv.page = 1;
    if (uiv.sel >= 0 && uiv.sel < ed_ui.def.count && ed_ui.def.item[uiv.sel].page) uiv.page = ed_ui.def.item[uiv.sel].page; // secili ogenin sayfasi
    mag_screen_sample_page = uiv.page;
    const ShInput* in = &shu.in;
    if (uiv.sel >= ed_ui.def.count) uiv.sel = -1;
    const bool hover = ShHover(uiv.canvas) && ShHover(r) && !ShZoomOnBadge(&uiv.zoom, r) && !(ed_ui.def.pages && in->my < r.y + ShDp(32) && in->mx < r.x + ShDp(420));
    const int shown_focus = ui_render_focus, shown_empty = mag_screen_empty;
    UiCanvasInput(r, s, hover);
    ui_render_focus = shown_focus, mag_screen_empty = shown_empty;
    UiRender(&uiv.frame, UiShown(), rw, rh);
    ui_render_focus = mag_screen_empty = -1;
    ShBlitClip(&uiv.frame, uiv.canvas, r);
    ShOutlineClip(uiv.canvas, r, t->border);
    ShFieldSeen(ShId("ui.canvas", 0), ShClipRect(uiv.canvas, r));
    UiCanvasMarks(r);
    ShZoomBadge(&uiv.zoom, r, "ui.zoomfit");
    UiPageBar(r);
    // Sag tik: oge, birden cok oge ya da bos yer (27.5c; 28.4: grup, bilesen, sira).
    if (ShHover(uiv.canvas) && hover && in->rpressed && !uiv.drag) {
        const f32 px = (in->mx - uiv.canvas.x) / s, py = (in->my - uiv.canvas.y) / s;
        const MagScreenRect view = MagScreenView(&ed_ui.def, (f32)rw, (f32)rh);
        const int hit = UiHitAt(px, py);
        UiMenuOpen(hit < 0 ? -1 : UiPicked(hit) ? hit : UiWhole(hit, false), (px - view.x) / view.s, (py - view.y) / view.s);
    }
    UiMenuPicked();
    UiKeys();
}
static void UiCanvas(ShRect r) {
    // Sayfa seridi tuvalin ustunde: basis oradaysa tuval girdisi almaz.
    UiCanvasBody(r);
    mag_screen_sample_page = 1;
}
// Listenin sag tik menusu (kullanici istegi): yuva (sablon ya da projedeki ekran), diger ekran, motorun cizdigi ekran.
enum { UL_SLOT, UL_SCREEN, UL_ENGINE, UL_COMPONENT };
enum { ULA_OPEN, ULA_ADD, ULA_ADD_USE, ULA_USE, ULA_UNUSE, ULA_HUD, ULA_UNHUD, ULA_RENAME, ULA_DUP, ULA_DELETE, ULA_SHOW, ULA_HIDE, ULA_RESET, ULA_GOTO, ULA_SEP, ULA_PLACE };
static struct {
    int kind, index, act[12], count;
} ulm;
static void UiWindowLookOf(int id, MagWindowLook* l);
static bool UiCombatOff(void) { // eski ayar combat_hud false da paneli gizler
    char v[16];
    return EdSettingValue("combat_hud", v, sizeof(v)) && !strcmp(v, "false");
}
static bool UiWindowWrite(int id, const MagWindowLook* l);
static bool UiCanHide(int id) { // acikken dunyayi durduran pencereler gizlenmez (oyun kilitlenmis gorunurdu)
    return id != MAG_WIN_TALK && id != MAG_WIN_INVENTORY && id != MAG_WIN_MINI && id != MAG_WIN_CONFIRM;
}
static void UiListMenu(int kind, int index) {
    static const char* labels[] = {"Aç", "Projeye ekle", "Projeye ekle ve oyunda kullan", "Oyunda kullan", "Oyunda kullanma",
                                   "HUD yap (oyun sırasında hep görünür)", "HUD olmaktan çıkar", "Yeniden adlandır\tF2", "Çoğalt\tCtrl+D",
                                   "Sil\tDelete", "Oyunda göster", "Oyunda gizle", "Görünüşü varsayılana döndür", "Rolüne git", "-", "Açık ekrana ekle"};
    static const char* items[12];
    ulm.kind = kind, ulm.index = index, ulm.count = 0;
#define UL_ADD(a_) (ulm.act[ulm.count++] = (a_))
    if (kind == UL_SLOT) {
        int a = UiSlotAsset(index);
        if (a < 0) {
            UL_ADD(ULA_OPEN);
            UL_ADD(ui_slots[index].setting ? ULA_ADD_USE : ULA_ADD);
        } else {
            UL_ADD(ULA_OPEN);
            if (ui_slots[index].setting) UL_ADD(UiAssetSlot(a) == index ? ULA_UNUSE : ULA_USE);
            UL_ADD(ULA_SEP), UL_ADD(ULA_RENAME), UL_ADD(ULA_DUP), UL_ADD(ULA_SEP), UL_ADD(ULA_DELETE);
        }
    } else if (kind == UL_SCREEN) {
        UL_ADD(ULA_OPEN);
        UL_ADD(EdUiIsHud(index) ? ULA_UNHUD : ULA_HUD);
        UL_ADD(ULA_SEP), UL_ADD(ULA_RENAME), UL_ADD(ULA_DUP), UL_ADD(ULA_SEP), UL_ADD(ULA_DELETE);
    } else if (kind == UL_COMPONENT) {
        UL_ADD(ULA_OPEN);
        if (!uiv.gallery && uiv.asset >= 0 && uiv.asset != index && ed_ui.ok && !ed_ui.def.component) UL_ADD(ULA_PLACE);
        UL_ADD(ULA_SEP), UL_ADD(ULA_RENAME), UL_ADD(ULA_DUP), UL_ADD(ULA_SEP), UL_ADD(ULA_DELETE);
    } else {
        int id = ui_engine[index].window;
        MagWindowLook look;
        UiWindowLookOf(id, &look);
        bool shown = !look.hide && !(id == MAG_WIN_COMBAT && UiCombatOff());
        UL_ADD(ULA_OPEN);
        if (UiCanHide(id)) UL_ADD(shown ? ULA_HIDE : ULA_SHOW);
        if (id >= 0) UL_ADD(ULA_RESET);
        if (ui_engine[index].role != 4) UL_ADD(ULA_SEP), UL_ADD(ULA_GOTO);
    }
#undef UL_ADD
    static char go[64];
    if (kind == UL_ENGINE) snprintf(go, sizeof(go), "%s rolüne git", ui_role_names[ui_engine[index].role]);
    for (int k = 0; k < ulm.count; ++k) items[k] = ulm.act[k] == ULA_GOTO ? go : labels[ulm.act[k]];
    ShFieldMenuOpen(ShId("ui.lmenu", 0), shu.in.mx, shu.in.my, items, ulm.count);
}
static void UiListMenuPicked(int* selected) {
    int picked = -1;
    if (!ShFieldMenuPicked(ShId("ui.lmenu", 0), &picked) || picked < 0 || picked >= ulm.count) return;
    int act = ulm.act[picked], i = ulm.index;
    int asset = ulm.kind == UL_SCREEN || ulm.kind == UL_COMPONENT ? i : ulm.kind == UL_SLOT ? UiSlotAsset(i) : -1;
    char key[48];
    switch (act) {
    case ULA_OPEN:
        if (ulm.kind == UL_SLOT) UiOpenSlot(i, selected);
        else if (ulm.kind == UL_SCREEN || ulm.kind == UL_COMPONENT) UiOpenAsset(i, selected);
        else uiv.gallery = false, uiv.engine = i, uiv.slot = -1, uiv.asset = -1;
        break;
    case ULA_ADD:
    case ULA_ADD_USE: {
        int a = EdReadyScreenAdd(ui_slots[i].ready, act == ULA_ADD_USE ? ui_slots[i].setting : NULL);
        if (a >= 0) UiOpenAsset(a, selected);
        UiStatus(a >= 0, act == ULA_ADD_USE ? "Ekran eklendi ve oyunda kullanılıyor." : "Ekran eklendi.");
    } break;
    case ULA_USE:
    case ULA_UNUSE:
        snprintf(key, sizeof(key), "@%s", asset >= 0 ? ed.project.entries[asset].id : "");
        UiStatus(EdSetSettingKey(ui_slots[i].setting, act == ULA_USE ? key : NULL),
                 act == ULA_USE ? "Oyunda bu ekran kullanılıyor." : "Oyunda artık kullanılmıyor (dosya duruyor).");
        break;
    case ULA_HUD: UiStatus(EdUiSetHud(asset), "HUD oldu: oyun sırasında hep görünür."); break;
    case ULA_UNHUD: UiStatus(EdSetSettingKey("hud", NULL), "Artık HUD değil."); break;
    case ULA_RENAME: ShAskRename(asset); break;
    case ULA_DUP: ShAskDuplicate(asset); break;
    case ULA_DELETE: ShAskDelete(asset); break;
    case ULA_SHOW:
    case ULA_HIDE:
    case ULA_RESET: {
        int id = ui_engine[i].window;
        if (id == MAG_WIN_COMBAT && act == ULA_SHOW && UiCombatOff() && !EdSetSettingKey("combat_hud", NULL)) {
            UiStatus(false, "");
            break;
        }
        if (act == ULA_RESET) {
            snprintf(key, sizeof(key), "window_%s", mag_window_names[id]);
            UiStatus(EdSetSettingKey(key, NULL), "Varsayılan görünüşe döndü.");
            break;
        }
        MagWindowLook look;
        UiWindowLookOf(id, &look);
        look.hide = act == ULA_HIDE;
        UiStatus(UiWindowWrite(id, &look), act == ULA_SHOW ? "Oyunda görünür." : "Oyunda gizli.");
    } break;
    case ULA_GOTO: ui_goto_role = ui_engine[i].role; break;
    case ULA_PLACE: {
        const int k = EdUiUse(asset, -1, 40, 40);
        if (k >= 0) UiPickSet(&k, 1);
        UiStatus(k >= 0, "Bileşen eklendi: tuvalde sürükle.");
    } break;
    default: break;
    }
}
// Silme penceresi bitince (kabuk): siralar kaydi, acik ekran baska bir dosyayi gostermesin.
static void UiAfterAsk(int result) {
    if (result == -1) uiv.asset = -1, uiv.sel = -1;
}
static void UiList(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect inner = ShInset(r, 6);
    static int screens[256];
    int n = UiScreens(screens, 256);
    if (UiListTab((ShRect){inner.x, inner.y, inner.w, ShDp(26)})) {
        UiTree((ShRect){inner.x, inner.y + ShDp(32), inner.w, inner.h - ShDp(32)});
        return;
    }
    inner.y += ShDp(32), inner.h -= ShDp(32);
    f32 rh = ShDp(26), y = inner.y, bottom = inner.y + inner.h - ShDp(150);
    if (ShHover((ShRect){inner.x, inner.y, inner.w, bottom - inner.y}) && shu.in.wheel) uiv.list_scroll -= shu.in.wheel * rh * 3;
    if (uiv.list_scroll < 0) uiv.list_scroll = 0;
    // Satir: secili vurgulu, sagda kucuk durum yazisi.
#define UI_ROW(key_, index_, label_, note_, on_, act_, menu_)                                                                                  \
    do {                                                                                                                         \
        ShRect row = {inner.x, y - uiv.list_scroll, inner.w, rh};                                                                \
        y += rh + ShDp(2);                                                                                                       \
        if (row.y < inner.y || row.y + row.h > bottom) break;                                                                    \
        ShFillRound(row, 4, (on_) ? StMix(t->accent, t->panel, 0.7f) : ShHover(row) ? t->hover : t->panel);                       \
        f32 nw = (note_)[0] ? fminf(ShTextWidth(SH_FONT_BODY, note_, 11) + ShDp(8), row.w * 0.45f) : 0;                            \
        ShPvLine((ShRect){row.x + ShDp(8), row.y, row.w - nw - ShDp(12), row.h}, 12, t->text, label_);                             \
        if ((note_)[0]) ShPvLine((ShRect){row.x + row.w - nw - ShDp(4), row.y, nw, row.h}, 11, t->dim, note_);                     \
        ShFieldSeen(ShId(key_, index_), row);                                                                                      \
        if (ShClick(ShId(key_, index_), row)) { uiv.texts = uiv.game = false; act_; }                                                                             \
        int menu_kind = (menu_);                                                                                                   \
        if (menu_kind >= 0 && ShHover(row) && shu.in.rpressed) { UiListMenu(menu_kind, menu_kind == UL_SCREEN || menu_kind == UL_COMPONENT ? screens[index_] : index_); shu.in.rpressed = false; } \
    } while (0)
#define UI_HEAD(title_)                                                                                                            \
    do {                                                                                                                         \
        ShRect h = {inner.x, y - uiv.list_scroll, inner.w, ShDp(22)};                                                            \
        y += ShDp(24);                                                                                                           \
        if (h.y >= inner.y && h.y + h.h <= bottom) ShFieldHeader(h, title_);                                                       \
    } while (0)
    UI_ROW("ui.all", 0, "Tüm ekranlar", "", uiv.gallery, uiv.gallery = true; uiv.slot = uiv.engine = -1; uiv.sel = -1, -1);
    UI_ROW("ui.texts", 0, "Motorun yazıları", "", !uiv.gallery && uiv.texts, uiv.gallery = false; uiv.texts = true; uiv.engine = uiv.slot = uiv.asset = -1; uiv.sel = -1, -1);
    UI_ROW("ui.game", 0, "Oyunun ayarları", "", !uiv.gallery && uiv.game, uiv.gallery = false; uiv.game = true; uiv.engine = uiv.slot = uiv.asset = -1; uiv.sel = -1, -1);
    UI_HEAD("Oyunun ekranları");
    for (int s = 0; s < UI_SLOTS; ++s) {
        int a = UiSlotAsset(s);
        bool on = !uiv.gallery && ((a >= 0 && a == uiv.asset) || (a < 0 && uiv.slot == s));
        UI_ROW("ui.slot", s, ui_slots[s].label, a < 0 ? "şablon" : UiAssetSlot(a) == s ? "oyunda" : "", on, UiOpenSlot(s, selected), UL_SLOT);
    }
    int others = 0;
    for (int i = 0; i < n; ++i) {
        bool slot = false;
        for (int s = 0; s < UI_SLOTS && !slot; ++s) slot = UiSlotAsset(s) == screens[i];
        if (slot || EdUiIsComponent(screens[i])) continue;
        if (!others++) UI_HEAD("Diğer ekranlar");
        char label[96];
        ShFriendlyName(ed.project.entries[screens[i]].id, label, sizeof(label));
        UI_ROW("ui.screen", i, label, EdUiIsHud(screens[i]) ? "HUD" : "", !uiv.gallery && screens[i] == uiv.asset, UiOpenAsset(screens[i], selected), UL_SCREEN);
    }
    int parts = 0;
    for (int i = 0; i < n; ++i) { // bilesenler: birden cok ekranda kullanilan parcalar
        if (!EdUiIsComponent(screens[i])) continue;
        if (!parts++) UI_HEAD("Bileşenler");
        char label[96];
        ShFriendlyName(ed.project.entries[screens[i]].id, label, sizeof(label));
        UI_ROW("ui.comp", i, label, "", !uiv.gallery && screens[i] == uiv.asset, UiOpenAsset(screens[i], selected), UL_COMPONENT);
    }
    UI_HEAD("Motorun çizdikleri");
    for (int e = 0; e < UI_ENGINE; ++e)
        UI_ROW("ui.engine", e, ui_engine[e].label, "", !uiv.gallery && uiv.engine == e, uiv.gallery = false; uiv.engine = e; uiv.slot = -1; uiv.asset = -1, UL_ENGINE);
#undef UI_ROW
#undef UI_HEAD
    UiListMenuPicked(selected);
    if (ShHover(r) && shu.focus == 0 && uiv.asset >= 0 && !uiv.gallery) { // liste ustunde: Delete, F2, Ctrl+D acik ekrana
        ShInput* kin = &shu.in;
        if (kin->del) ShAskDelete(uiv.asset);
        else if (kin->f2) ShAskRename(uiv.asset);
        else if (kin->duplicate) ShAskDuplicate(uiv.asset);
        kin->del = kin->f2 = kin->duplicate = false;
    }
    f32 max_scroll = fmaxf(0, y - bottom);
    if (uiv.list_scroll > max_scroll) uiv.list_scroll = max_scroll;
    // Alt: yeni ekran, hazirlar.
    f32 by = inner.y + inner.h - ShDp(146);
    ShFieldText(ShId("ui.newname", 0), (ShRect){inner.x, by, inner.w, ShDp(26)}, "", uiv.new_name, sizeof(uiv.new_name));
    const char* labels[3] = {"+ Yeni ekran", "Hazır ekranların hepsi", "Hazır HUD"};
    for (int k = 0; k < 3; ++k) {
        ShRect b = {inner.x, by + ShDp(30) + (f32)k * ShDp(30), inner.w, ShDp(28)};
        ShFieldSeen(ShId("ui.make", k), b);
        if (LoRowButton(ShId("ui.make", k), b, labels[k], false)) {
            int a = -1;
            if (k == 0) a = EdNewScreen(uiv.new_name[0] ? uiv.new_name : "ekran");
            else if (k == 1) a = EdReadyScreens() >= 0 ? EdFindAsset("@ui.main_menu") : -1;
            else a = EdUiReadyHud();
            if (a >= 0) UiOpenAsset(a, selected), uiv.new_name[0] = 0;
            UiStatus(a >= 0, k == 0 ? "Ekran eklendi." : k == 1 ? "Hazır ekranlar eklendi; oyun ana menüyle açılır, P duraklatır." : "HUD hazır: oyun sırasında görünür.");
        }
    }
}
// Bag ve eylem onerileri.
static int UiBinds(const char* items[], char refs[][72], int cap) {
    int n = 0;
    static const char* fixed[] = {"HEALTH", "TEXTSPEED", "UISCALE", "VOLUME.music", "VOLUME.effects", "VOLUME.ambience", "VOLUME.ui"};
    for (int i = 0; i < 7 && n < cap; ++i) items[n++] = fixed[i];
    if (n < cap) items[n++] = "STAMINA";
    static const char* const more[] = {"HEALTH.max",   "HEALTH.percent", "STAMINA.max", "STAMINA.percent", "BOSS.percent",      "BOSS.life",
                                       "BOSS.phase",   "SAVES",          "PLAYTIME",    "PAGE",        "OPTION.shake",    "OPTION.flash",      "OPTION.hud",
                                       "OPTION.tips",  "OPTION.fullscreen", "OPTION.integer", // Eksikler 9
                                       "OPTION.auto",  "OPTION.skip",       "OPTION.timer",   "OPTION.voice", "OPTION.run", "OPTION.rumble",
                                       "OPTION.captions", "OPTION.color", "OPTION.contrast", "OPTION.marks", "AWARDS", "AWARDS.max"}; // Eksikler 18, 19
    for (int i = 0; i < (int)(sizeof(more) / sizeof(*more)) && n < cap; ++i) items[n++] = more[i];
    for (int i = 0; i < ed.project.stat_count && n < cap; ++i) snprintf(refs[n], 72, "STAT.%s", ed.project.stats[i].name), items[n] = refs[n], ++n;
    for (int i = 0; i < ed.project.ability_count && n < cap; ++i) snprintf(refs[n], 72, "ABILITY.%s", ed.project.abilities[i].name), items[n] = refs[n], ++n;
    if (ed.project.region_count && n < cap) items[n++] = "REGION"; // Eksikler 16
    for (int i = 0; i < ed.project.region_count * 2 && n < cap; ++i) snprintf(refs[n], 72, "REGION.%s%s", ed.project.regions[i / 2].name, i % 2 ? ".percent" : ""), items[n] = refs[n], ++n;
    for (int i = 0; i < ed.project.flag_count && n < cap; ++i) snprintf(refs[n], 72, "GAME.%s", ed.project.flags[i]), items[n] = refs[n], ++n;
    for (int i = 0; i < ed.project.value_count && n < cap; ++i) snprintf(refs[n], 72, "GAME.%s", ed.project.values[i]), items[n] = refs[n], ++n;
    for (int a = 0; a < ed.project.count && n < cap; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_ITEM) snprintf(refs[n], 72, "ITEM.%s", ed.project.entries[a].id), items[n] = refs[n], ++n;
    for (int i = 0; i < MAG_COUNTS && n < cap; ++i) snprintf(refs[n], 72, "COUNT.%s", mag_count_names[i]), items[n] = refs[n], ++n;
    return n;
}
static int UiActions(const char* items[], char refs[][72], int cap) {
    int n = 0;
    static const char* fixed[] = {"close", "back", "restart", "quit", "save:1", "load:1", "read:selected", "combine:selected",
                                  "load:last", "save:selected", "load:selected", "page:1", "page:2", "page:3", "page:next", "page:prev",
                                  "floor:next", "floor:prev", "keys:reset", "history", "language:tr", "language:en"};
    for (int i = 0; i < (int)(sizeof(fixed) / sizeof(*fixed)) && n < cap; ++i) items[n++] = fixed[i];
    for (int a = 0; a < ed.project.count && n < cap; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_UI && !EdUiIsComponent(a)) snprintf(refs[n], 72, "open:@%s", ed.project.entries[a].id), items[n] = refs[n], ++n;
    static const char* events[200];
    int m = LiEvents(events, 200);
    for (int i = 1; i < m && n < cap; ++i) snprintf(refs[n], 72, "event:%s", events[i]), items[n] = refs[n], ++n;
    return n;
}
static bool UiColorRow(AnRows* L, const char* key, const char* label, u32* c) {
    ShRect r = AnNext(L);
    return AnFieldRow(L, r, ShId(key, 0)) && ShFieldColor(ShId(key, 0), r, label, c);
}
// Acik ekranin yazi tipi (asset -1: oyunun varsayilani). Turkce harflerden fontta olmayanlar durumda yazilir (yedekle cizilir).
static void UiFontApply(int asset) {
    char ref[80] = "";
    if (asset >= 0) snprintf(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    if (!EdUiTheme("font", ref)) {
        UiStatus(false, "");
        return;
    }
    if (asset < 0) {
        UiStatus(true, "Ekran oyunun yazı tipini kullanıyor.");
        return;
    }
    MagFontsReset();
    int font = MagFontFind(ref);
    static const char* tr[] = {"ç", "ğ", "ı", "İ", "ö", "ş", "ü", "Ç", "Ğ", "Ö", "Ş", "Ü"};
    char missing[64] = "";
    for (int k = 0; k < 12 && font > 0; ++k) {
        size_t used;
        u32 c = MagUTF8(tr[k], strlen(tr[k]), &used);
        if (!MagFontHas(font, c)) strcat_s(missing, sizeof(missing), tr[k]), strcat_s(missing, sizeof(missing), " ");
    }
    char text[200];
    if (font < 0) snprintf(text, sizeof(text), "Yazı tipi yazıldı, ama yüklenemedi: %s", Error()[0] ? Error() : "dosyayı denetle.");
    else if (missing[0]) snprintf(text, sizeof(text), "Yazı tipi yazıldı. Bu fontta olmayan harfler yedek fonttan çizilir: %s", missing);
    else snprintf(text, sizeof(text), "Yazı tipi yazıldı.");
    UiStatus(true, text);
}
// Yazi tipi secici: projedekiler, hazirlar (tek tikla projeye kopyalanir), dosyadan yukle. Secilirse true: *asset fontun
// sirasi (-1 "none" satiri); "Dosyadan yukle" uiv.want_font'u yakar ve false doner.
static bool UiFontPick(AnRows* L, const char* key, const char* label, const char* now, const char* none, int* asset) {
    static const char* items[UI_LIST];
    static char refs[UI_LIST][72], ready[ED_READY_FONTS][72];
    int picked = -1, n = LiContent(MAG_CONTENT_FONT, true, items, refs, UI_LIST - ED_READY_FONTS - 4);
    items[0] = none;
    const int first_ready = n + 1, file_item = n + 2 + ED_READY_FONTS;
    items[n] = "-";
    for (int k = 0; k < ED_READY_FONTS; ++k) {
        snprintf(ready[k], sizeof(ready[k]), "Hazır: %s", ed_ready_fonts[k].label);
        items[first_ready + k] = ready[k];
    }
    items[file_item - 1] = "-";
    items[file_item] = "Dosyadan yükle… (.ttf, .otf, .ttc, .png)";
    if (!AnPick(L, key, 0, label, now && now[0] ? now : none, items, file_item + 1, &picked) || picked < 0) return false;
    if (picked == file_item) {
        uiv.want_font = true;
        return false;
    }
    *asset = picked == 0 ? -1 : picked < n ? EdFindAsset(items[picked]) : -1;
    if (picked >= first_ready && picked < first_ready + ED_READY_FONTS && (*asset = EdReadyFontAdd(picked - first_ready)) < 0) {
        UiStatus(false, "");
        return false;
    }
    return picked < n || picked >= first_ready;
}
// Oyunun genel yazi tipi (ayar 'font'): konusma, canta, motor pencereleri ve kendi fontu olmayan ekranlar. -1: piksel yazi.
static void UiGameFontApply(int asset) {
    char ref[80] = "";
    if (asset >= 0) snprintf(ref, sizeof(ref), "@%s", ed.project.entries[asset].id);
    const bool ok = EdSetSettingKey("font", asset >= 0 ? ref : NULL);
    MagFontsReset();
    UiStatus(ok, asset >= 0 ? "Oyunun yazı tipi değişti: konuşma, çanta ve motor pencereleri bunu kullanır." : "Oyun motorun piksel yazısını kullanıyor.");
}
// Kabuk dosyayi secince (win32_shell.c): projeye al ve acik ekrana (ya da oyunun geneline) uygula.
static void UiFontImported(const wchar_t* path) {
    int a = EdImportFontFile(path, 24);
    const bool game = uiv.font_game;
    uiv.font_game = false;
    if (a < 0) UiStatus(false, "");
    else if (game) UiGameFontApply(a);
    else if (uiv.asset >= 0 && !uiv.gallery) UiFontApply(a);
    else UiStatus(true, "Yazı tipi projeye eklendi.");
}
// Yaziya eklenecek degerler: secicide gorunen ad ve yazilan yer tutucu.
static int UiWords(const char* items[], char refs[][72], char words[][72], int cap) {
    static const char* const fixed[][2] = {{"Görevin adı", "{QUEST.title}"}, {"Görevin durumu", "{QUEST.status}"}, {"Görevin adımı", "{QUEST.step}"},
        {"Görevin şimdiki hedefi", "{QUEST.goal}"}, {"Görevin özeti", "{QUEST.about}"}, {"Şimdiki hedef (en son değişen görev)", "{GOAL}"},
        {"Seçili eşyanın adı", "{SELECTED.name}"}, {"Seçili eşyanın açıklaması", "{SELECTED.description}"}, {"Seçili eşyanın adedi", "{SELECTED.count}"},
        {"Bildirim (kayıt, birleştirme)", "{KIT.note}"}, {"Birleştirmede ilk eşya", "{COMBINE.first}"}, {"Kayıt yuvasının sırası", "{SLOT.number}"},
        {"Defterde seçili not", "{NOTE.text}"}, {"Karakterin şu anki düşüncesi", "{JOURNAL}"},
        {"Can", "{HEALTH}"}, {"Yazı hızı", "{TEXTSPEED}"}, {"Arayüz ölçeği", "{UISCALE}"}, {"Müzik sesi", "{VOLUME.music}"}, {"Efekt sesi", "{VOLUME.effects}"},
        {"Seçili öğenin ipucu", "{TIP}"}, {"Canın en çoğu", "{HEALTH.max}"}, {"Dayanıklılık", "{STAMINA}"}, {"Boss'un adı", "{BOSS.name}"},
        {"Boss'un aşaması", "{BOSS.phase}"}, {"Açık sayfa", "{PAGE}"}, {"Haritada açık katın adı", "{FLOOR.name}"}, {"Dolu kayıt sayısı", "{SAVES}"},
        {"Kazanılan başarım sayısı", "{AWARDS}"}, {"Başarımların hepsi (sayı)", "{AWARDS.max}"},
        {"Seçili kaydın odası", "{SLOT.room}"}, {"Seçili kaydın oynama süresi", "{SLOT.play}"}, {"Seçili kaydın tarihi", "{SLOT.date}"},
        {"Seçili kaydın saati", "{SLOT.time}"}, {"Seçili kaydın notu", "{SLOT.note}"}};
    int n = 0;
    for (int i = 0; i < (int)(sizeof(fixed) / sizeof(fixed[0])) && n < cap; ++i, ++n)
        strcpy_s(refs[n], 72, fixed[i][0]), strcpy_s(words[n], 72, fixed[i][1]);
    for (int i = 0; i < MAG_COUNTS && n < cap; ++i, ++n)
        snprintf(refs[n], 72, "Sayaç: %s", ed_count_labels[i]), snprintf(words[n], 72, "{COUNT.%s}", mag_count_names[i]);
    for (int i = 0; i < ed.project.stat_count && n < cap; ++i, ++n)
        snprintf(refs[n], 72, "Stat: %s", ed.project.stats[i].name), snprintf(words[n], 72, "{STAT.%s}", ed.project.stats[i].name);
    for (int i = 0; i < ed.project.ability_count && n + 1 < cap; ++i, n += 2) {
        snprintf(refs[n], 72, "Yetenek hakkı: %s", ed.project.abilities[i].name), snprintf(words[n], 72, "{ABILITY.%s.charges}", ed.project.abilities[i].name);
        snprintf(refs[n + 1], 72, "Yetenek kalan süre (sn): %s", ed.project.abilities[i].name), snprintf(words[n + 1], 72, "{ABILITY.%s.time}", ed.project.abilities[i].name);
    }
    for (int i = 0; i < ed.project.value_count && n < cap; ++i, ++n)
        snprintf(refs[n], 72, "Değer: %s", ed.project.values[i]), snprintf(words[n], 72, "{GAME.%s}", ed.project.values[i]);
    for (int i = 0; i < ed.project.flag_count && n < cap; ++i, ++n)
        snprintf(refs[n], 72, "Bayrak (0/1): %s", ed.project.flags[i]), snprintf(words[n], 72, "{GAME.%s}", ed.project.flags[i]);
    for (int a = 0; a < ed.project.count && n < cap; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_ITEM) {
            snprintf(refs[n], 72, "Adedi: %s", ed.project.entries[a].id), snprintf(words[n], 72, "{ITEM.%s}", ed.project.entries[a].id);
            ++n;
        }
    for (int a = 0; a < ed.project.count && n < cap; ++a) // olum ekrani, defter: karakterin simdi soyleyecegi (akilli cevaplarla)
        if (ed.project.entries[a].type == MAG_CONTENT_DIALOGUE && strlen(ed.project.entries[a].id) < 60) {
            snprintf(refs[n], 72, "Konuşmanın ilk sözü: %s", ed.project.entries[a].id + 9), snprintf(words[n], 72, "{LINE.%s}", ed.project.entries[a].id);
            ++n;
        }
    for (int i = 0; i < n; ++i) items[i] = refs[i];
    return n;
}
static const char* UiMsgNow(int m); // motorun yazisi: projede degistirildiyse o
// Listenin alanlari: kaynak, satir kalibi, bosken yazan, satir sayisi. true: bir sey yazildi, panel bu karede biter.
static bool UiListForm(AnRows* L, const MagScreenItem* it) {
    int picked = -1;
    static const char* sources[7] = {"inventory", "quests", "saves", "text", "notes", "keys", "awards"};
    static const char* source_labels[7] = {"Çantadaki eşyalar", "Görevler", "Kayıt yuvaları", "Kendi satırlarım", "Defterdeki notlar", "Oyuncunun tuşları", "Başarımlar"};
    int source = -1;
    for (int k = 0; k < 7; ++k)
        if (!strcmp(it->source, sources[k])) source = k;
    if (AnPick(L, "ui.source", 0, "Liste", source >= 0 ? source_labels[source] : "(seç)", source_labels, 7, &picked) && picked >= 0) {
        UiStatus(EdUiSet(uiv.sel, "source", sources[picked]), "Yazıldı.");
        return true;
    }
    if (UiListLook(L, it)) return true;
    if (source == 3) {
        char own[160];
        strcpy_s(own, sizeof(own), it->text);
        if (AnTxt(L, "ui.text", 0, "Satırlar (| ile ayır)", own, sizeof(own))) {
            UiStatus(EdUiSet(uiv.sel, "text", own), "Satırlar yazıldı.");
            return true;
        }
    } else {
        char row[160];
        strcpy_s(row, sizeof(row), it->row[0] ? it->row : MagScreenRowDefault(it->source));
        if (AnTxt(L, "ui.row", 0, "Her satırda yazan", row, sizeof(row))) {
            UiStatus(EdUiSet(uiv.sel, "row", strcmp(row, MagScreenRowDefault(it->source)) ? row : ""), "Satır yazıldı.");
            return true;
        }
        char word[72];
        static const char* names[5][6] = {{"Eşyanın adı", "Eşyanın adedi"},
                                          {"Görevin adı", "Görevin durumu", "Görevin adımı", "Şimdiki hedefi"},
                                          {"Yuvanın adı", "Tarih", "Saat", "Bulunduğu oda", "Oynama süresi", "Karakterin notu"},
                                          {"Notun yazısı", "Notun sırası"},
                                          {"Yaptığı iş", "Tuşu"}};
        static const char* parts[5][6] = {{"{ROW.name}", "{ROW.count}"},
                                          {"{ROW.title}", "{ROW.status}", "{ROW.step}", "{ROW.goal}"},
                                          {"{ROW.slot}", "{ROW.date}", "{ROW.time}", "{ROW.room}", "{ROW.play}", "{ROW.note}"},
                                          {"{ROW.name}", "{ROW.count}"},
                                          {"{ROW.name}", "{ROW.key}"}};
        const int set = source == 1 ? 1 : source == 2 ? 2 : source == 4 ? 3 : source == 5 ? 4 : 0;
        int many = 0;
        while (many < 6 && names[set][many]) ++many;
        AnHint(L, source == 1   ? "{ROW.title} görevin adı, {ROW.status} durumu, {ROW.step} adımı, {ROW.goal} şimdiki hedefi. Boş bırakırsan motorunkine döner."
                   : source == 2 ? "{ROW.slot} yuvanın adı, {ROW.date} tarih, {ROW.time} saat, {ROW.room} oda, {ROW.play} süre, {ROW.note} not. | işaretinden sonrası sağa yaslanır, \\n alt satıra geçer."
                   : source == 5 ? "{ROW.name} yapılan iş, {ROW.key} tuşu. | işaretinden sonrası sağa yaslanır. Boş bırakırsan motorunkine döner."
                   : source == 4 ? "{ROW.name} notun yazısı, {ROW.count} kaçıncı not. Boş bırakırsan motorunkine döner."
                                 : "{ROW.name} eşyanın adı, {ROW.count} adedi. Boş bırakırsan motorunkine döner.");
        if (AnPick(L, "ui.rowadd", 0, "+ Satıra ekle", "(seç)", names[set], many, &picked) && picked >= 0) {
            const char* now = it->row[0] ? it->row : MagScreenRowDefault(it->source);
            snprintf(word, sizeof(word), " %s", parts[set][picked]);
            if (strlen(now) + strlen(word) >= sizeof(it->row)) {
                (void)EdFail("Satır çok uzun (en çok 159 harf).");
                UiStatus(false, "");
                return true;
            }
            char next[160];
            snprintf(next, sizeof(next), "%s%s", now, word);
            UiStatus(EdUiSet(uiv.sel, "row", next), "Satırın sonuna eklendi.");
            return true;
        }
    }
    if (source != 2 && source != 5) { // kayit yuvalari ve tuslar hic bos kalmaz
        char empty[96];
        const char* base = UiMsgNow(MagScreenEmptyMessage(it->source));
        strncpy_s(empty, sizeof(empty), it->empty[0] ? it->empty : base, _TRUNCATE);
        if (AnTxt(L, "ui.empty", 0, "Liste boşken yazan", empty, sizeof(empty))) {
            UiStatus(EdUiSet(uiv.sel, "empty", strcmp(empty, base) ? empty : ""), "Yazı yazıldı.");
            return true;
        }
        AnHint(L, "Listede gösterilecek bir şey yokken görünen yazı. Boş bırakırsan motorunkine döner.");
    }
    int rows = it->rows;
    if (AnNum(L, "ui.rows", 0, "Satır", &rows, 1, 32, 1) && rows != it->rows) {
        char v[8];
        snprintf(v, sizeof(v), "%d", rows);
        UiStatus(EdUiSet(uiv.sel, "rows", v), "Yazıldı.");
        return true;
    }
    return false;
}
// Ogenin renkleri: turune gore cizilen her parca. Kendi rengi yoksa temanin ya da motorun rengi gorunur ("●": kendi rengi).
static bool UiItemColor(AnRows* L, uint64_t id, const char* key, const char* label, u32 own, u32 base, const char* hint) {
    char text[96], v[16];
    snprintf(text, sizeof(text), "%s%s", own ? "● " : "", label);
    ShRect r = AnNext(L);
    u32 c = (own ? own : base) & 0xFFFFFF;
    bool changed = AnFieldRow(L, r, id) && ShFieldColor(id, r, text, &c);
    AnHint(L, hint);
    if (!changed) return false;
    snprintf(v, sizeof(v), "%06X", c & 0xFFFFFF);
    UiStatus(EdUiSet(uiv.sel, key, v), "Renk yazıldı.");
    return true;
}
static bool UiItemColors(AnRows* L, const MagScreenDef* d, const MagScreenItem* it) {
    const u32 button = d->button ? d->button : 0x2A333C, border = d->border ? d->border : 0x34404B, select = d->select ? d->select : 0x716044;
    const bool boxed = it->kind == SC_BUTTON && !it->image[0] && !it->look, bar = it->kind == SC_SLIDER || it->kind == SC_GAUGE;
    if (it->kind != SC_PANEL && it->kind != SC_IMAGE &&
        UiItemColor(L, ShId("ui.color", 0), "color", "Yazı rengi", it->color, d->text, "Öğedeki yazının rengi."))
        return true;
    if (it->kind == SC_PANEL ? !it->image[0] && it->look != 1 : it->kind != SC_TEXT && it->kind != SC_IMAGE && (it->kind != SC_BUTTON || boxed)) {
        const u32 base = it->kind == SC_PANEL ? d->panel : boxed ? button : it->kind == SC_TOGGLE ? (d->button ? d->button : 0x34404B)
                         : bar ? d->accent : it->kind == SC_LIST ? 0x232B33 : 0x1A2026;
        if (UiItemColor(L, ShId("ui.fill", 0), "fill", bar ? "Çubuğun dolu kısmı" : "Zemin rengi", it->fill, base,
                        bar ? "Değer arttıkça uzayan çizgi." : "Öğenin arkasındaki kutu."))
            return true;
    }
    if (it->kind == SC_PANEL && !it->image[0] && !it->look &&
        UiItemColor(L, ShId("ui.icolor", 4), "border", "Soldaki çizgi", it->border, d->accent, "Panelin sol kenarındaki ince çizgi."))
        return true;
    if (boxed && UiItemColor(L, ShId("ui.icolor", 4), "border", "Kenar rengi", it->border, border, "Düğmenin ince kenar çizgisi."))
        return true;
    if (bar && UiItemColor(L, ShId("ui.icolor", 8), "track", "Çubuğun boş kısmı", it->track, border, "Çubuğun arkasındaki zemin.")) return true;
    if (it->kind == SC_TOGGLE &&
        (UiItemColor(L, ShId("ui.icolor", 12), "on", "Işık: açık", it->on, 0x71CBA5, "Ayar açıkken sağdaki kare.") ||
         UiItemColor(L, ShId("ui.icolor", 16), "off", "Işık: kapalı", it->off, 0x9B6871, "Ayar kapalıyken sağdaki kare.")))
        return true;
    if ((boxed || it->kind == SC_TOGGLE || it->kind == SC_SLIDER || it->kind == SC_LIST) &&
        UiItemColor(L, ShId("ui.icolor", 20), "select", it->kind == SC_LIST ? "Seçili satır" : "Seçiliyken zemin", it->select, select,
                    "Oyuncu klavyeyle ya da fareyle üstüne gelince görünen renk. Görmek için aşağıdaki \"seçili hâlini göster\"i aç."))
        return true;
    if ((it->color || it->fill || it->border || it->track || it->on || it->off || it->select) &&
        AnBtn(L, "ui.colorreset", 0, "Renkleri temaya döndür", false)) {
        static MagScreenDef w;
        bool ok = EdUiBegin(&w);
        if (ok) {
            MagScreenItem* to = &w.item[uiv.sel];
            to->color = to->fill = to->border = to->track = to->on = to->off = to->select = 0;
        }
        UiStatus(ok && EdUiCommit(&w), "Öğe temanın renklerine döndü.");
        return true;
    }
    return false;
}
// Ogenin icinde motorun yazdigi sozcukler: yer tutucusuna ve listesinin kaynagina gore.
static int UiItemTexts(const MagScreenItem* it, int* out) {
    int n = 0;
    const char* row = it->kind != SC_LIST ? "" : it->row[0] ? it->row : MagScreenRowDefault(it->source);
    if (strstr(it->text, "{QUEST.status}") || (!strcmp(it->source, "quests") && strstr(row, "{ROW.status}")))
        out[n++] = MSG_QUEST_ACTIVE, out[n++] = MSG_QUEST_DONE, out[n++] = MSG_QUEST_FAILED;
    if (strstr(it->text, "{QUEST.step}") || (!strcmp(it->source, "quests") && strstr(row, "{ROW.step}"))) out[n++] = MSG_QUEST_STEP;
    if (!strcmp(it->source, "saves")) out[n++] = MSG_SLOT, out[n++] = MSG_SLOT_EMPTY;
    if (strstr(it->text, "{KIT.note}")) {
        static const int notes[6] = {MSG_COMBINE_PICK, MSG_COMBINED, MSG_COMBINE_NONE, MSG_SAVED, MSG_SAVE_NEEDS, MSG_SAVE_POINT_ONLY};
        for (int k = 0; k < 6; ++k) out[n++] = notes[k];
    }
    return n;
}
static const char* UiMsgLabel(int m) {
    switch (m) {
    case MSG_QUEST_ACTIVE: return "Görev sürerken";
    case MSG_QUEST_DONE: return "Görev bitince";
    case MSG_QUEST_FAILED: return "Görev başarısızsa";
    case MSG_QUEST_STEP: return "Görevin adımı";
    case MSG_SLOT: return "Yuvanın adı";
    case MSG_SLOT_EMPTY: return "Boş yuva";
    case MSG_COMBINE_PICK: return "İkinci eşya beklenirken";
    case MSG_COMBINED: return "Birleşince";
    case MSG_COMBINE_NONE: return "Birleşmeyince";
    case MSG_SAVED: return "Kaydedilince";
    case MSG_SAVE_NEEDS: return "Kayıt eşyası yoksa";
    case MSG_SAVE_POINT_ONLY: return "Kayıt noktası değilse";
    default: return NULL;
    }
}
static void UiEngineTextRow(AnRows* L, int m, const char* label_or_null);
static void UiForm(ShRect r) {
    const ShTheme* t = &shu.theme;
    if (uiv.asset >= 0 && uiv.asset < ed.project.count) { // ust cubuktaki notlar: oge secili olsa da acik ekranin notu
        char key[96], where[128];
        snprintf(key, sizeof(key), "ui:%s", ed.project.entries[uiv.asset].id);
        ShNoteWhere(key, where, sizeof(where));
        ShNotesContext(key, where);
    }
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 8);
    if (ShHover(area) && shu.in.wheel) uiv.form_scroll -= shu.in.wheel * ShDp(60);
    uiv.form_scroll += ShFieldScroll(ShId("ui.form", 0));
    if (uiv.form_scroll > uiv.form_content - area.h) uiv.form_scroll = uiv.form_content - area.h;
    if (uiv.form_scroll < 0) uiv.form_scroll = 0;
    AnRows L = {area, area.y, ShDp(26), uiv.form_scroll, ShId("ui.form", 0)};
    if (!ed_ui.ok) {
        AnInfo(&L, "Ekran seç.");
        uiv.form_content = L.y - area.y;
        return;
    }
    MagScreenDef* d = &ed_ui.def;
    int picked = -1;
    static const char* items[UI_LIST];
    static char refs[UI_LIST][72];
    if (uiv.sel < 0) { // ekranin kendisi
        if (d->component) UiComponentForm(&L);
        AnHead(&L, "EKRAN");
        if (!d->component) { // oyundaki yeri: ana menu / duraklatma / harita / HUD (ayar dosyasi) ya da kodla acilir
            static const char* places[6] = {"Kodla açılır (Screen)", "Ana menü (oyun açılınca)", "Duraklatma (P)", "Harita (M)", "HUD (hep görünür)", "Ölüm ekranı"};
            static const char* const place_key[6] = {NULL, "menu", "pause", "map", "hud", "death"};
            int now = UiAssetSlot(uiv.asset), shown = 0;
            for (int k = 1; k < 6; ++k)
                if (now >= 0 && ui_slots[now].setting && !strcmp(ui_slots[now].setting, place_key[k])) shown = k;
            if (AnPick(&L, "ui.place", 0, "Oyundaki yeri", places[shown], places, 6, &picked) && picked >= 0 && picked != shown) {
                bool ok = true;
                if (shown > 0) ok = EdSetSettingKey(place_key[shown], NULL);
                if (ok && picked > 0) {
                    char ref[80];
                    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[uiv.asset].id);
                    ok = EdSetSettingKey(place_key[picked], ref);
                    if (ok && picked == 4 && d->modal) ok = EdUiTheme("modal", "false"); // HUD oyunu durdurmaz
                }
                UiStatus(ok, picked ? "Oyunda bu yerde açılır (ayar dosyasına yazıldı)." : "Ayar kaldırıldı: kodla Screen(\"@ui...\") ile açılır.");
                return;
            }
        }
        if (UiScreenMore(&L, d)) return;
        int dw = d->design_w, dh = d->design_h;
        bool c1 = AnNum(&L, "ui.dw", 0, "Tasarım genişliği", &dw, 320, 3840, 16);
        bool c2 = AnNum(&L, "ui.dh", 0, "Tasarım yüksekliği", &dh, 240, 2160, 16);
        if (c1 || c2) {
            char v[32];
            snprintf(v, sizeof(v), "%d %d", dw, dh);
            UiStatus(EdUiTheme("design", v), "Tasarım ölçüsü yazıldı.");
            return;
        }
        bool modal = d->modal, back = d->back, hud = EdUiIsHud(uiv.asset);
        if (d->component) goto theme; // bilesen tek basina acilmaz
        if (AnTog(&L, "ui.modal", 0, "Oyunu durdurur (modal)", &modal)) {
            UiStatus(EdUiTheme("modal", modal ? "true" : "false"), "Yazıldı.");
            return;
        }
        AnHint(&L, "Açıkken bu ekran açılınca oyun durur ve girdi ekrana gider (menüler). HUD için kapalı olmalı.");
        if (AnTog(&L, "ui.back", 0, "P ile kapanır", &back)) {
            UiStatus(EdUiTheme("back", back ? "true" : "false"), "Yazıldı.");
            return;
        }
        AnHint(&L, "Oyuncu P tuşuyla ekranı kapatabilir.");
        if (AnTog(&L, "ui.hud", 0, "HUD: hep görünür", &hud)) {
            bool ok = EdUiSetHud(hud ? uiv.asset : -1);
            if (ok && hud && d->modal) ok = EdUiTheme("modal", "false"); // HUD oyunu durdurmaz
            UiStatus(ok, hud ? "HUD yapıldı: oyunda hep görünür (oda kaydı 'hud @ui.x|none' odaya göre değiştirir)." : "HUD kaldırıldı.");
            return;
        }
        AnHint(&L, "Menü değil, oyun oynanırken hep ekranda duran göstergeler (can, para, görev...).");
    theme:;
        static const char* keys[4] = {"panel", "accent", "text", "dim"};
        static const char* labels[4] = {"Panel rengi", "Vurgu rengi", "Yazı rengi", "Soluk yazı"};
        u32* values[4] = {&d->panel, &d->accent, &d->text, &d->dim};
        for (int k = 0; k < 4; ++k) {
            u32 c = *values[k];
            char key[16];
            snprintf(key, sizeof(key), "ui.c%d", k);
            if (UiColorRow(&L, key, labels[k], &c)) {
                char v[16];
                snprintf(v, sizeof(v), "%06X", c & 0xFFFFFF);
                UiStatus(EdUiTheme(keys[k], v), "Tema yazıldı.");
                return;
            }
        }
        static const char* parts[3] = {"button", "border", "select"};
        static const char* part_labels[3] = {"Düğme zemini", "Kenar ve çubuk zemini", "Seçili öğe"};
        static const char* part_hints[3] = {"Düğmelerin ve aç/kapaların zemini. Öğenin kendi rengi varsa o geçerli.",
                                            "Düğmelerin kenar çizgisi, kaydırıcı ve göstergelerin boş kısmı.",
                                            "Klavyeyle ya da fareyle üstüne gelinen düğme ve listedeki seçili satır."};
        u32* part_values[3] = {&d->button, &d->border, &d->select};
        static const u32 part_base[3] = {0x2A333C, 0x34404B, 0x716044};
        for (int k = 0; k < 3; ++k) {
            char label[64], key[16], v[16];
            u32 c = *part_values[k] ? *part_values[k] & 0xFFFFFF : part_base[k];
            snprintf(key, sizeof(key), "ui.c%d", 4 + k);
            snprintf(label, sizeof(label), "%s%s", *part_values[k] ? "● " : "", part_labels[k]);
            bool changed = UiColorRow(&L, key, label, &c);
            AnHint(&L, part_hints[k]);
            if (changed) {
                snprintf(v, sizeof(v), "%06X", c & 0xFFFFFF);
                UiStatus(EdUiTheme(parts[k], v), "Tema yazıldı.");
                return;
            }
        }
        if ((d->button || d->border || d->select) && AnBtn(&L, "ui.themereset", 0, "Düğme renklerini varsayılana döndür", false)) {
            static MagScreenDef w;
            bool ok = EdUiBegin(&w);
            w.button = w.border = w.select = 0;
            UiStatus(ok && EdUiCommit(&w), "Varsayılan renkler.");
            return;
        }
        int font = -1;
        if (UiFontPick(&L, "ui.font", "Yazı tipi", d->font, "(oyunun)", &font)) {
            UiFontApply(font);
            return;
        }
        if (uiv.want_font) {
            uiv.font_game = false;
            return;
        }
        AnHead(&L, "EKLE");
        if (AnPick(&L, "ui.add", 0, "+ Öğe", "(seç)", ui_kind_labels, SC_KINDS, &picked) && picked >= 0) {
            int i = UiAddItem(picked, d->component && d->count ? 0 : -1);
            if (i >= 0) uiv.sel = i;
            UiStatus(i >= 0, "Öğe eklendi: tuvalde sürükle.");
            return;
        }
        if (AnPick(&L, "ui.hudadd", 0, "+ HUD öğesi", "(seç)", ed_hud_labels, ED_HUD_KINDS, &picked) && picked >= 0) {
            int i = EdUiHudAdd(picked);
            if (i >= 0) uiv.sel = i;
            UiStatus(i >= 0, "HUD öğesi eklendi.");
            return;
        }
        if (UiNavForm(&L, d)) return;
        AnHead(&L, "TAŞMA");
        char report[300];
        int over = EdScreenOverflowReport(d, ui_sizes[uiv.res][0], ui_sizes[uiv.res][1], mag_language, 0, report, sizeof(report));
        AnInfo(&L, over ? report : "Bu çözünürlükte bütün yazılar kutularına sığıyor.");
        int long_over = EdScreenOverflowReport(d, ui_sizes[uiv.res][0], ui_sizes[uiv.res][1], mag_language, 30, report, sizeof(report));
        AnInfo(&L, long_over ? "Çeviri %30 uzarsa taşan var: kutuları genişlet." : "Çeviri %30 uzasa da sığar.");
        char note_key[96];
        snprintf(note_key, sizeof(note_key), "ui:%s", ed.project.entries[uiv.asset].id);
        AnNotes(&L, note_key);
        uiv.form_content = L.y - area.y;
        return;
    }
    if (UiManyForm(&L)) return;
    if (UiSelected() > 1) {
        uiv.form_content = L.y - area.y;
        return;
    }
    if (UiUseForm(&L, d)) return;
    MagScreenItem it = d->item[uiv.sel];
    const bool use_inner = it.use && EdUiRoot(d, uiv.sel) != uiv.sel; // bilesenin icindeki: yeri ve adi bilesende
    char head[64];
    snprintf(head, sizeof(head), "%s · %s", ui_kind_labels[it.kind], it.name);
    AnHead(&L, head);
    char name[32];
    strcpy_s(name, sizeof(name), it.name);
    if (!use_inner && AnTxt(&L, "ui.name", 0, "Ad", name, sizeof(name))) {
        UiStatus(EdUiSet(uiv.sel, "name", name), "Ad yazıldı.");
        return;
    }
    int box[4] = {(int)it.x, (int)it.y, (int)it.w, (int)it.h};
    static const char* box_labels[4] = {"X", "Y", "Genişlik", "Yükseklik"};
    for (int k = 0; k < (use_inner ? 0 : it.use ? 2 : 4); ++k)
        if (AnNum(&L, "ui.box", k, box_labels[k], &box[k], k < 2 ? -7680 : 8, 7680, 4)) {
            UiStatus(EdUiBox(uiv.sel, box[0], box[1], box[2], box[3]), "Yazıldı.");
            return;
        }
    static const char* anchors[9] = {"sol üst", "üst", "sağ üst", "sol", "orta", "sağ", "sol alt", "alt", "sağ alt"};
    if (!use_inner && AnPick(&L, "ui.anchor", 0, "Bağlı köşe", anchors[it.anchor], anchors, 9, &picked) && picked >= 0) {
        UiStatus(EdUiSet(uiv.sel, "anchor", mag_screen_anchors[picked]), "Yazıldı.");
        return;
    }
    if (!use_inner) { // hizala: 6 kucuk dugme
        ShRect row = AnNext(&L);
        if (AnShown(&L, row)) {
            static const char* marks[6] = {"Sol", "Orta", "Sağ", "Üst", "Orta", "Alt"};
            f32 w = (row.w - ShDp(15)) / 6;
            for (int k = 0; k < 6; ++k) {
                ShRect b = {row.x + (f32)k * (w + ShDp(3)), row.y, w, row.h};
                ShFieldSeen(ShId("ui.align", k), b);
                if (LoRowButton(ShId("ui.align", k), b, marks[k], false)) {
                    UiStatus(EdUiAlign(uiv.sel, k), "Hizalandı.");
                    return;
                }
            }
        }
    }
    const bool text_kind = it.kind != SC_PANEL && it.kind != SC_IMAGE && it.kind != SC_LIST && it.kind != SC_MAP;
    if (text_kind) {
        char text[160];
        strcpy_s(text, sizeof(text), it.text);
        if (AnTxt(&L, "ui.text", 0, "Yazı ({GAME.x} değer)", text, sizeof(text))) {
            UiStatus(EdUiSet(uiv.sel, "text", text), "Yazı yazıldı.");
            return;
        }
        AnHint(&L, "Ekrana yazılan metin. Süslü parantezin yerine oyundaki değer gelir: aşağıdaki \"Değer ekle\" ile seç.");
        static char words[UI_LIST][72];
        int n = UiWords(items, refs, words, UI_LIST);
        if (AnPick(&L, "ui.textadd", 0, "+ Değer ekle", "(seç)", items, n, &picked) && picked >= 0) {
            if (strlen(it.text) + strlen(words[picked]) + 2 > sizeof(text)) {
                (void)EdFail("Yazı çok uzun (en çok 159 harf).");
                UiStatus(false, "");
                return;
            }
            snprintf(text, sizeof(text), "%s%s%s", it.text, it.text[0] ? " " : "", words[picked]);
            UiStatus(EdUiSet(uiv.sel, "text", text), "Değer yazının sonuna eklendi.");
            return;
        }
        AnHint(&L, "Görevin adı, seçili eşya, para gibi oyundaki bir değeri yazının sonuna ekler.");
        if (it.kind == SC_TEXT) {
            bool wrap = it.wrap != 0;
            if (AnTog(&L, "ui.wrap", 0, "Uzun yazı alt satıra geçer", &wrap)) {
                UiStatus(EdUiSet(uiv.sel, "wrap", wrap ? "true" : "false"), wrap ? "Yazı kutunun genişliğinde bölünür." : "Yazı tek satır.");
                return;
            }
            AnHint(&L, "Mektup, not, açıklama gibi uzun yazılar kutunun genişliğinde satırlara bölünür ve üstten başlar.");
        }
    }
    if (it.kind == SC_LIST && UiListForm(&L, &it)) return;
    if (it.kind == SC_CHOICE && UiChoiceForm(&L, &it)) return;
    if (it.kind == SC_ROLL && UiRollForm(&L, &it)) return;
    if (text_kind || it.kind == SC_LIST) {
        static const char* aligns[3] = {"sol", "orta", "sağ"};
        static const char* align_values[3] = {"left", "center", "right"};
        if (AnPick(&L, "ui.talign", 0, "Yazı hizası", aligns[it.align % 3], aligns, 3, &picked) && picked >= 0) {
            UiStatus(EdUiSet(uiv.sel, "align", align_values[picked]), "Yazıldı.");
            return;
        }
        int size = it.size;
        if (AnNum(&L, "ui.size", 0, "Yazı boyu", &size, 1, 4, 1) && size != it.size) {
            char v[8];
            snprintf(v, sizeof(v), "%d", size);
            UiStatus(EdUiSet(uiv.sel, "size", v), "Yazıldı.");
            return;
        }
        int fonts = LiContent(MAG_CONTENT_FONT, true, items, refs, UI_LIST);
        items[0] = "(ekranın)";
        if (AnPick(&L, "ui.ifont", 0, "Yazı tipi", it.font[0] ? it.font : "(ekranın)", items, fonts, &picked) && picked >= 0) {
            UiStatus(EdUiSet(uiv.sel, "font", picked ? items[picked] : ""), "Öğenin yazı tipi yazıldı.");
            return;
        }
        AnHint(&L, "Yalnız bu öğenin yazı tipi. Yenisini eklemek için ekranın ayarlarındaki Yazı tipi satırını kullan.");
    }
    if (it.kind == SC_BUTTON || it.kind == SC_LIST || it.kind == SC_TOGGLE || it.kind == SC_ROLL) {
        char action[96];
        strcpy_s(action, sizeof(action), it.action);
        int n = UiActions(items, refs, UI_LIST);
        const char* when = it.kind == SC_ROLL ? "Yazı bitince" : "Basınca";
        int act = UiNicePick(&L, "ui.actpick", when, it.action, items, n, UiActionName);
        if (act >= 0) {
            UiStatus(EdUiSet(uiv.sel, "action", items[act]), "Eylem yazıldı.");
            return;
        }
        AnHint(&L, "Ne olacağını listeden seç: ekran aç, olay çalıştır, kaydet, yükle, sayfa aç, dili değiştir, çık...");
        ShRect row = AnNext(&L);
        if (AnFieldRow(&L, row, ShId("ui.action", 0)) && ShFieldTextList(ShId("ui.action", 0), row, "Eylem (yazarak)", action, sizeof(action), items, n)) {
            UiStatus(EdUiSet(uiv.sel, "action", action), "Eylem yazıldı.");
            return;
        }
        AnHint(&L, "Listede olmayanlar yazılır: set:GAME.x=3 (değere yaz), add:GAME.x=1 (ekle), toggle:GAME.x (aç/kapa), page:4, save:2, language:de.");
        if ((it.kind == SC_BUTTON || it.kind == SC_LIST) && UiAskForm(&L, &it)) return;
    }
    if (it.kind == SC_TOGGLE || it.kind == SC_SLIDER || it.kind == SC_GAUGE) {
        char bind[64];
        strcpy_s(bind, sizeof(bind), it.bind);
        int n = UiBinds(items, refs, UI_LIST);
        int pick = UiNicePick(&L, "ui.bindpick", "Değer", it.bind, items, n, UiBindName);
        if (pick >= 0) {
            UiStatus(EdUiSet(uiv.sel, "bind", items[pick]), "Bağ yazıldı.");
            return;
        }
        AnHint(&L, "Neyi gösterdiğini ya da değiştirdiğini listeden seç: can, ses, oyun değeri, eşya adedi, boss'un canı...");
        ShRect row = AnNext(&L);
        if (AnFieldRow(&L, row, ShId("ui.bind", 0)) && ShFieldTextList(ShId("ui.bind", 0), row, "Değer (yazarak)", bind, sizeof(bind), items, n)) {
            UiStatus(EdUiSet(uiv.sel, "bind", bind), "Bağ yazıldı.");
            return;
        }
        AnHint(&L, "Göstergenin izlediği değer: HEALTH (can), GAME.x (oyun değeri), ITEM.item.x (eşya adedi), VOLUME.music (ses). Sağdaki oktan seç.");
        int max = it.max;
        if (AnNum(&L, "ui.max", 0, "En çok", &max, 1, 1000000, 10) && max != it.max) {
            char v[16];
            snprintf(v, sizeof(v), "%d", max);
            UiStatus(EdUiSet(uiv.sel, "max", v), "Yazıldı.");
            return;
        }
        AnHint(&L, "Göstergenin dolu sayıldığı değer (can için genelde 100).");
        if (it.kind == SC_GAUGE && UiGaugeForm(&L, &it)) return;
    }
    if (it.kind == SC_IMAGE || it.kind == SC_BUTTON || it.kind == SC_PANEL) {
        int n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, 298);
        if (it.kind == SC_IMAGE) items[n++] = "@SELECTED", items[n++] = "@SLOT"; // listede secili esyanin resmi, secili kaydin ekran goruntusu
        ShRect row = AnNext(&L);
        row.h = ShDp(48);
        AnGrow(&L, row.h - ShDp(26));
        if (AnShown(&L, row) && ShFieldImage(ShId("ui.image", 0), row, it.kind == SC_PANEL ? "Kutu resmi" : "Görsel", it.image[0] ? it.image : "(yok)", items, n, &picked)) {
            UiStatus(EdUiSet(uiv.sel, "image", LiPicked(items, picked)), "Görsel yazıldı.");
            return;
        }
        AnHint(&L, it.kind == SC_PANEL ? "Panelin zemini yerine resim: köşeler bozulmaz, kenarlar ve orta uzar."
                   : it.kind == SC_IMAGE ? "@SELECTED: listede seçili eşyanın resmi. @SLOT: seçili kaydın ekran görüntüsü." : "Düğmenin kutusu yerine çizilen resim.");
    }
    if (it.kind == SC_PANEL && !it.image[0]) {
        static const char* looks[3] = {"Çizgili ve gölgeli", "Düz", "Görünmez (yalnız gruplar)"};
        static const char* look_values[3] = {"box", "flat", "hidden"};
        int now = it.look == 2 ? 1 : it.look == 1 ? 2 : 0;
        if (AnPick(&L, "ui.plook", 0, "Panelin görünüşü", looks[now], looks, 3, &picked) && picked >= 0) {
            UiStatus(EdUiSet(uiv.sel, "look", look_values[picked]), "Yazıldı.");
            return;
        }
    }
    if (it.kind == SC_TEXT) {
        bool strike = it.look == 2;
        if (AnTog(&L, "ui.strike", 0, "Üstü çizili", &strike)) {
            UiStatus(EdUiSet(uiv.sel, "look", strike ? "strike" : "box"), "Yazıldı.");
            return;
        }
    }
    if (it.kind == SC_BUTTON) {
        bool hidden = it.look == 1, frame = it.look == 3;
        if (AnTog(&L, "ui.look", 0, "Görünmez (tıklanan yer)", &hidden)) {
            UiStatus(EdUiSet(uiv.sel, "look", hidden ? "hidden" : "box"), "Yazıldı.");
            return;
        }
        if (it.image[0] && AnTog(&L, "ui.frame", 0, "Resim düğmenin boyuna uzar", &frame)) {
            UiStatus(EdUiSet(uiv.sel, "look", frame ? "frame" : "box"), "Yazıldı.");
            return;
        }
        if (it.image[0]) AnHint(&L, "Açık: resim kutu gibi uzar, köşeleri bozulmaz. Kapalı: resim kendi oranında ortada durur.");
        if (UiButtonPictures(&L, &it)) return;
    }
    if (it.kind == SC_MAP) { // haritanin ic parcalari: oda kutulari, cizgiler, bilinmeyen oda yazisi, kutu boyu
        AnHead(&L, "HARİTANIN PARÇALARI");
        static const char* keys[4] = {"here", "room", "unknown", "line"};
        static const char* labels[4] = {"Bulunulan oda", "Gezilen oda", "Bilinen, gezilmemiş oda", "Bağlantı çizgisi"};
        const u32 now[4] = {it.here, it.room, it.unknown, it.link}, base[4] = {d->accent, 0x46525E, 0x2A333C, d->dim};
        for (int k = 0; k < 4; ++k) {
            u32 c = now[k] ? now[k] & 0xFFFFFF : base[k];
            char key[16];
            snprintf(key, sizeof(key), "ui.map%d", k);
            if (UiColorRow(&L, key, labels[k], &c)) {
                char v[16];
                snprintf(v, sizeof(v), "%06X", c & 0xFFFFFF);
                UiStatus(EdUiSet(uiv.sel, keys[k], v), "Harita rengi yazıldı.");
                return;
            }
        }
        char mark[160];
        strcpy_s(mark, sizeof(mark), it.text[0] ? it.text : "?");
        if (AnTxt(&L, "ui.mapmark", 0, "Gezilmemiş odada yazan", mark, sizeof(mark))) {
            UiStatus(EdUiSet(uiv.sel, "text", strcmp(mark, "?") ? mark : ""), "Yazıldı.");
            return;
        }
        if (UiMapFloors(&L, &it)) return;
        int mbox = it.box ? it.box : 72;
        if (AnNum(&L, "ui.mapbox", 0, "Kutu boyu (%)", &mbox, 30, 100, 2) && mbox != (it.box ? it.box : 72)) {
            char v[8];
            snprintf(v, sizeof(v), "%d", mbox);
            UiStatus(EdUiSet(uiv.sel, "box", v), "Yazıldı.");
            return;
        }
        if ((it.here || it.room || it.unknown || it.link || it.box || it.text[0]) && AnBtn(&L, "ui.mapreset", 0, "Haritayı varsayılana döndür", false)) {
            static const char* rk[6] = {"here", "room", "unknown", "line", "box", "text"};
            static const char* rv[6] = {"", "", "", "", "", ""};
            static MagScreenDef w;
            bool ok = EdUiBegin(&w);
            for (int k = 0; ok && k < 6; ++k) ok = ExScreenSetOn(&w, uiv.sel, rk[k], rv[k]);
            UiStatus(ok && EdUiCommit(&w), "Harita varsayılana döndü.");
            return;
        }
        ShRect info = AnNext(&L);
        if (AnShown(&L, info))
            ShPvLine(info, 11, shu.theme.dim, "Oda adları: Seviye > oda > Başlık. Yazı rengi aşağıda.");
    }
    if (UiItemColors(&L, d, &it)) return;
    if (UiSeenForm(&L, d, &it)) return;
    if (MagScreenFocusable(&it) || it.kind == SC_LIST) {
        (void)AnTog(&L, "ui.showfocus", 0, "Tuvalde seçili hâlini göster", &ui_show_focus);
        AnHint(&L, "Oyunda üstüne gelinince nasıl göründüğünü tuvalde gösterir. Oyunu değiştirmez.");
        if (it.kind == SC_LIST && strcmp(it.source, "saves")) {
            (void)AnTog(&L, "ui.showempty", 0, "Tuvalde boş hâlini göster", &ui_show_empty);
            AnHint(&L, "Listede hiçbir şey yokken nasıl göründüğünü tuvalde gösterir. Oyunu değiştirmez.");
        }
    }
    { // bu ogede motorun yazdigi sozcukler (gorevin durumu, yuva adi, bildirimler)
        int msgs[12], count = UiItemTexts(&it, msgs);
        if (count) AnHead(&L, "MOTORUN BURADA YAZDIKLARI");
        for (int k = 0; k < count; ++k) UiEngineTextRow(&L, msgs[k], UiMsgLabel(msgs[k]));
    }
    if (!use_inner && !(d->component && !uiv.sel)) { // ekrandaki yeri degismeden baska panele
        int n = 0;
        static int panels[MAG_SCREEN_ITEMS + 1];
        if (!d->component) panels[n] = -1, items[n++] = "(yok)";
        for (int k = 0; k < d->count && n < UI_LIST; ++k)
            if (d->item[k].kind == SC_PANEL && !d->item[k].use && k != uiv.sel && !EdUiInside(d, k, uiv.sel)) panels[n] = k, items[n++] = d->item[k].name;
        if (n && AnPick(&L, "ui.parent", 0, "İçinde olduğu panel", it.parent >= 0 ? d->item[it.parent].name : "(yok)", items, n, &picked) && picked >= 0) {
            const int k = EdUiPlaceIn(uiv.sel, panels[picked], -1);
            if (k >= 0) uiv.sel = k;
            UiStatus(k >= 0, "Yazıldı.");
            return;
        }
    }
    int focus = it.focus;
    if (AnNum(&L, "ui.focus", 0, "Tab sırası", &focus, 0, MAG_SCREEN_ITEMS, 1) && focus != it.focus) {
        char v[8];
        snprintf(v, sizeof(v), "%d", focus);
        UiStatus(EdUiSet(uiv.sel, "focus", v), "Yazıldı.");
        return;
    }
    if (!use_inner && AnBtn(&L, "ui.dup", 0, "Çoğalt (Ctrl+D)", false)) {
        int k = EdUiDuplicate(uiv.sel);
        if (k >= 0) uiv.sel = k;
        UiStatus(k >= 0, "Çoğaltıldı.");
        return;
    }
    if (!use_inner && AnBtn(&L, "ui.del", 0, "Sil (Delete)", false)) {
        bool ok = EdUiDelete(uiv.sel);
        if (ok) uiv.sel = -1;
        UiStatus(ok, "Silindi.");
        return;
    }
    if (AnBtn(&L, "ui.none", 0, "Seçimi bırak (ekranın ayarları)", false)) uiv.sel = -1;
    uiv.form_content = L.y - area.y;
}
#include "ui_windows.c" // motorun kendi cizdigi pencereler: ornek, surukle, renk, yazi
// Motorun yazilari (api/messages.inc): her yazi projede degistirilir; ayar dosyasina 'text KIMLIK metin' yazilir, bos birakmak
// yerlesige dondurur. %s/%d yer tutuculari ayni sirada kalmali (motor denetler). Dil secildiyse engine/KIMLIK cevirisi oncelikli.
static bool UiHas(const char* text, const char* part) { // buyuk/kucuk harf (ASCII) gozetmeden icerir mi
    size_t n = strlen(part);
    for (; *text; ++text)
        if (!_strnicmp(text, part, n)) return true;
    return false;
}
static void UiTextsView(ShRect r) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 12);
    static char filter[64];
    static f32 scroll;
    ShFieldHeader((ShRect){area.x, area.y, area.w, ShDp(22)}, "Motorun yazıları");
    ShPvLine((ShRect){area.x, area.y + ShDp(24), area.w, ShDp(18)}, 11, t->dim,
             "Oyunda motorun yazdığı her şey. Yazınca kaydolur, boş bırakırsan motorunkine döner. Bir satırın üstünde dur: nerede çıktığını ve %d, %s anlamını yazar.");
    ShFieldText(ShId("ui.tfilter", 0), (ShRect){area.x, area.y + ShDp(46), fminf(area.w, ShDp(360)), ShDp(28)}, "Ara", filter, sizeof(filter));
    ShRect list = {area.x, area.y + ShDp(82), area.w, area.y + area.h - (area.y + ShDp(82))};
    scroll += ShFieldScroll(ShId("ui.wtexts", 0));
    AnRows L = {list, list.y, ShDp(28), scroll, ShId("ui.wtexts", 0)};
    for (int m = 0; m < MSG_COUNT; ++m) {
        if (!ui_text_help[m].where) continue; // motor artik cizmiyor (secenekler liste oldu)
        UiCustomRefresh();
        const char* builtin = mag_message_text[m][0];
        const char* now = ui_custom_has[m] ? ui_custom_text[m] : builtin;
        if (filter[0] && !UiHas(now, filter) && !UiHas(builtin, filter) && !UiHas(mag_message_ids[m], filter)) continue;
        UiEngineTextRow(&L, m, NULL);
    }
    if (ShHover(list) && shu.in.wheel) scroll -= shu.in.wheel * ShDp(28) * 3, shu.in.wheel = 0;
    f32 content = L.y + scroll - list.y;
    if (scroll > content - list.h) scroll = content - list.h;
    if (scroll < 0) scroll = 0;
}
// Hazir sablon (projede yok) ya da motorun cizdigi ekran: ortada gorunum, sagda ne oldugu ve tek dugme.
static void UiSlotView(ShRect canvas, ShRect form, int* selected) {
    const ShTheme* t = &shu.theme;
    ShFillRound(canvas, 6, 0x101418);
    ShFillRound(form, 6, t->panel_alt);
    ShRect area = ShInset(form, 10);
    f32 y = area.y;
    if (uiv.slot >= 0) {
        static MagScreenDef d;
        int rw = ui_sizes[uiv.res][0], rh = ui_sizes[uiv.res][1];
        f32 s;
        ShRect in = UiZoomView(canvas, rw, rh, &s);
        if (UiDefOf(-1, uiv.slot, &d)) {
            UiRender(&uiv.frame, &d, rw, rh);
            ShBlitClip(&uiv.frame, in, canvas);
            // Sablonun yazisi/ogesi: cift tikla ekran projeye eklenir ve o oge secili acilir (yazisi duzenlenir).
            if (ShHover(canvas) && ShHover(in) && !ShZoomOnBadge(&uiv.zoom, canvas)) {
                f32 px = (shu.in.mx - in.x) / s, py = (shu.in.my - in.y) / s;
                int hit = ExScreenHit(&d, (f32)rw, (f32)rh, px, py);
                if (shu.in.double_click) {
                    int a = EdReadyScreenAdd(ui_slots[uiv.slot].ready, ui_slots[uiv.slot].setting);
                    if (a >= 0) {
                        UiOpenAsset(a, selected);
                        uiv.sel = hit;
                    }
                    UiStatus(a >= 0, "Ekran projeye eklendi: seçili öğenin yazısını sağda değiştir.");
                    return;
                }
                if (shu.in.pressed) UiStatus(true, "Bu bir şablon: bir öğeye çift tıkla, ekran eklenir ve öğe seçilir.");
            }
        }
        ShOutlineClip(in, canvas, t->border);
        ShZoomBadge(&uiv.zoom, canvas, "ui.zoomfit");
        ShFieldHeader((ShRect){area.x, y, area.w, ShDp(22)}, ui_slots[uiv.slot].label);
        y += ShDp(28);
        ShTextWrap(SH_FONT_BODY, (ShRect){area.x, y, area.w, ShDp(40)}, 12, t->text, ui_slots[uiv.slot].what, 2);
        y += ShDp(44);
        ShTextWrap(SH_FONT_BODY, (ShRect){area.x, y, area.w, ShDp(40)}, 12, t->dim,
                   "Projede bu ekran yok: ortadaki motorun hazır şablonu. Ekleyince ekran dosyası olur, burada serbestçe değişir.", 3);
        y += ShDp(52);
        ShRect b = {area.x, y, area.w, ShDp(34)};
        { // notlar sablonun altinda
            ShRect nr = {area.x, y + ShDp(44), area.w, area.y + area.h - y - ShDp(44)};
            static f32 note_scroll;
            AnRows NL = {nr, nr.y, ShDp(24), note_scroll};
            char key[80];
            snprintf(key, sizeof(key), "uislot:%s", ui_slots[uiv.slot].ready);
            AnNotes(&NL, key);
        }
        ShFieldSeen(ShId("ui.slotadd", 0), b);
        if (AnBigButton(ShId("ui.slotadd", 0), b, ui_slots[uiv.slot].setting ? "Projeye ekle ve oyunda kullan" : "Projeye ekle", SH_BUTTON_PRIMARY)) {
            const bool used = ui_slots[uiv.slot].setting != NULL; // UiOpenAsset yuvayi kapatir (slot = -1)
            int a = EdReadyScreenAdd(ui_slots[uiv.slot].ready, ui_slots[uiv.slot].setting);
            if (a >= 0) UiOpenAsset(a, selected);
            UiStatus(a >= 0, used ? "Ekran eklendi ve oyunda kullanılıyor: tuvalde düzenle." : "Ekran eklendi: tuvalde düzenle.");
        }
        return;
    }
    static int last_engine = -1;
    if (uiv.engine != last_engine && !strncmp(uiv.status, "Kaydedilmedi", 12)) uiv.status[0] = 0; // onceki pencerenin uyarisi
    last_engine = uiv.engine;
    if (uiv.engine >= 0) {
        UiWindowSample(canvas, uiv.engine);
        ShFieldsLive(true);
        UiWindowForm(form, uiv.engine);
        ShFieldsLive(false);
    }
}
// Onizlemede (oyun calisirken) imlecin altindaki arayuz kutusu: motorun son karede kaydettigi kutular (mag_ui_hits), ustteki once.
static int UiPreviewHit(void) {
    if (sh_pv_screen.w < 1 || sh_pv.frame.width < 1 || !ShHover(sh_pv_seen)) return -1;
    f32 fx = (shu.in.mx - sh_pv_screen.x) * (f32)sh_pv.frame.width / sh_pv_screen.w;
    f32 fy = (shu.in.my - sh_pv_screen.y) * (f32)sh_pv.frame.height / sh_pv_screen.h;
    for (int i = mag_ui_hit_count - 1; i >= 0; --i) {
        const MagUiHit* u = &mag_ui_hits[i];
        if (fx >= u->x && fy >= u->y && fx < u->x + u->w && fy < u->y + u->h) return i;
    }
    return -1;
}
static int UiEngineOf(int window) {
    for (int e = 0; e < UI_ENGINE; ++e)
        if (ui_engine[e].window == window) return e;
    return -1;
}
// UI rolunde onizleme kancasi (shell.c sh_pv_edit): kutunun adi imlecte; sag tik o pencereyi ya da ekran ogesini acar.
static void UiPreviewPick(void) {
    int h = UiPreviewHit();
    if (h < 0) return;
    const MagUiHit* u = &mag_ui_hits[h];
    char name[160] = "";
    if (u->kind == 1 && u->asset >= 0 && u->asset < ed.project.count) {
        char screen[96];
        ShFriendlyName(ed.project.entries[u->asset].id, screen, sizeof(screen));
        const MagScreenDef* d = MagScreenDefOf(u->asset);
        snprintf(name, sizeof(name), "%s · %s", screen, d && u->item < d->count ? d->item[u->item].name : "?");
    } else if (u->kind == 2 || u->kind == 4) { // 4: pencerenin icindeki yazi (id MSG_*, asset pencere)
        int e = UiEngineOf(u->kind == 4 ? u->asset : u->id);
        if (e >= 0) snprintf(name, sizeof(name), "%s", ui_engine[e].label);
    }
    if (!name[0]) return;
    char tip[200];
    snprintf(tip, sizeof(tip), "Sağ tık: düzenle · %s", name);
    f32 tw = fminf(ShTextWidth(SH_FONT_BODY, tip, 12) + ShDp(16), ShDp(420));
    ShRect r = {shu.in.mx + ShDp(12), shu.in.my + ShDp(10), tw, ShDp(22)};
    ShFillRound(r, 4, 0x101214);
    ShOutline(r, shu.theme.accent);
    ShPvLine(ShInset(r, 4), 12, shu.theme.text, tip);
    if (!shu.in.rpressed) return;
    shu.in.rpressed = false; // oyun bu sag tiki almaz (kutunun ustunde)
    uiv.texts = uiv.game = false;
    if (u->kind == 1) uiv.goto_asset = u->asset, uiv.goto_item = u->item;
    else {
        uiv.gallery = false, uiv.engine = UiEngineOf(u->kind == 4 ? u->asset : u->id), uiv.slot = uiv.asset = -1, uiv.sel = -1;
        if (u->kind == 4) ui_wpart = u->id; // yazi secili acilir
    }
    UiStatus(true, name);
}
static void UiScreen(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    // Secili icerik bir ekransa onu ac (varlik listesinden ya da onizlemeden).
    static int last_selected = -2;
    if (*selected != last_selected && *selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_UI)
        UiOpenAsset(*selected, selected);
    if (uiv.goto_asset >= 0 && uiv.goto_asset < ed.project.count && ed.project.entries[uiv.goto_asset].type == MAG_CONTENT_UI) {
        UiOpenAsset(uiv.goto_asset, selected);
        uiv.sel = uiv.goto_item;
        uiv.form_scroll = 0;
    }
    uiv.goto_asset = uiv.goto_item = -1;
    if (uiv.asset >= 0 && (uiv.asset >= ed.project.count || ed.project.entries[uiv.asset].type != MAG_CONTENT_UI)) uiv.asset = -1;
    if (uiv.gallery || uiv.asset >= 0 || uiv.slot >= 0 || uiv.engine >= 0) uiv.texts = uiv.game = false;
    if (!uiv.gallery && !uiv.texts && !uiv.game && uiv.asset < 0 && uiv.slot < 0 && uiv.engine < 0) uiv.gallery = true;
    if (uiv.slot >= 0 && UiSlotAsset(uiv.slot) >= 0) UiOpenSlot(uiv.slot, selected); // baska yerden eklendi
    if (uiv.asset >= 0 && !uiv.gallery) (void)EdUiOpen(uiv.asset);
    else ed_ui.ok = false, ed_ui.asset = -1; // ayni ekrana donunce yeniden okunur
    UiPickSync();
    // Ust serit: cozunurluk, durum.
    f32 h = ShDp(28);
    int picked = -1;
    if (ShFieldChoice(ShId("ui.res", 0), (ShRect){r.x, r.y, ShDp(150), h}, "", ui_size_names[uiv.res], ui_size_names, 5, &picked) && picked >= 0) uiv.res = picked;
    // Oyunun ic cozunurlugu (ayar resolution) ve pencereye buyutme (upscale): oyun penceresi, onizleme ve botlar bunu kullanir.
    // Degisince tuval de o boyuta gecer.
    {
        static const char* games[] = {"Oyun: 1280 × 720", "Oyun: 960 × 540", "Oyun: 640 × 360", "Oyun: 1920 × 1080", "Oyun: 480 × 270"};
        static const char* values[] = {NULL, "960x540", "640x360", "1920x1080", "480x270"};
        static const int canvas[] = {0, 2, 3, 1, -1}; // ui_sizes sirasi
        static unsigned seen = 0xFFFFFFFFu;
        static int upnow;
        int gw = 1280, gh = 720, now = 0;
        (void)EdGameResolution(&gw, &gh);
        for (int i = 1; i < 5; ++i) {
            int a = 0, b = 0;
            (void)sscanf_s(values[i], "%dx%d", &a, &b);
            if (a == gw && b == gh) now = i;
        }
        static int seen_game = -1;
        if (seen_game != gw * 10000 + gh) { // proje acilinca ya da cozunurluk degisince tuval oyunun boyunda
            seen_game = gw * 10000 + gh;
            if (canvas[now] >= 0) uiv.res = canvas[now];
        }
        if (seen != ed_revision) {
            char up[16] = "";
            seen = ed_revision;
            upnow = EdSettingValue("upscale", up, sizeof(up)) && !strcmp(up, "integer");
        }
        picked = -1;
        if (ShFieldChoice(ShId("ui.gameres", 0), (ShRect){r.x + ShDp(158), r.y, ShDp(160), h}, "", games[now], games, 5, &picked) &&
            picked >= 0 && picked != now)
            UiStatus(EdSetSettingKey("resolution", values[picked]),
                     "Oyunun çözünürlüğü yazıldı (ayar resolution). Oyun penceresi, önizleme ve botlar bu boyutta.");
        static const char* ups[] = {"Büyütme: sığdır", "Büyütme: tam kat"};
        picked = -1;
        if (ShFieldChoice(ShId("ui.upscale", 0), (ShRect){r.x + ShDp(326), r.y, ShDp(150), h}, "", ups[upnow], ups, 2, &picked) &&
            picked >= 0 && picked != upnow)
            UiStatus(EdSetSettingKey("upscale", picked ? "integer" : NULL),
                     picked ? "Pencereye tam katla büyür: pikseller keskin, kenarda siyah pay kalabilir." : "Pencereye sığacak kadar büyür.");
    }
    if (r.w > ShDp(520))
    ShPvLine((ShRect){r.x + ShDp(484), r.y, r.w - ShDp(484), h}, 12, uiv.status[0] ? 0xE5C07B : t->dim,
             uiv.status[0] ? uiv.status
             : uiv.gallery ? "Oyunun bütün ekranları: birine tıkla, aç ve düzenle. Şablon olanlar tek düğmeyle projeye eklenir."
                           : "Öğeye tıkla, sürükle; boş yerden çerçeveyle çok öğe seç (Shift ekler). Ctrl+G grupla, Ctrl+C / V kopyala.");
    f32 top = r.y + h + ShDp(6), lw = fmaxf(ShDp(170), r.w * 0.2f), fw = fmaxf(ShDp(260), r.w * 0.36f);
    if (r.w - lw - fw - ShDp(12) < r.w * 0.3f) { // dar pencere: tuval en az %30
        f32 k = (r.w * 0.7f - ShDp(12)) / (lw + fw);
        lw *= k, fw *= k;
    }
    // Iki kenar da suruklenir: liste solda, ozellikler sagda; tuval ortada.
    lw = ShInnerSplit(8, (ShRect){r.x, top, r.w - fw - ShDp(6), r.y + r.h - top}, lw, ShDp(6), false);
    fw = ShInnerSplit(9, (ShRect){r.x + lw + ShDp(6), top, r.w - lw - ShDp(6), r.y + r.h - top}, fw, ShDp(6), true);
    UiList((ShRect){r.x, top, lw, r.y + r.h - top}, selected);
    ShRect canvas = {r.x + lw + ShDp(6), top, r.w - lw - fw - ShDp(12), r.y + r.h - top}, form = {r.x + r.w - fw, top, fw, r.y + r.h - top};
    if (uiv.gallery) // tum ekranlar: tuval ve ozellikler yerine kucuk resimli kartlar
        UiGallery((ShRect){canvas.x, top, canvas.w + fw + ShDp(6), canvas.h}, selected);
    else if (uiv.texts) {
        ShFieldsLive(true);
        UiTextsView((ShRect){canvas.x, top, canvas.w + fw + ShDp(6), canvas.h});
        ShFieldsLive(false);
    } else if (uiv.game) {
        ShFieldsLive(true);
        UiGameView((ShRect){canvas.x, top, canvas.w + fw + ShDp(6), canvas.h}, selected);
        ShFieldsLive(false);
    } else if (uiv.slot >= 0 || uiv.engine >= 0)
        UiSlotView(canvas, form, selected);
    else {
        UiCanvas(canvas);
        ShFieldsLive(true); // yazinca kaydolur
        UiForm(form);
        ShFieldsLive(false);
    }
    if (uiv.asset >= 0 && !uiv.gallery && *selected != uiv.asset) *selected = uiv.asset; // onizleme ekrani acar
    last_selected = *selected;
}
