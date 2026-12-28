// UI rolunun Eksikler 9 alanlari (ui_screen.c'den once cagrilir, sonra derlenir): secim (choice) duzenleyicisi, gostergenin
// gorunusu, izgara liste, onay sorusu, sayfa ve gorunme kosulu, akan yazi, haritanin katlari; ekranin arka sahnesi, acilisi ve
// acan tusu; oyunun arayuz ayarlari (olum ekrani, HUD'un davranisi, imlec, sesler, tercihler). Motor: screens.c, comfort.c.
static bool UiPut(const char* key, const char* value, const char* done) { // secili ogenin alani; true: panel bu karede biter
    UiStatus(EdUiSet(uiv.sel, key, value), done);
    return true;
}
static bool UiPutNumber(const char* key, int value, bool clear, const char* done) {
    char v[16] = "";
    if (!clear) snprintf(v, sizeof(v), "%d", value);
    return UiPut(key, v, done);
}
// Kucuk resimli gorsel satiri; secilince oge alanina yazilir.
static bool UiImageRow(AnRows* L, const char* id, const char* label, const char* now, const char* key, const char* hint) {
    static const char* items[UI_LIST];
    static char refs[UI_LIST][72];
    int picked = -1, n = LiContent(MAG_CONTENT_IMAGE, true, items, refs, UI_LIST);
    ShRect row = AnNext(L);
    row.h = ShDp(48);
    AnGrow(L, row.h - ShDp(26));
    L->last = row;
    if (AnShown(L, row) && ShFieldImage(ShId(id, 0), row, label, now[0] ? now : "(yok)", items, n, &picked))
        return UiPut(key, LiPicked(items, picked), "Görsel yazıldı.");
    AnHint(L, hint);
    return false;
}
// Acilip kapanan bolum; kapaliyken icinde yazili bir sey varsa "●" gosterir.
enum { UG_SEEN, UG_ASK, UG_LOOK, UG_GAME, UG_COUNT };
static bool ui_group[UG_COUNT];
static bool UiGroup(AnRows* L, int g, const char* title, bool used) {
    char label[96];
    snprintf(label, sizeof(label), "%s %s%s", ui_group[g] ? "▾" : "▸", title, used ? " ●" : "");
    if (AnBtn(L, "ui.group", g, label, false)) ui_group[g] = !ui_group[g];
    return ui_group[g];
}
// --- Deger ve eylemlerin okunur adlari --------------------------------------------------------------------------------
static void UiBindName(const char* b, char* out, size_t cap) {
    static const char* const fixed[][2] = {
        {"HEALTH", "Can"}, {"HEALTH.max", "Canın en çoğu"}, {"HEALTH.percent", "Can (yüzde)"}, {"STAMINA", "Dayanıklılık"},
        {"STAMINA.max", "Dayanıklılığın en çoğu"}, {"STAMINA.percent", "Dayanıklılık (yüzde)"}, {"BOSS", "Boss dövüşü sürüyor (0/1)"},
        {"BOSS.life", "Boss'un canı"}, {"BOSS.max", "Boss'un en çok canı"}, {"BOSS.percent", "Boss'un canı (yüzde)"},
        {"BOSS.phase", "Boss'un aşaması"}, {"SAVES", "Dolu kayıt sayısı"}, {"SELECTED", "Seçili eşya var (0/1)"},
        {"PLAYTIME", "Bütün oynanışların süresi (dakika)"},
        {"PAGE", "Açık sayfa"}, {"FLOOR", "Haritada açık kat"}, {"LANGUAGE", "Dil"}, {"TEXTSPEED", "Yazı hızı"},
        {"UISCALE", "Arayüz ölçeği"}, {"VOLUME.music", "Müzik sesi"}, {"VOLUME.effects", "Efekt sesi"},
        {"VOLUME.ambience", "Ortam sesi"}, {"VOLUME.ui", "Arayüz sesi"}, {"OPTION.shake", "Seçenek: ekran sarsıntısı"},
        {"OPTION.flash", "Seçenek: parlama"}, {"OPTION.hud", "Seçenek: göstergeler"}, {"OPTION.tips", "Seçenek: tuş istemleri"},
        {"OPTION.fullscreen", "Seçenek: tam ekran"}, {"OPTION.integer", "Seçenek: tam katla büyütme"},
        {"OPTION.auto", "Seçenek: yazı kendiliğinden ilerler"}, {"OPTION.skip", "Seçenek: okunmamış yazı da hızlı geçilir"},
        {"OPTION.timer", "Seçenek: süreli seçim"}, {"OPTION.voice", "Seçenek: konuşma sesi"}, {"OPTION.run", "Seçenek: koşu tuşu"},
        {"OPTION.rumble", "Seçenek: oyun kolu titreşimi"}, {"OPTION.captions", "Seçenek: ses altyazısı"},
        {"OPTION.color", "Seçenek: renk körlüğü"}, {"OPTION.contrast", "Seçenek: yüksek karşıtlık"}, {"OPTION.marks", "Seçenek: işaretler"},
        {"AWARDS", "Kazanılan başarım sayısı"}, {"AWARDS.max", "Başarımların hepsi (sayı)"}};
    for (int i = 0; i < (int)(sizeof(fixed) / sizeof(*fixed)); ++i)
        if (!strcmp(b, fixed[i][0])) {
            strcpy_s(out, cap, fixed[i][1]);
            return;
        }
    if (!strncmp(b, "GAME.", 5)) snprintf(out, cap, "Oyun değeri: %s", b + 5);
    else if (!strncmp(b, "ITEM.", 5)) snprintf(out, cap, "Eşyanın adedi: %s", strncmp(b + 5, "item.", 5) ? b + 5 : b + 10);
    else if (!strncmp(b, "STAT.", 5)) snprintf(out, cap, "Stat: %s", b + 5);
    else if (!strncmp(b, "COUNT.", 6)) {
        const int c = MagCountByName(b + 6);
        snprintf(out, cap, "Sayaç: %s", c >= 0 ? ed_count_labels[c] : b + 6);
    } else if (!strncmp(b, "ROOM.", 5) || !strncmp(b, "VISITED.", 8) || !strncmp(b, "QUEST.", 6) || !strncmp(b, "REGION", 6)) {
        ShCondLabel(b, out, cap);
    } else if (!strncmp(b, "ABILITY.", 8)) {
        const char* dot = strchr(b + 8, '.');
        snprintf(out, cap, "Yetenek: %.*s%s", dot ? (int)(dot - b - 8) : 60, b + 8,
                 !dot ? " (hazır olma)" : !strcmp(dot, ".charges") ? " (hak)" : " (kalan sn)");
    } else
        strncpy_s(out, cap, b, _TRUNCATE);
}
static void UiActionName(const char* a, char* out, size_t cap) {
    static const char* const fixed[][2] = {
        {"close", "Bu ekranı kapat"}, {"back", "Geri dön"}, {"restart", "Oyunu baştan başlat"}, {"quit", "Oyundan çık"},
        {"load:last", "Son kayıttan devam et"}, {"save:selected", "Seçili yuvaya kaydet"}, {"load:selected", "Seçili yuvayı yükle"},
        {"read:selected", "Seçili belgeyi oku"}, {"combine:selected", "Seçili eşyayı birleştir"}, {"page:next", "Sonraki sayfa"},
        {"page:prev", "Önceki sayfa"}, {"floor:next", "Haritada üst kat"}, {"floor:prev", "Haritada alt kat"},
        {"keys:reset", "Tuşları varsayılana döndür"}, {"history", "Konuşma geçmişini aç"}};
    for (int i = 0; i < (int)(sizeof(fixed) / sizeof(*fixed)); ++i)
        if (!strcmp(a, fixed[i][0])) {
            strcpy_s(out, cap, fixed[i][1]);
            return;
        }
    if (!strncmp(a, "open:@", 6)) {
        char name[96];
        ShFriendlyName(a + 6, name, sizeof(name));
        snprintf(out, cap, "Ekran aç: %s", name);
    } else if (!strncmp(a, "event:", 6)) snprintf(out, cap, "Olay çalıştır: %s", a + 6);
    else if (!strncmp(a, "page:", 5)) snprintf(out, cap, "Sayfa aç: %s", a + 5);
    else if (!strncmp(a, "save:", 5)) snprintf(out, cap, "%s. yuvaya kaydet", a + 5);
    else if (!strncmp(a, "load:", 5)) snprintf(out, cap, "%s. yuvayı yükle", a + 5);
    else if (!strncmp(a, "language:", 9)) snprintf(out, cap, "Dili değiştir: %s", a + 9);
    else strncpy_s(out, cap, a[0] ? a : "(hiçbir şey)", _TRUNCATE);
}
// Okunur adlarla secici: secilen degerin kendisi values'ta. Donus: secilen sira ya da -1.
static int UiNicePick(AnRows* L, const char* id, const char* label, const char* now, const char* const* values, int n,
                      void (*name)(const char*, char*, size_t)) {
    static char shown[UI_LIST][96];
    static const char* items[UI_LIST];
    char mine[96];
    int picked = -1;
    if (n > UI_LIST) n = UI_LIST;
    if (!L->closed && AnShown(L, (ShRect){L->area.x, L->y - L->scroll, L->area.w, L->h}))
        for (int i = 0; i < n; ++i) name(values[i], shown[i], sizeof(shown[i])), items[i] = shown[i];
    name(now, mine, sizeof(mine));
    return AnPick(L, id, 0, label, now[0] ? mine : "(seç)", items, n, &picked) && picked >= 0 ? picked : -1;
}
// --- Secim (choice) ---------------------------------------------------------------------------------------------------
enum { UI_PARTS = 12 };
static int UiSplit(const char* list, char out[UI_PARTS][160]) {
    int n = MagScreenPartOf(list, -1, NULL, 0);
    if (n > UI_PARTS) n = UI_PARTS;
    for (int i = 0; i < n; ++i) (void)MagScreenPartOf(list, i, out[i], 160);
    return n;
}
static bool UiJoin(char parts[UI_PARTS][160], int n, char* out, size_t cap) {
    size_t at = 0;
    out[0] = 0;
    for (int i = 0; i < n; ++i) {
        for (char* c = parts[i]; *c; ++c)
            if (*c == '|') *c = '/';
        if (at + strlen(parts[i]) + 2 > cap) return false;
        at += (size_t)snprintf(out + at, cap - at, "%s%s", i ? "|" : "", parts[i]);
    }
    return true;
}
static bool UiChoiceWrite(const char* bind, const char* text, char names[UI_PARTS][160], char values[UI_PARTS][160], int n) {
    static MagScreenDef w;
    char options[400], own[400];
    if (!UiJoin(names, n, options, sizeof(options)) || !UiJoin(values, n, own, sizeof(own)) || strlen(options) >= 160 || strlen(own) >= 96)
        return EdFail("Seçenekler çok uzun (hepsi birlikte en çok 159 harf).");
    if (!EdUiBegin(&w) || uiv.sel < 0 || uiv.sel >= w.count) return false;
    MagScreenItem* it = &w.item[uiv.sel];
    if (bind) strcpy_s(it->bind, sizeof(it->bind), bind);
    if (text) strcpy_s(it->text, sizeof(it->text), text);
    strcpy_s(it->options, sizeof(it->options), options);
    strcpy_s(it->values, sizeof(it->values), own);
    return EdUiCommit(&w);
}
static const struct {
    const char *label, *text, *bind, *options, *values;
} ui_choices[] = {
    {"Dil", "Dil", "LANGUAGE", "Türkçe|English", "tr|en"},
    {"Ekran sarsıntısı", "Sarsıntı", "OPTION.shake", "Kapalı|Az|Tam", "0|50|100"},
    {"Parlama ve ışık çakması", "Parlama", "OPTION.flash", "Kapalı|Az|Tam", "0|50|100"},
    {"Göstergeler (HUD)", "Göstergeler", "OPTION.hud", "Hep görünür|Gerektiğinde|Gizli", "0|1|2"},
    {"Tuş istemleri", "Tuş istemleri", "OPTION.tips", "Kapalı|Açık", "0|1"},
    {"Tam ekran", "Ekran", "OPTION.fullscreen", "Pencere|Tam ekran", "0|1"},
    {"Tam katla büyütme", "Büyütme", "OPTION.integer", "Sığdır|Tam kat", "0|1"},
    {"Konuşma kendiliğinden ilerler", "Kendiliğinden ilerle", "OPTION.auto", "Kapalı|Yavaş|Orta|Hızlı", "0|1|2|3"},
    {"Hızlı geçme (okunmamış yazı da)", "Hızlı geç", "OPTION.skip", "Okunanları|Hepsini", "0|1"},
    {"Süreli seçim", "Seçim süresi", "OPTION.timer", "Normal|İki kat|Süresiz", "0|1|2"},
    {"Koşu tuşu", "Koşu", "OPTION.run", "Basılı tut|Aç / kapa", "0|1"},
    {"Oyun kolu titreşimi", "Titreşim", "OPTION.rumble", "Kapalı|Az|Tam", "0|50|100"},
    {"Ses altyazısı", "Ses altyazısı", "OPTION.captions", "Kapalı|Açık", "0|1"},
    {"Renk körlüğü", "Renk görme", "OPTION.color", "Olağan|Kırmızı zayıf|Yeşil zayıf|Mavi zayıf", "0|1|2|3"},
    {"Yüksek karşıtlık", "Yüksek karşıtlık", "OPTION.contrast", "Kapalı|Açık", "0|1"},
    {"İşaretler (kullanılabilir şeyler)", "İşaretler", "OPTION.marks", "Kapalı|Açık", "0|1"},
    {"Yazı hızı", "Yazı hızı", "TEXTSPEED", "Yavaş|Orta|Hızlı|Anında", "20|40|80|0"},
    {"Zorluk (oyun değeri zorluk)", "Zorluk", "GAME.zorluk", "Kolay|Orta|Zor", "1|2|3"},
};
enum { UI_CHOICES = sizeof(ui_choices) / sizeof(ui_choices[0]) };
static bool UiChoiceForm(AnRows* L, const MagScreenItem* it) {
    static const char* names[UI_CHOICES];
    static const char* items[UI_LIST];
    static char refs[UI_LIST][72], name[UI_PARTS][160], value[UI_PARTS][160];
    int picked = -1;
    const char* now = "(kendi seçimim)";
    for (int k = 0; k < UI_CHOICES; ++k) {
        names[k] = ui_choices[k].label;
        if (!strcmp(it->bind, ui_choices[k].bind)) now = ui_choices[k].label;
    }
    AnHead(L, "SEÇİM");
    if (AnPick(L, "ui.choice", 0, "Neyi değiştirir", now, names, UI_CHOICES, &picked) && picked >= 0) {
        bool ok = strncmp(ui_choices[picked].bind, "GAME.", 5) || MagGameValueId(ui_choices[picked].bind + 5) >= 0 ||
                  EdAddGameName(ui_choices[picked].bind + 5, false);
        (void)UiSplit(ui_choices[picked].options, name);
        const int n = UiSplit(ui_choices[picked].values, value);
        UiStatus(ok && UiChoiceWrite(ui_choices[picked].bind, ui_choices[picked].text, name, value, n), "Seçim hazır: yazıları istersen değiştir.");
        return true;
    }
    AnHint(L, "Hazır seçimler tek tıkla kurulur: ne değiştirdiği, yazıları ve karşılıkları birlikte gelir.");
    int n = UiBinds(items, refs, UI_LIST);
    if (n < UI_LIST) items[n++] = "LANGUAGE";
    char bind[64];
    strcpy_s(bind, sizeof(bind), it->bind);
    ShRect row = AnNext(L);
    if (AnFieldRow(L, row, ShId("ui.bind", 0)) && ShFieldTextList(ShId("ui.bind", 0), row, "Yazdığı değer", bind, sizeof(bind), items, n))
        return UiPut("bind", bind, "Bağ yazıldı.");
    AnHint(L, "Seçilen karşılık bu değere yazılır: GAME.x (oyun değeri), OPTION.x (oyuncu seçeneği), LANGUAGE (dil).");
    n = UiSplit(it->options, name);
    const int have = UiSplit(it->values, value);
    if (!have)
        for (int i = 0; i < n; ++i) snprintf(value[i], sizeof(value[i]), "%d", i);
    for (int i = 0; i < n; ++i) {
        ShRect r = AnNext(L);
        const f32 right = floorf(r.w * 0.32f);
        char label[32];
        snprintf(label, sizeof(label), "%d. seçenek", i + 1);
        const ShRect a = {r.x, r.y, r.w - right - ShDp(4), r.h}, b = {r.x + r.w - right, r.y, right, r.h};
        bool changed = false;
        if (AnFieldRow(L, a, ShId("ui.optname", i)) && ShFieldText(ShId("ui.optname", i), a, label, name[i], 80)) changed = true;
        if (AnFieldRow(L, b, ShId("ui.optvalue", i)) && ShFieldText(ShId("ui.optvalue", i), b, "=", value[i], 24)) changed = true;
        AnHint(L, "Solda oyuncunun gördüğü yazı, sağda seçilince yazılan karşılık. Yazıyı boşaltırsan seçenek silinir.");
        if (!changed) continue;
        if (!name[i][0]) {
            if (n < 2) {
                (void)EdFail("En az bir seçenek kalmalı.");
                UiStatus(false, "");
                return true;
            }
            for (int k = i; k + 1 < n; ++k) strcpy_s(name[k], 160, name[k + 1]), strcpy_s(value[k], 160, value[k + 1]);
            --n;
        }
        UiStatus(UiChoiceWrite(NULL, NULL, name, value, n), "Seçenek yazıldı.");
        return true;
    }
    if (n < UI_PARTS && AnBtn(L, "ui.optadd", 0, "+ Seçenek ekle", false)) {
        snprintf(name[n], sizeof(name[n]), "Seçenek %d", n + 1);
        snprintf(value[n], sizeof(value[n]), "%d", n);
        UiStatus(UiChoiceWrite(NULL, NULL, name, value, n + 1), "Seçenek eklendi.");
        return true;
    }
    return false;
}
// --- Gosterge ---------------------------------------------------------------------------------------------------------
static bool UiGaugeForm(AnRows* L, const MagScreenItem* it) {
    static const char* const looks[5] = {"Yazının altında çizgi", "Dolu kutu", "Yan yana simgeler", "Saat gibi dolan", "Kare kare resim"};
    static const char* const words[5] = {"line", "full", "dots", "clock", "frames"};
    static const int values[5] = {SG_LINE, SG_FULL, SG_DOTS, SG_CLOCK, SG_FRAMES};
    static const char* const dirs[4] = {"Soldan sağa", "Sağdan sola", "Aşağıdan yukarı", "Yukarıdan aşağı"};
    int picked = -1, look = 0;
    for (int k = 0; k < 5; ++k)
        if (it->look == values[k]) look = k;
    AnHead(L, "GÖSTERGENİN GÖRÜNÜŞÜ");
    if (AnPick(L, "ui.glook", 0, "Biçim", looks[look], looks, 5, &picked) && picked >= 0 && picked != look) {
        static MagScreenDef w;
        bool ok = EdUiBegin(&w);
        if (ok && picked == 4 && !w.item[uiv.sel].image[0]) { // resim zorunlu: projedeki ilk gorsel, sonra degistirilir
            for (int a = 0; a < ed.project.count && !w.item[uiv.sel].image[0]; ++a)
                if (ed.project.entries[a].type == MAG_CONTENT_IMAGE)
                    snprintf(w.item[uiv.sel].image, sizeof(w.item[uiv.sel].image), "@%s", ed.project.entries[a].id);
            if (!w.item[uiv.sel].image[0]) ok = EdFail("Kare kare gösterge için projede bir görsel gerekli.");
            if (!w.item[uiv.sel].frames) w.item[uiv.sel].frames = 4;
        }
        UiStatus(ok && ExScreenSetOn(&w, uiv.sel, "look", words[picked]) && EdUiCommit(&w), "Göstergenin biçimi yazıldı.");
        return true;
    }
    AnHint(L, "Simgeler: kalpler gibi. Saat: yetenek beklemesi gibi. Kare kare: yan yana kareleri olan bir resim, değer azaldıkça ilerler.");
    { // en cok: sayi yerine bir deger
        static const char* items[80];
        static char refs[80][72];
        int n = 0;
        items[n++] = "(sayı)", items[n++] = "HEALTH.max", items[n++] = "STAMINA.max", items[n++] = "BOSS.max";
        for (int i = 0; i < ed.project.stat_count && n < 80; ++i)
            snprintf(refs[n], 72, "STAT.%s", ed.project.stats[i].name), items[n] = refs[n], ++n;
        if (AnPick(L, "ui.maxbind", 0, "En çok (değerden)", it->max_bind[0] ? it->max_bind : "(sayı)", items, n, &picked) && picked >= 0)
            return UiPut("max", picked ? items[picked] : "100", "Yazıldı.");
        AnHint(L, "Can en çoğu oyunda büyüyorsa HEALTH.max seç: gösterge kendiliğinden uyar. (sayı): yukarıdaki En çok kullanılır.");
    }
    if (look == 4) {
        if (UiImageRow(L, "ui.gimage", "Kareler", it->image, "image", "Aynı boyda kareleri yan yana olan resim; ilk kare dolu hâli.")) return true;
        int frames = it->frames ? it->frames : 1;
        if (AnNum(L, "ui.gframes", 0, "Kare sayısı", &frames, 1, 64, 1) && frames != it->frames) return UiPutNumber("frames", frames, false, "Yazıldı.");
        return false;
    }
    if (look) {
        if (look != 3 && AnPick(L, "ui.gdir", 0, "Dolduğu yön", dirs[it->dir & 3], dirs, 4, &picked) && picked >= 0) return UiPut("dir", ed_screen_dirs[picked], "Yön yazıldı.");
        if (look != 3) {
            int notches = it->notches;
            if (AnNum(L, "ui.gnotch", 0, look == 2 ? "Simge sayısı" : "Bölme sayısı (0: yok)", &notches, 0, 60, 1) && notches != it->notches)
                return UiPutNumber("notches", notches, !notches, "Yazıldı.");
        }
        if (UiImageRow(L, "ui.gimage", look == 2 ? "Boş simge" : "Çerçeve resmi", it->image, "image", look == 2 ? "Dolmamış simgenin resmi." : "Çubuğun arkasına çizilen resim: köşeleri bozulmaz.") ||
            UiImageRow(L, "ui.gfill", look == 2 ? "Dolu simge" : "Dolu hâlinin resmi", it->fill_image, "fill_image", "Dolu kısım düz renk yerine bu resimden kesilir."))
            return true;
    }
    int pulse = it->pulse;
    if (AnNum(L, "ui.gpulse", 0, "Azalınca yanıp söner (%)", &pulse, 0, 100, 5) && pulse != it->pulse) return UiPutNumber("pulse", pulse, !pulse, "Yazıldı.");
    AnHint(L, "Değer bu yüzdenin altına inince gösterge yanıp söner. 0: sönmez. Oyuncu parlamayı kapattıysa hafifler.");
    if (look == 0 || look == 1) {
        bool ghost = it->ghost != 0;
        if (AnTog(L, "ui.gghost", 0, "Azalırken iz bırakır", &ghost)) return UiPut("ghost", ghost ? "F0E0A0" : "", "Yazıldı.");
        AnHint(L, "Can azalınca eski yeri kısa süre başka renkte kalır, sonra kayar. Yalnız HUD'da.");
        if (it->ghost && UiItemColor(L, ShId("ui.icolor", 24), "ghost", "İzin rengi", it->ghost, 0xF0E0A0, "Azalan kısmın rengi.")) return true;
    }
    return false;
}
// --- Liste: suzgec, izgara --------------------------------------------------------------------------------------------
static bool UiListLook(AnRows* L, const MagScreenItem* it) {
    int picked = -1;
    if (!strcmp(it->source, "inventory")) {
        static const char* const words[7] = {"", "general", "key", "consumable", "quest", "document", "weapon"};
        static const char* const labels[7] = {"Hepsi", "Genel eşyalar", "Anahtarlar", "Tüketilenler", "Görev eşyaları", "Belgeler", "Silahlar"};
        int now = 0;
        for (int k = 1; k < 7; ++k)
            if (!strcmp(it->filter, words[k])) now = k;
        if (AnPick(L, "ui.filter", 0, "Yalnız şunlar", labels[now], labels, 7, &picked) && picked >= 0) return UiPut("filter", words[picked], "Süzgeç yazıldı.");
        AnHint(L, "Çantanın bir bölümü: sekmeli çantada her sayfaya bir liste koy (sayfa: aşağıda Görünme).");
    }
    const bool pictures = !strcmp(it->source, "inventory") || !strcmp(it->source, "saves");
    static const char* const looks[4] = {"Satırlar", "Zeminsiz satırlar", "Resimli satırlar", "Izgara"};
    const int look = it->cols ? 3 : it->look == SL_PICTURE ? 2 : it->look == SL_HIDDEN ? 1 : 0;
    if (AnPick(L, "ui.llook", 0, "Dizilişi", looks[look], looks, pictures ? 4 : 2, &picked) && picked >= 0 && picked != look) {
        static MagScreenDef w;
        bool ok = EdUiBegin(&w);
        if (ok) {
            MagScreenItem* to = &w.item[uiv.sel];
            to->look = picked == 1 ? SL_HIDDEN : picked == 2 ? SL_PICTURE : 0;
            to->cols = picked == 3 ? 5 : 0;
            if (picked != 3) to->cell[0] = 0;
        }
        UiStatus(ok && EdUiCommit(&w), picked == 3 ? "Izgara: sütun sayısını ve hücre resmini aşağıda değiştir." : "Yazıldı.");
        return true;
    }
    AnHint(L, "Izgara: eşyalar kutucuklarda resimleriyle durur, adedi köşede yazar. Oklarla dört yöne gezilir.");
    if (it->cols) {
        int cols = it->cols;
        if (AnNum(L, "ui.cols", 0, "Sütun", &cols, 1, 16, 1) && cols != it->cols) return UiPutNumber("cols", cols, false, "Yazıldı.");
        if (UiImageRow(L, "ui.cell", "Hücre resmi", it->cell, "cell", "Her kutucuğun zemini. Boşsa düz renk.")) return true;
    }
    return false;
}
// --- Onay, sekme ve isaret resimleri (dugme, liste) -------------------------------------------------------------------
static bool UiAskForm(AnRows* L, const MagScreenItem* it) {
    if (!UiGroup(L, UG_ASK, "Önce sor", it->confirm[0] != 0)) return false;
    char ask[120], yes[32], no[32];
    strcpy_s(ask, sizeof(ask), it->confirm);
    if (AnTxt(L, "ui.confirm", 0, "Onay sorusu", ask, sizeof(ask))) return UiPut("confirm", ask, ask[0] ? "Basınca önce bu soru çıkar." : "Artık sormaz.");
    AnHint(L, "Doluysa basınca önce bu soru çıkar; oyuncu onaylarsa iş yapılır. Kaydetmede yalnız dolu yuvada sorar. Boş: sormaz.");
    if (!it->confirm[0]) return false;
    strcpy_s(yes, sizeof(yes), it->yes[0] ? it->yes : UiMsgNow(MSG_CONFIRM_YES));
    if (AnTxt(L, "ui.yes", 0, "Onay düğmesi", yes, sizeof(yes))) return UiPut("yes", strcmp(yes, UiMsgNow(MSG_CONFIRM_YES)) ? yes : "", "Yazıldı.");
    strcpy_s(no, sizeof(no), it->no[0] ? it->no : UiMsgNow(MSG_CONFIRM_NO));
    if (AnTxt(L, "ui.no", 0, "Vazgeçme düğmesi", no, sizeof(no))) return UiPut("no", strcmp(no, UiMsgNow(MSG_CONFIRM_NO)) ? no : "", "Yazıldı.");
    AnHint(L, "Kutunun yeri ve renkleri: Motorun çizdikleri > Onay kutusu.");
    return false;
}
static bool UiButtonPictures(AnRows* L, const MagScreenItem* it) {
    if (!UiGroup(L, UG_LOOK, "Seçili hâlinin resmi", it->active[0] || it->marker[0])) return false;
    return UiImageRow(L, "ui.active", "Seçiliyken", it->active, "active", "Üstüne gelinince ya da sekmesi açıkken kutunun yerine çizilen resim.") ||
           UiImageRow(L, "ui.marker", "Yanındaki işaret", it->marker, "marker", "Seçiliyken yazının solunda duran küçük resim (ok, çiçek...).");
}
// --- Gorunme: sayfa, kosul, ipucu -------------------------------------------------------------------------------------
static bool UiSeenForm(AnRows* L, const MagScreenDef* d, const MagScreenItem* it) {
    if (!UiGroup(L, UG_SEEN, "Görünme: sayfa, koşul, ipucu", it->page || it->show[0] || it->enable[0] || it->tip[0])) return false;
    int page = it->page;
    if (AnNum(L, "ui.page", 0, "Sayfa (0: hepsinde)", &page, 0, 20, 1) && page != it->page) {
        if (page) uiv.page = page;
        return UiPutNumber("page", page, !page, page ? "Yalnız bu sayfada görünür." : "Her sayfada görünür.");
    }
    AnHint(L, "Sekmeli ekran: öğeler sayfalara dağılır, bir düğmenin işi \"Sayfa aç: 2\" olur. Tuvalin üstündeki numaralar sayfaları gezer.");
    char v[64];
    strcpy_s(v, sizeof(v), it->show);
    if (AnCond(L, "ui.show", 0, "Şu olunca görünür", v, sizeof(v))) return UiPut("show", v, v[0] ? "Koşul yazıldı." : "Her zaman görünür.");
    if (MagScreenFocusable(it) || it->kind == SC_LIST) {
        strcpy_s(v, sizeof(v), it->enable);
        if (AnCond(L, "ui.enable", 0, "Şu olunca basılır", v, sizeof(v))) return UiPut("enable", v, v[0] ? "Koşul yazıldı." : "Her zaman basılır.");
        AnHint(L, "Koşul tutmazsa öğe soluk görünür ve seçilemez. Örnek: \"Kayıt dosyası\" varsa \"Devam et\" basılır.");
        char tip[96];
        strcpy_s(tip, sizeof(tip), it->tip);
        if (AnTxt(L, "ui.tip", 0, "İpucu", tip, sizeof(tip))) return UiPut("tip", tip, "İpucu yazıldı.");
        bool shown = false;
        for (int k = 0; k < d->count; ++k) shown = shown || strstr(d->item[k].text, "{TIP}");
        AnHint(L, "Bu öğe seçiliyken ekrandaki {TIP} yazısının yerinde görünür.");
        if (it->tip[0] && !shown) {
            if (AnBtn(L, "ui.tipadd", 0, "İpucunu gösteren yazı ekle", false)) {
                int k = EdUiAdd(SC_TEXT, -1);
                static MagScreenDef w;
                bool ok = k >= 0 && EdUiBegin(&w);
                if (ok) {
                    MagScreenItem* to = &w.item[k];
                    strcpy_s(to->text, sizeof(to->text), "{TIP}");
                    to->anchor = 7, to->x = 0, to->y = -24, to->w = 800, to->h = 32, to->align = 1;
                }
                UiStatus(ok && EdUiCommit(&w), "Ekranın altına ipucu yazısı eklendi.");
                return true;
            }
        }
    }
    return false;
}
// --- Akan yazi, harita ------------------------------------------------------------------------------------------------
static bool UiRollForm(AnRows* L, const MagScreenItem* it) {
    static const char* items[UI_LIST];
    static char refs[UI_LIST][72];
    int picked = -1, n = 0;
    AnHead(L, "AKAN YAZI");
    items[n++] = "(yukarıdaki yazı)";
    for (int a = 0; a < ed.project.count && n < UI_LIST; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_ITEM) snprintf(refs[n], 72, "@%s", ed.project.entries[a].id), items[n] = refs[n], ++n;
    if (AnPick(L, "ui.rollsource", 0, "Yazının kaynağı", it->source[0] ? it->source : items[0], items, n, &picked) && picked >= 0)
        return UiPut("source", picked ? items[picked] : "", "Kaynak yazıldı.");
    AnHint(L, "Uzun jenerik için bir belge eşyası seç: sayfaları (Senarist > Belgeler) sırayla akar. \"* \" ile başlayan satır başlık olur.");
    int speed = it->speed ? it->speed : 40;
    if (AnNum(L, "ui.speed", 0, "Hız (piksel/sn)", &speed, 5, 1000, 5) && speed != it->speed) return UiPutNumber("speed", speed, false, "Yazıldı.");
    AnHint(L, "Oyuncu etkileşim tuşuna basılı tutunca hızlanır.");
    return false;
}
static bool UiMapFloors(AnRows* L, const MagScreenItem* it) {
    char v[160];
    strcpy_s(v, sizeof(v), it->options);
    if (AnTxt(L, "ui.floors", 0, "Katların adları (| ile)", v, sizeof(v))) return UiPut("floors", v, "Katlar yazıldı.");
    AnHint(L, "Aşağıdan yukarı: Bodrum|Zemin|Üst kat. Odanın katı: Seviye > oda > Haritadaki yeri. Kat değiştiren düğme: \"Haritada üst kat\"; adı {FLOOR.name}.");
    return UiImageRow(L, "ui.mapmarker", "Oyuncunun işareti", it->marker, "marker", "Oyuncunun bulunduğu odada çizilen küçük resim. Boşsa yalnız renk.");
}
// --- Ekranin kendisi --------------------------------------------------------------------------------------------------
// Tusla acilan ekranlar: ayar open_<tus> @ui.x. Dosya yalniz belge degisince okunur.
static struct {
    unsigned revision;
    int count;
    struct {
        int key;
        char name[24], ref[64];
    } row[MAG_OPEN_KEYS];
} ui_open = {0xFFFFFFFFu};
static void UiKeyWord(int key, char* out, size_t cap) { // dosyadaki yazimi: right_mouse
    strcpy_s(out, cap, mag_key_names[key]);
    for (char* c = out; *c; ++c) *c = *c == ' ' ? '_' : (char)(*c >= 'A' && *c <= 'Z' ? *c + 32 : *c);
}
// Oyun kolunun dugmeleri (gamepad.c): her dugmeye oyunun bir isi, yetenegi ya da bir tus.
static bool UiPadRows(AnRows* L) {
    static const char* const labels[MAG_PAD_UP] = {"A (alt düğme)", "B (sağ düğme)", "X (sol düğme)", "Y (üst düğme)", "LB (sol omuz)", "RB (sağ omuz)",
                                                   "LT (sol tetik)", "RT (sağ tetik)", "BACK", "START", "Sol çubuğa basınca", "Sağ çubuğa basınca"};
    static const char* const words[] = {"none", "use", "attack", "dodge", "run", "menu"};
    static const char* const names[] = {"(boş)", "Kullan / konuş", "Saldır", "Kaçın", "Koş", "Menü"};
    static const char* items[6 + MAG_ABILITY_LIMIT + KEY_COUNT];
    static char own[MAG_ABILITY_LIMIT + KEY_COUNT][72], word[6 + MAG_ABILITY_LIMIT + KEY_COUNT][48];
    char now[80], key[24];
    int picked = -1, n = 0;
    bool on = !EdSettingValue("gamepad", now, sizeof(now)) || strcmp(now, "false");
    const bool turned = AnPick(L, "ug.pad", 0, "Oyun kolu", on ? "Kullanılır" : "Kapalı", (const char* const[]){"Kapalı", "Kullanılır"}, 2, &picked) && picked >= 0;
    AnHint(L, "Xbox kolu ve onu taklit eden kollar takılınca çalışır. Sol çubuk yürütür, ekranlarda A seçer, B geri döner. Tuş istemleri kolun düğmesini yazar.");
    if (turned) {
        UiStatus(EdSetSettingKey("gamepad", picked ? NULL : "false"), "Ayar dosyasına yazıldı.");
        return true;
    }
    if (!on) return false;
    for (int i = 0; i < 6; ++i, ++n) items[n] = names[i], strcpy_s(word[n], 48, words[i]);
    for (int i = 0; i < ed.project.ability_count; ++i, ++n) {
        char pretty[64];
        MagPretty(ed.project.abilities[i].name, pretty, sizeof(pretty));
        snprintf(own[i], sizeof(own[i]), "Yetenek: %s", pretty);
        strcpy_s(word[n], 48, ed.project.abilities[i].name);
        items[n] = own[i];
    }
    const int abilities = ed.project.ability_count;
    for (int k = 0; k < KEY_COUNT; ++k, ++n) {
        snprintf(own[abilities + k], sizeof(own[0]), "Tuş: %s", mag_key_names[k]);
        UiKeyWord(k, word[n], 48);
        items[n] = own[abilities + k];
    }
    for (int b = 0; b < MAG_PAD_UP; ++b) {
        snprintf(key, sizeof(key), "pad_%s", mag_pad_names[b]);
        if (!EdSettingValue(key, now, sizeof(now))) strcpy_s(now, sizeof(now), mag_pad_defaults[b]);
        if (!strncmp(now, "ability", 7) && now[7] >= '1' && now[7] <= '8' && !now[8]) { // varsayilan: projenin ilk yetenekleri
            const int a = now[7] - '1';
            strcpy_s(now, sizeof(now), a < abilities ? ed.project.abilities[a].name : "none");
        }
        const char* shown = now;
        for (int i = 0; i < n; ++i)
            if (!_stricmp(word[i], now)) {
                shown = items[i];
                break;
            }
        if (!AnPick(L, "ug.padkey", b, labels[b], shown, items, n, &picked) || picked < 0) continue;
        UiStatus(EdSetSettingKey(key, !strcmp(word[picked], mag_pad_defaults[b]) ? NULL : word[picked]), "Ayar dosyasına yazıldı.");
        return true;
    }
    AnHint(L, "Yön düğmeleri sol çubuk gibi yürütür; sağ çubuk nişan alır.");
    return false;
}
static bool UiKeyOpens(int key) { // ekran acabilir mi: yurume, etkilesim, saldiri ve menu tuslari disinda
    static const int no[] = {KEY_W, KEY_A, KEY_S, KEY_D, KEY_P, KEY_SPACE, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_ESCAPE, KEY_SHIFT, KEY_E, KEY_MOUSE_LEFT, KEY_ENTER, KEY_M};
    for (int i = 0; i < (int)(sizeof(no) / sizeof(*no)); ++i)
        if (key == no[i]) return false;
    return key < KEY_COUNT - 1;
}
static void UiOpenRefresh(void) {
    if (ui_open.revision == ed_revision) return;
    ui_open.revision = ed_revision, ui_open.count = 0;
    for (int k = 0; k < KEY_COUNT && ui_open.count < MAG_OPEN_KEYS; ++k) {
        char word[24], key[40], value[96];
        UiKeyWord(k, word, sizeof(word));
        snprintf(key, sizeof(key), "open_%s", word);
        if (!EdSettingValue(key, value, sizeof(value)) || strlen(value) >= 64) continue;
        ui_open.row[ui_open.count].key = k;
        strcpy_s(ui_open.row[ui_open.count].name, sizeof(ui_open.row[0].name), word);
        strcpy_s(ui_open.row[ui_open.count++].ref, 64, value);
    }
}
static int UiFreeKeys(const char* items[], int ids[], int cap) {
    int n = 0;
    UiOpenRefresh();
    for (int k = 0; k < KEY_COUNT && n < cap; ++k) {
        bool used = !UiKeyOpens(k);
        for (int i = 0; i < ui_open.count; ++i) used = used || ui_open.row[i].key == k;
        if (!used) items[n] = mag_key_names[k], ids[n++] = k;
    }
    return n;
}
static bool UiSetOpenKey(int key, const char* ref) {
    char word[24], name[40];
    UiKeyWord(key, word, sizeof(word));
    snprintf(name, sizeof(name), "open_%s", word);
    return EdSetSettingKey(name, ref);
}
static bool UiScreenMore(AnRows* L, const MagScreenDef* d) {
    int picked = -1;
    UiOpenRefresh();
    { // acan tus
        static const char* items[KEY_COUNT + 1];
        int ids[KEY_COUNT + 1], mine = -1;
        char ref[80];
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[uiv.asset].id);
        for (int i = 0; i < ui_open.count; ++i)
            if (!strcmp(ui_open.row[i].ref, ref)) mine = i;
        items[0] = "(yok)";
        const int n = 1 + UiFreeKeys(items + 1, ids + 1, KEY_COUNT);
        if (AnPick(L, "ui.openkey", 0, "Oyunda açan tuş", mine >= 0 ? mag_key_names[ui_open.row[mine].key] : "(yok)", items, n, &picked) && picked >= 0) {
            bool ok = mine < 0 || UiSetOpenKey(ui_open.row[mine].key, NULL);
            if (ok && picked) ok = (mine >= 0 || ui_open.count < MAG_OPEN_KEYS) ? UiSetOpenKey(ids[picked], ref) : EdFail("En çok 8 tuş ekran açar.");
            UiStatus(ok, picked ? "Oyunda bu tuş ekranı açar; aynı tuş kapatır." : "Tuş kaldırıldı.");
            return true;
        }
        AnHint(L, "Oyun sırasında bu tuşa basınca ekran açılır (kod gerekmez). Örnek: I çanta, J defter.");
    }
    { // acilis
        static const char* const kinds[3] = {"Hemen", "Belirerek", "Aşağıdan gelerek"};
        static const char* const words[3] = {"", "fade", "rise"};
        char v[32];
        if (AnPick(L, "ui.enter", 0, "Açılışı", kinds[d->enter], kinds, 3, &picked) && picked >= 0 && picked != d->enter) {
            snprintf(v, sizeof(v), "%s %d", words[picked], d->enter_ms ? d->enter_ms : 250);
            UiStatus(EdUiTheme("enter", picked ? v : ""), "Açılış yazıldı.");
            return true;
        }
        int ms = d->enter_ms;
        if (d->enter && AnNum(L, "ui.enterms", 0, "Açılış süresi (ms)", &ms, 50, 3000, 50) && ms != d->enter_ms) {
            snprintf(v, sizeof(v), "%s %d", words[d->enter], ms);
            UiStatus(EdUiTheme("enter", v), "Yazıldı.");
            return true;
        }
    }
    static const char* items[200];
    static char refs[200][72];
    const int n = LiContent(MAG_CONTENT_CINEMA, true, items, refs, 200);
    if (AnPick(L, "ui.backdrop", 0, "Arkada oynayan sahne", d->backdrop[0] ? d->backdrop : "(yok)", items, n, &picked) && picked >= 0) {
        UiStatus(EdUiTheme("backdrop", LiPicked(items, picked)), "Arka sahne yazıldı.");
        return true;
    }
    AnHint(L, "Ana menünün ya da jeneriğin arkasında dönen sahne (Sinematik rolünde yapılır). Sahnenin sesi ve yazısı çalmaz, bitince baştan başlar.");
    return false;
}
// Tuvalin ustunde sayfa numaralari: gez, + ile yeni sayfa ac (ilk oge eklenince dosyaya yazilir).
static void UiPageBar(ShRect r) {
    const MagScreenDef* d = &ed_ui.def;
    const int pages = d->pages > uiv.page ? d->pages : uiv.page;
    if (uiv.page < 1) uiv.page = 1;
    if (pages < 2 && !d->pages) return;
    const f32 h = ShDp(24), w = ShDp(28);
    f32 x = r.x + ShDp(6);
    const f32 y = r.y + ShDp(6);
    const f32 lw = ShTextWidth(SH_FONT_BODY, "Sayfa", 12) + ShDp(12);
    ShFillRound((ShRect){x, y, lw + (f32)(pages + 1) * (w + ShDp(2)) + ShDp(4), h}, 4, shu.theme.panel);
    ShPvLine((ShRect){x + ShDp(6), y, lw, h}, 12, shu.theme.dim, "Sayfa");
    x += lw;
    for (int p = 1; p <= pages + 1; ++p, x += w + ShDp(2)) {
        ShRect b = {x, y, w, h};
        char label[8];
        if (p <= pages) snprintf(label, sizeof(label), "%d", p);
        else strcpy_s(label, sizeof(label), "+");
        if (p > pages && pages >= 20) break;
        ShFieldSeen(ShId("ui.pagetab", p), b);
        if (LoRowButton(ShId("ui.pagetab", p), b, label, p == uiv.page)) {
            uiv.page = p;
            if (uiv.sel >= 0 && ed_ui.def.item[uiv.sel].page && ed_ui.def.item[uiv.sel].page != p) uiv.sel = -1;
            if (p > pages) UiStatus(true, "Yeni sayfa: eklediğin öğeler bu sayfada görünür. Bir düğmenin işini \"Sayfa aç\" yap.");
        }
    }
}
// Yeni oge: sayfali ekranda gorunen sayfaya eklenir (panelin icindekiler panelle birlikte gider).
static int UiAddItem(int kind, int parent) {
    int k = EdUiAdd(kind, parent);
    if (k >= 0 && uiv.page > 1 && ed_ui.def.item[k].parent < 0) {
        char v[8];
        snprintf(v, sizeof(v), "%d", uiv.page);
        (void)EdUiSet(k, "page", v);
    }
    return k;
}
// --- Oyunun arayuz ayarlari -------------------------------------------------------------------------------------------
static bool UiGamePick(AnRows* L, const char* id, int index, const char* label, const char* key, int type, const char* hint) {
    static const char* items[UI_LIST];
    static char refs[UI_LIST][72];
    char now[96];
    int picked = -1;
    if (!EdSettingValue(key, now, sizeof(now))) now[0] = 0;
    const int n = LiContent(type, true, items, refs, UI_LIST);
    const bool changed = AnPick(L, id, index, label, now[0] ? now : "(yok)", items, n, &picked) && picked >= 0;
    AnHint(L, hint);
    if (!changed) return false;
    const char* v = LiPicked(items, picked);
    if (type == MAG_CONTENT_SOUND && v[0]) strcpy_s(uiv.want_play, sizeof(uiv.want_play), v);
    UiStatus(EdSetSettingKey(key, v[0] ? v : NULL), "Ayar dosyasına yazıldı.");
    return true;
}
static bool UiGameNumber(AnRows* L, const char* id, const char* label, const char* key, int base, int low, int high, int step, const char* hint) {
    char now[32], v[32];
    int value = EdSettingValue(key, now, sizeof(now)) ? atoi(now) : base;
    const int was = value;
    const bool changed = AnNum(L, id, 0, label, &value, low, high, step) && value != was;
    AnHint(L, hint);
    if (!changed) return false;
    snprintf(v, sizeof(v), "%d", value);
    UiStatus(EdSetSettingKey(key, value == base ? NULL : v), "Ayar dosyasına yazıldı.");
    return true;
}
static bool UiGameAltCursor(AnRows* L) { // nisangahin ikinci hali: resim ve kosul
    char now[96], v[64] = "";
    if (!EdSettingValue("cursor", now, sizeof(now)) || !now[0]) return false;
    if (UiGamePick(L, "ug.cursor", 2, "Nişangâhın ikinci hâli", "cursor_alt", MAG_CONTENT_IMAGE, "Aşağıdaki koşul tutarken nişangâhın yerine bu resim çizilir (yük dolu, yetenek hazır).")) return true;
    if (!EdSettingValue("cursor_alt", now, sizeof(now)) || !now[0]) return false;
    if (EdSettingValue("cursor_alt_when", now, sizeof(now))) strncpy_s(v, sizeof(v), now, _TRUNCATE);
    if (AnCond(L, "ug.cursorwhen", 0, "Şu olunca", v, sizeof(v))) {
        UiStatus(EdSetSettingKey("cursor_alt_when", v[0] ? v : NULL), "Ayar dosyasına yazıldı.");
        return true;
    }
    AnHint(L, "Yeteneğin dolması 100 demektir. Koşul yoksa ikinci hâl hiç görünmez.");
    return false;
}
// Oyunun genel yazi tipi: secici, boy ve fontta olmayan harfler (butun yazilardan; proje degisince yeniden hesaplanir).
static bool UiGameFontRows(AnRows* L) {
    static uint64_t seen_revision = UINT64_MAX;
    static char seen_ref[80], missing[300];
    static int missing_count, size;
    char now[80] = "";
    if (!EdSettingValue("font", now, sizeof(now)) || !strcmp(now, "pixel")) now[0] = 0;
    const int asset = now[0] ? EdFindAsset(now) : -1;
    AnHead(L, "YAZI TİPİ");
    int font = -1;
    if (UiFontPick(L, "ug.font", "Oyunun yazı tipi", now, "(motorun piksel yazısı)", &font)) {
        UiGameFontApply(font);
        return true;
    }
    if (uiv.want_font) {
        uiv.font_game = true;
        return true;
    }
    AnHint(L, "Konuşma, çanta, motor pencereleri ve kendi yazı tipi olmayan bütün ekranlar bunu kullanır. Karakterin ve ekranın kendi yazı tipi önce gelir.");
    if (asset < 0) return false;
    if (seen_revision != ed_revision || strcmp(seen_ref, now)) {
        seen_revision = ed_revision;
        strcpy_s(seen_ref, sizeof(seen_ref), now);
        size = EdFontSize(asset);
        const int slot = MagFontFind(now);
        missing_count = slot > 0 ? EdFontMissing(slot, missing, sizeof(missing)) : -1;
    }
    int v = size;
    if (size && AnNum(L, "ug.fontsize", 0, "Boyu (piksel)", &v, 4, 200, 1)) {
        UiStatus(EdSetFontSize(asset, v), "Yazı tipinin boyu değişti.");
        return true;
    }
    char text[400];
    if (missing_count < 0) snprintf(text, sizeof(text), "Bu yazı tipi yüklenemedi: Sorunlar listesine bak.");
    else if (missing_count) snprintf(text, sizeof(text), "Bu yazı tipinde olmayan harfler (motorun piksel yazısıyla çizilir): %s", missing);
    else snprintf(text, sizeof(text), "Oyundaki bütün harfler bu yazı tipinde var.");
    AnInfo(L, text);
    return false;
}
static bool UiGameRows(AnRows* L, int* selected) {
    char now[96];
    int picked = -1;
    if (UiGameFontRows(L)) return true;
    AnHead(L, "EKRANLAR");
    if (UiGamePick(L, "ug.death", 0, "Ölüm ekranı", "death", MAG_CONTENT_UI, "Oyuncu ölünce açılan ekran. (yok): motor yalnız yenilgi yazısını gösterir.")) return true;
    if (!EdSettingValue("death", now, sizeof(now))) {
        if (AnBtn(L, "ug.deathadd", 0, "Hazır ölüm ekranını ekle", false)) {
            int a = EdReadyScreenAdd("death", "death");
            if (a >= 0) UiOpenAsset(a, selected);
            UiStatus(a >= 0, "Ölüm ekranı eklendi ve oyunda kullanılıyor.");
            return true;
        }
    } else if (UiGameNumber(L, "ug.deathms", "Ölünce bekle (ms)", "death_delay", 1500, 0, 20000, 100, "Ölüm animasyonu bitsin diye ekran açılmadan önce geçen süre."))
        return true;
    static const char* keys[KEY_COUNT];
    int ids[KEY_COUNT];
    UiOpenRefresh();
    for (int i = 0; i < ui_open.count; ++i) {
        static const char* items[UI_LIST];
        static char refs[UI_LIST][72];
        char label[48];
        snprintf(label, sizeof(label), "%s tuşu açar", mag_key_names[ui_open.row[i].key]);
        const int n = LiContent(MAG_CONTENT_UI, true, items, refs, UI_LIST);
        items[0] = "(tuşu kaldır)";
        if (AnPick(L, "ug.open", i, label, ui_open.row[i].ref, items, n, &picked) && picked >= 0) {
            UiStatus(UiSetOpenKey(ui_open.row[i].key, picked ? items[picked] : NULL), "Ayar dosyasına yazıldı.");
            return true;
        }
    }
    if (ui_open.count < MAG_OPEN_KEYS) {
        const int n = UiFreeKeys(keys, ids, KEY_COUNT);
        if (AnPick(L, "ug.openadd", 0, "+ Tuşla açılan ekran", "(tuş seç)", keys, n, &picked) && picked >= 0) {
            char ref[80] = "";
            for (int a = 0; a < ed.project.count && !ref[0]; ++a)
                if (ed.project.entries[a].type == MAG_CONTENT_UI) snprintf(ref, sizeof(ref), "@%s", ed.project.entries[a].id);
            for (int s = 4; s < 8 && UiSlotAsset(4) >= 0; ++s) snprintf(ref, sizeof(ref), "@%s", ed.project.entries[UiSlotAsset(4)].id); // once canta
            UiStatus(ref[0] ? UiSetOpenKey(ids[picked], ref) : EdFail("Önce bir ekran ekle."), "Tuş eklendi: hangi ekranı açacağını seç.");
            return true;
        }
        AnHint(L, "Oyun sırasında bir tuş bir ekranı açar; aynı tuş kapatır. Kod gerekmez.");
    }
    AnHead(L, "KONUŞMA");
    static const struct {
        const char *label, *key, *hint;
        int base;
    } talk_keys[3] = {
        {"Geçmişi açan tuş", "history_key", "Oyuncu konuşurken bu tuşa basınca söylenen son 64 satır açılır. Görünüşü: Motorun ekranları → Konuşma geçmişi.", KEY_TAB},
        {"Kendiliğinden ilerleten tuş", "auto_key", "Konuşurken basınca yazı kendiliğinden ilerler, yine basınca durur. Ayarlar ekranındaki seçenekle aynı şeydir (OPTION.auto).", -1},
        {"Hızlı geçme tuşu", "skip_key", "Basılı tutunca daha önce okunmuş konuşma hızla geçer; okunmamış satırda ve seçenekte durur.", KEY_CTRL}};
    for (int i = 0; i < 3; ++i) {
        int k = talk_keys[i].base, n = 0;
        if (EdSettingValue(talk_keys[i].key, now, sizeof(now))) k = !strcmp(now, "none") ? -1 : MagKeyByName(now);
        keys[n] = "(yok)", ids[n++] = -1;
        for (int q = 0; q < KEY_COUNT && n < KEY_COUNT; ++q)
            if (q != KEY_ESCAPE && q != KEY_E && q != KEY_SPACE && q != KEY_ENTER && q != KEY_MOUSE_LEFT) keys[n] = mag_key_names[q], ids[n++] = q;
        const bool changed = AnPick(L, "ug.talkkey", i, talk_keys[i].label, k < 0 ? "(yok)" : mag_key_names[k], keys, n, &picked) && picked >= 0;
        AnHint(L, talk_keys[i].hint);
        if (!changed) continue;
        char word[24] = "none";
        if (ids[picked] >= 0) UiKeyWord(ids[picked], word, sizeof(word));
        UiStatus(EdSetSettingKey(talk_keys[i].key, ids[picked] == talk_keys[i].base ? NULL : word), "Ayar dosyasına yazıldı.");
        return true;
    }
    AnHead(L, "OYUN KOLU");
    if (UiPadRows(L)) return true;
    AnHead(L, "KAYIT");
    static const char* const saves[4] = {"Kapalı", "Odaya girince", "Görev ilerleyince", "Odaya girince ve görev ilerleyince"};
    static const char* const save_words[4] = {"none", "room", "quest", "both"};
    int save = 0;
    if (EdSettingValue("autosave", now, sizeof(now)))
        for (int k = 0; k < 4; ++k)
            if (!strcmp(now, save_words[k])) save = k;
    const bool saved = AnPick(L, "ug.autosave", 0, "Otomatik kayıt", saves[save], saves, 4, &picked) && picked >= 0;
    AnHint(L, "Oyun kendi yuvasına kaydeder (Kaydet / Yükle listesinde en üstte: Otomatik kayıt). Konuşurken, kovalanırken ve can çok azken bekler; oyuncunun yuvalarına dokunmaz.");
    if (saved) {
        UiStatus(EdSetSettingKey("autosave", picked ? save_words[picked] : NULL), "Ayar dosyasına yazıldı.");
        return true;
    }
    AnHead(L, "GÖSTERGELER (HUD)");
    static const char* const shows[3] = {"Hep görünür", "Yalnız gerektiğinde", "Gizli"};
    static const char* const show_words[3] = {"always", "fight", "hidden"};
    int show = 0;
    if (EdSettingValue("hud_show", now, sizeof(now)))
        for (int k = 0; k < 3; ++k)
            if (!strcmp(now, show_words[k])) show = k;
    if (AnPick(L, "ug.hudshow", 0, "Ne zaman görünür", shows[show], shows, 3, &picked) && picked >= 0) {
        UiStatus(EdSetSettingKey("hud_show", picked ? show_words[picked] : NULL), "Ayar dosyasına yazıldı.");
        return true;
    }
    AnHint(L, "Yalnız gerektiğinde: can azalınca, dövüşte ya da bir şey değişince görünür, sonra solar. Oyuncu seçenekten değiştirebilir (OPTION.hud).");
    if (show == 1 && UiGameNumber(L, "ug.hudcalm", "Sönmeden önce (ms)", "hud_calm", 4000, 500, 60000, 500, "Ortalık sakinleştikten sonra göstergenin ekranda kaldığı süre.")) return true;
    bool hurt = EdSettingValue("hurt_flash", now, sizeof(now));
    u32 c = 0xB02020;
    if (hurt) (void)MagScreenHex(now, &c);
    bool on = hurt;
    if (AnTog(L, "ug.hurt", 0, "Hasarda kenar parlar", &on)) {
        UiStatus(EdSetSettingKey("hurt_flash", on ? "B02020" : NULL), "Ayar dosyasına yazıldı.");
        return true;
    }
    AnHint(L, "Hasar alınca ekranın kenarları kısa süre bu renge boyanır; oyuncu parlamayı kısabilir (OPTION.flash).");
    if (hurt) {
        ShRect r = AnNext(L);
        if (AnFieldRow(L, r, ShId("ug.hurtc", 0)) && ShFieldColor(ShId("ug.hurtc", 0), r, "Parlamanın rengi", &c)) {
            char v[16];
            snprintf(v, sizeof(v), "%06X", c & 0xFFFFFF);
            UiStatus(EdSetSettingKey("hurt_flash", v), "Ayar dosyasına yazıldı.");
            return true;
        }
    }
    AnHead(L, "İMLEÇ VE SESLER");
    if (UiGamePick(L, "ug.cursor", 0, "Oyunda imleç", "cursor", MAG_CONTENT_IMAGE, "Oyun sırasında fare imleci (nişangâh). (yok): Windows imleci. Nişan alınan nokta resmin ortasıdır.") || UiGameAltCursor(L) ||
        UiGamePick(L, "ug.cursor", 1, "Ekranlarda imleç", "cursor_ui", MAG_CONTENT_IMAGE, "Menüler ve konuşma açıkken imlecin resmi; tıklanan nokta sol üst köşesidir. (yok): oyundakiyle aynı.") ||
        UiGamePick(L, "ug.sound", 0, "Seçim değişince", "ui_sound_move", MAG_CONTENT_SOUND, "Menüde başka öğeye geçince çalan ses.") ||
        UiGamePick(L, "ug.sound", 1, "Basınca", "ui_sound_press", MAG_CONTENT_SOUND, "Düğmeye basınca çalan ses.") ||
        UiGamePick(L, "ug.sound", 2, "Geri dönünce", "ui_sound_back", MAG_CONTENT_SOUND, "Ekran kapanınca çalan ses.") ||
        UiGamePick(L, "ug.sound", 3, "Başarım kazanınca", "ui_sound_award", MAG_CONTENT_SOUND, "Başarım bildirimi çıkarken çalan ses."))
        return true;
    AnHead(L, "OYUNCUNUN SEÇENEKLERİ");
    char name[49];
    if (!EdSettingValue("preferences", now, sizeof(now))) now[0] = 0;
    strncpy_s(name, sizeof(name), now, _TRUNCATE);
    if (AnTxt(L, "ug.prefs", 0, "Saklama adı", name, sizeof(name))) {
        UiStatus(EdSetSettingKey("preferences", name[0] ? name : NULL), "Ayar dosyasına yazıldı.");
        return true;
    }
    AnHint(L, "Doluysa ses, dil, yazı hızı, sarsıntı, tam ekran ve tuşlar bu adla oyuncunun bilgisayarında saklanır ve oyun yeniden açılınca geri gelir. Yalnız harf, rakam, - ve _.");
    AnInfo(L, "Seçenekleri oyuncuya açmak için Ayarlar ekranına \"Seçim\" öğesi ekle: dil, sarsıntı, tam ekran...");
    return false;
}
static void UiGameView(ShRect r, int* selected) {
    ShFillRound(r, 6, shu.theme.panel_alt);
    ShRect area = ShInset(r, 12);
    ShFieldHeader((ShRect){area.x, area.y, area.w, ShDp(22)}, "Oyunun arayüz ayarları");
    ShPvLine((ShRect){area.x, area.y + ShDp(24), area.w, ShDp(18)}, 11, shu.theme.dim,
             "Tek bir ekranın değil bütün oyunun ayarları. Bir satırın üstünde dur: ne yaptığını yazar.");
    ShRect list = {area.x, area.y + ShDp(48), fminf(area.w, ShDp(620)), area.h - ShDp(48)};
    uiv.game_scroll += ShFieldScroll(ShId("ug.rows", 0));
    if (ShHover(list) && shu.in.wheel) uiv.game_scroll -= shu.in.wheel * ShDp(60), shu.in.wheel = 0;
    AnRows L = {list, list.y, ShDp(28), uiv.game_scroll, ShId("ug.rows", 0)};
    if (UiGameRows(&L, selected)) return;
    const f32 content = L.y - list.y;
    if (uiv.game_scroll > content - list.h) uiv.game_scroll = content - list.h;
    if (uiv.game_scroll < 0) uiv.game_scroll = 0;
}
