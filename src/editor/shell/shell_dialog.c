// Onay ve ad penceresi, bildirim (27.5b "insan gibi kullanim"). Kabugun her rolu ayni pencereyi kullanir: varlik listesinin
// sag tik menusu (Ac, Yeniden adlandir, Cogalt, Sil), + menusu (yeni icerik), Dunya'da oda silme. Pencere acikken alttaki
// ekran girdi almaz (ShFrame); Enter onaylar, Esc kapatir. Islem bitince kisa bildirim (ShToast) altta gorunur.
// Model: common/editor_manage.c.

enum { SH_ASK_NONE, SH_ASK_DELETE, SH_ASK_RENAME, SH_ASK_DUPLICATE, SH_ASK_NEW, SH_ASK_WORD };
static struct {
    int kind, asset, type;
    char text[64]; // ad kutusu (UTF-8)
    char error[200];
    int result; // islem sonrasi secilecek varlik (-2: dokunma, -1: secim yok)
    bool finished; // bu karede bitti (kabuk secimi gunceller)
    char toast[200];
    int toast_frames;
} shd = {.result = -2};

// Bildirimler: son 40 (en eskisi duser). Altta kisaca gorunen her bildirim ve arka planda biten isler buraya yazilir.
enum { SH_NEWS = 40 };
typedef struct {
    char text[260], when[8];
    bool bad;
} ShNews;
static ShNews sh_news[SH_NEWS];
static int sh_news_count, sh_news_unread; // unread: bakilmamis, onemli bildirim sayisi (zil)
// alert: kullanici baska yerdeyken olan is ya da hata (zilde sayilir ve altta gorunur).
static void ShNewsAdd(const char* text, bool bad, bool alert) {
    if (!text || !text[0]) return;
    text = EdExplained(text);
    if (sh_news_count && !strncmp(sh_news[sh_news_count - 1].text, text, sizeof(sh_news[0].text) - 1)) --sh_news_count; // ust uste ayni
    else if (alert) ++sh_news_unread;
    if (sh_news_count == SH_NEWS) memmove(sh_news, sh_news + 1, sizeof(*sh_news) * (SH_NEWS - 1)), --sh_news_count;
    ShNews* n = &sh_news[sh_news_count++];
    SYSTEMTIME now;
    GetLocalTime(&now);
    strncpy_s(n->text, sizeof(n->text), text, _TRUNCATE);
    sprintf_s(n->when, sizeof(n->when), "%02d:%02d", now.wHour, now.wMinute);
    n->bad = bad;
    if (alert) {
        strncpy_s(shd.toast, sizeof(shd.toast), EdExplained(text), _TRUNCATE);
        shd.toast_frames = 240;
    }
}
static void ShToast(const char* text) {
    strncpy_s(shd.toast, sizeof(shd.toast), EdExplained(text), _TRUNCATE);
    shd.toast_frames = 240;
    ShNewsAdd(text, false, false);
}
static bool ShAskOpen(void) {
    return shd.kind != SH_ASK_NONE;
}
static void ShAskStart(int kind, int asset, int type, const char* text) {
    shd.kind = kind;
    shd.asset = asset;
    shd.type = type;
    shd.error[0] = 0;
    strcpy_s(shd.text, sizeof(shd.text), text ? text : "");
    shu.focus = 0;
}
static void ShAskDelete(int asset) {
    if (asset < 0 || asset >= ed.project.count) return;
    if (EdDirty()) EdLvSave(); // kullanim taramasi diskteki hali okur
    EdScanUses(asset);
    ShAskStart(SH_ASK_DELETE, asset, 0, NULL);
}
static void ShAskRename(int asset) {
    if (asset < 0 || asset >= ed.project.count || !strchr(ed.project.entries[asset].id, '.')) return;
    ShAskStart(SH_ASK_RENAME, asset, 0, EdAssetName(asset));
}
static void ShAskDuplicate(int asset) {
    if (asset < 0 || asset >= ed.project.count) return;
    char name[64];
    EdFreeName(asset, EdAssetName(asset), name, sizeof(name));
    ShAskStart(SH_ASK_DUPLICATE, asset, 0, name);
}
// Yeni icerik turunun oneki ve varsayilan adi.
static const char* ShNewPrefix(int type, const char** base) {
    static const struct {
        int type;
        const char *prefix, *base, *label;
    } kinds[] = {{MAG_CONTENT_ROOM, "room", "oda", "Oda"},
                 {MAG_CONTENT_ITEM, "item", "esya", "Eşya"},
                 {MAG_CONTENT_CHARACTER, "character", "karakter", "Karakter"},
                 {MAG_CONTENT_TEMPLATE, "template", "sablon", "Şablon"},
                 {MAG_CONTENT_DIALOGUE, "dialogue", "diyalog", "Diyalog"},
                 {MAG_CONTENT_QUEST, "quest", "gorev", "Görev"},
                 {MAG_CONTENT_UI, "ui", "ekran", "Ekran"},
                 {MAG_CONTENT_SCRIPT, "script", "betik", "Betik dosyası"}};
    for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i)
        if (kinds[i].type == type) {
            if (base) *base = kinds[i].base;
            return kinds[i].prefix;
        }
    if (base) *base = "yeni";
    return NULL;
}
static const char* ShNewLabel(int type) {
    switch (type) {
    case MAG_CONTENT_ROOM: return "Oda";
    case MAG_CONTENT_ITEM: return "Eşya";
    case MAG_CONTENT_CHARACTER: return "Karakter";
    case MAG_CONTENT_TEMPLATE: return "Şablon";
    case MAG_CONTENT_DIALOGUE: return "Diyalog";
    case MAG_CONTENT_QUEST: return "Görev";
    case MAG_CONTENT_UI: return "Ekran";
    case MAG_CONTENT_SCRIPT: return "Betik dosyası";
    default: return "İçerik";
    }
}
static void ShAskNew(int type) {
    const char* base = "yeni";
    const char* prefix = ShNewPrefix(type, &base);
    if (!prefix) return;
    char name[64] = "";
    for (int k = 1; k < 500; ++k) {
        char ref[96];
        sprintf_s(name, sizeof(name), "%s%d", base, k);
        sprintf_s(ref, sizeof(ref), "@%s.%s", prefix, name);
        if (EdFindAsset(ref) < 0) break;
    }
    ShAskStart(SH_ASK_NEW, -1, type, name);
}
// Bir ekranin ad sormasi (yeni bayrak, sayi, gorev ...): onayda done(kimlik, yazilan) islemi yapar; false donerse ed.error
// pencerede yazar ve pencere acik kalir.
static struct {
    char title[80], body[200];
    bool (*done)(const char* id, const char* text);
} shd_word;
static void ShAskWord(const char* title, const char* body, const char* text, bool (*done)(const char* id, const char* text)) {
    snprintf(shd_word.title, sizeof(shd_word.title), "%s", title);
    snprintf(shd_word.body, sizeof(shd_word.body), "%s", body);
    shd_word.done = done;
    ShAskStart(SH_ASK_WORD, -1, 0, text);
}
// Kullanicinin gordugu ad (room.ofis_anahtari -> Ofis anahtari).
static void ShAssetTitle(int asset, char* out, size_t cap) {
    if (asset < 0 || asset >= ed.project.count) {
        strcpy_s(out, cap, "?");
        return;
    }
    ShFriendlyName(ed.project.entries[asset].id, out, cap);
}

// Onay: islemi yapar; basarida pencere kapanir ve bildirim gelir, hatada pencerede yazar.
static void ShAskApply(void) {
    char name[64], title[96], text[240];
    ed.error[0] = 0;
    ShAssetTitle(shd.asset, title, sizeof(title));
    bool needs_name = shd.kind != SH_ASK_DELETE;
    if (needs_name && !EdNameFromText(shd.text, name, sizeof(name))) {
        strcpy_s(shd.error, sizeof(shd.error), "Ad harfle başlamalı; harf, rakam ve boşluk kullan.");
        return;
    }
    bool ok = false;
    int result = -2;
    if (shd.kind == SH_ASK_DELETE) {
        ok = EdDeleteAsset(shd.asset);
        result = -1;
        sprintf_s(text, sizeof(text), "“%s” silindi. Ctrl+Z geri getirir.", title);
    } else if (shd.kind == SH_ASK_RENAME) {
        ok = EdRenameAsset(shd.asset, name);
        result = ok ? shd.asset : -2;
        char now[96];
        if (ok) ShAssetTitle(shd.asset, now, sizeof(now));
        sprintf_s(text, sizeof(text), "Adı “%s” oldu; bütün kullanımları güncellendi.", ok ? now : name);
    } else if (shd.kind == SH_ASK_DUPLICATE) {
        if (EdDirty()) EdLvSave();
        int copy = EdDuplicateContent(shd.asset, name);
        ok = copy >= 0;
        result = copy;
        sprintf_s(text, sizeof(text), "“%s” çoğaltıldı.", title);
    } else if (shd.kind == SH_ASK_NEW) {
        char plain[64]; // kullanici adi oldugu gibi biraktiysa (oda1) eskisi gibi: baslik kimlikten
        EdNameFromText(shd.text, plain, sizeof(plain));
        EdNewTitle(strcmp(plain, shd.text) ? shd.text : "");
        int made = EdCreateNamed((MagContentType)shd.type, name);
        ed_new_title[0] = 0;
        ok = made >= 0;
        result = made;
        sprintf_s(text, sizeof(text), "%s eklendi.", ShNewLabel(shd.type));
    }
    else if (shd.kind == SH_ASK_WORD) {
        ok = shd_word.done && shd_word.done(name, shd.text);
        sprintf_s(text, sizeof(text), "“%s” eklendi.", shd.text);
    }
    if (!ok) {
        snprintf(shd.error, sizeof(shd.error), "%s", ed.error[0] ? ed.error : "Yapılamadı.");
        return;
    }
    shd.kind = SH_ASK_NONE;
    shd.result = result;
    shd.finished = true;
    ShToast(text);
}

// Ad kutusuna yazim (pencere girdinin sahibidir).
static void ShAskTyping(void) {
    for (int i = 0; i < shu.in.char_count; ++i) {
        u32 c = shu.in.chars[i];
        if (c < 32 || c == 127) continue;
        char utf8[5] = {0};
        if (c < 0x80)
            utf8[0] = (char)c;
        else if (c < 0x800)
            utf8[0] = (char)(0xC0 | (c >> 6)), utf8[1] = (char)(0x80 | (c & 63));
        else
            utf8[0] = (char)(0xE0 | (c >> 12)), utf8[1] = (char)(0x80 | ((c >> 6) & 63)), utf8[2] = (char)(0x80 | (c & 63));
        if (strlen(shd.text) + strlen(utf8) < sizeof(shd.text)) strcat_s(shd.text, sizeof(shd.text), utf8);
        shd.error[0] = 0;
    }
    if (shu.in.backspace && shd.text[0]) {
        size_t n = strlen(shd.text);
        do --n;
        while (n > 0 && ((u8)shd.text[n] & 0xC0) == 0x80);
        shd.text[n] = 0;
        shd.error[0] = 0;
    }
}

// Pencere: ortada kart; baslik, aciklama, (ad kutusu), hata, Iptal + onay dugmesi.
static void ShAskDraw(f32 w, f32 h) {
    if (!ShAskOpen()) return;
    const ShTheme* t = &shu.theme;
    char title[200], body[400] = "", what[96];
    ShAssetTitle(shd.asset, what, sizeof(what));
    const char* ok_label = "Tamam";
    bool danger = false, can = true, named = shd.kind != SH_ASK_DELETE;
    if (shd.kind == SH_ASK_DELETE) {
        sprintf_s(title, sizeof(title), "“%s” silinsin mi?", what);
        ok_label = "Sil";
        danger = true;
        if (ed_use_blocking) {
            can = false;
            sprintf_s(body, sizeof(body), "%d yerde kullanılıyor ve bunlar kendiliğinden kaldırılamaz (kod, diyalog ya da nesne). Önce oradan kaldır:",
                      ed_use_blocking);
        } else if (ed_use_removable) {
            sprintf_s(body, sizeof(body), "%d bağlantı da kaldırılacak (kapı, konuşma, ayar satırı). Dosya Geri Dönüşüm Kutusu'na gider; Ctrl+Z hepsini geri getirir.",
                      ed_use_removable);
            ok_label = "Bağlantılarıyla sil";
        } else
            strcpy_s(body, sizeof(body), "Hiçbir yerde kullanılmıyor. Dosya Geri Dönüşüm Kutusu'na gider; Ctrl+Z geri getirir.");
    } else if (shd.kind == SH_ASK_RENAME) {
        sprintf_s(title, sizeof(title), "“%s” yeniden adlandır", what);
        strcpy_s(body, sizeof(body), "Kapılar, diyaloglar, ayarlar ve koddaki sabit adı da değişir.");
        ok_label = "Adlandır";
    } else if (shd.kind == SH_ASK_DUPLICATE) {
        sprintf_s(title, sizeof(title), "“%s” çoğalt", what);
        strcpy_s(body, sizeof(body), "Kopyanın adı:");
        ok_label = "Çoğalt";
    } else if (shd.kind == SH_ASK_WORD) {
        strcpy_s(title, sizeof(title), shd_word.title);
        strcpy_s(body, sizeof(body), shd_word.body);
        ok_label = "Ekle";
    } else {
        sprintf_s(title, sizeof(title), "Yeni %s", ShNewLabel(shd.type));
        strcpy_s(body, sizeof(body), "Adı (sonra değiştirilebilir):");
        ok_label = "Ekle";
    }
    // Klavye: Esc kapatir, Enter onaylar.
    if (named) ShAskTyping();
    if (shu.in.escape) {
        shd.kind = SH_ASK_NONE;
        shu.in.escape = false;
        return;
    }
    bool enter = shu.in.enter;
    shu.in.enter = false;
    // Olculer.
    f32 cw = fminf(ShDp(520), w - ShDp(40)), pad = ShDp(20);
    f32 inner_w = cw - 2 * pad;
    int body_lines = ShWrapLines(SH_FONT_BODY, inner_w, 13, body);
    int list = shd.kind == SH_ASK_DELETE ? (ed_use_count < 6 ? ed_use_count : 6) : 0;
    f32 ch = pad + ShLineHeight(16) + ShDp(10) + (f32)body_lines * ShLineHeight(13) + ShDp(8) + (f32)list * ShDp(20) +
             (named ? ShDp(46) : 0) + (shd.error[0] ? ShDp(22) : 0) + ShDp(12) + ShDp(34) + pad;
    ShRect card = {floorf((w - cw) * 0.5f), floorf(fmaxf(ShDp(20), (h - ch) * 0.4f)), cw, ch};
    ShFillRound((ShRect){card.x + ShDp(2), card.y + ShDp(5), card.w, card.h}, 9, 0x050505); // golge
    ShFillRound(card, 8, ShMix(t->border, 0xFFFFFF, 0.08f));
    ShFillRound(ShInset(card, 1), 7, t->panel);
    f32 x = card.x + pad, y = card.y + pad;
    ShTextFit(SH_FONT_BOLD, (ShRect){x, y, inner_w, ShLineHeight(16)}, 16, t->text, title, SH_ALIGN_LEFT);
    y += ShLineHeight(16) + ShDp(10);
    y += ShTextWrap(SH_FONT_BODY, (ShRect){x, y, inner_w, (f32)body_lines * ShLineHeight(13)}, 13, t->dim, body, body_lines) + ShDp(8);
    for (int i = 0; i < list; ++i) { // kullanimlar: engelleyenler once
        const EdUse* u = &ed_use_list[i];
        char row[220];
        sprintf_s(row, sizeof(row), "%s  %s", u->where, u->text);
        u32 color = u->removable ? t->dim : 0xE5C07B;
        ShPvLine((ShRect){x + ShDp(8), y, inner_w - ShDp(8), ShDp(20)}, 12, color, row);
        y += ShDp(20);
    }
    if (named) {
        ShRect box = {x, y + ShDp(4), inner_w, ShDp(30)};
        ShFillRound(box, 5, t->accent);
        ShFillRound(ShInset(box, 1), 4, t->bg);
        ShRect text = {box.x + ShDp(8), box.y, box.w - ShDp(16), box.h};
        ShPvLine(text, 13, t->text, shd.text);
        f32 caret = text.x + fminf(ShTextWidth(SH_FONT_BODY, shd.text, 13), text.w);
        ShFill((ShRect){caret + 1, box.y + ShDp(7), 1, box.h - ShDp(14)}, t->accent);
        char id[80];
        if (EdNameFromText(shd.text, id, sizeof(id))) {
            if (strcmp(id, shd.text)) {
                char hint[120];
                sprintf_s(hint, sizeof(hint), "→ %s", id);
                f32 hw = fminf(ShTextWidth(SH_FONT_BODY, hint, 11) + ShDp(4), box.w * 0.45f);
                ShPvLine((ShRect){box.x + box.w - hw - ShDp(6), box.y, hw, box.h}, 11, t->dim, hint);
            }
        } else
            can = false;
        y += ShDp(46);
    }
    if (shd.error[0]) {
        ShPvLine((ShRect){x, y, inner_w, ShDp(20)}, 12, t->danger, shd.error);
        y += ShDp(22);
    }
    y += ShDp(12);
    // Dugmeler (sagda): Iptal, onay.
    f32 bh = ShDp(34), okw = fmaxf(ShDp(96), ShTextWidth(SH_FONT_BOLD, ok_label, 13) + ShDp(32)), cancel_w = ShDp(90);
    ShRect okr = {card.x + card.w - pad - okw, y, okw, bh}, cancel = {okr.x - ShDp(8) - cancel_w, y, cancel_w, bh};
    if (ShButton(ShId("ask.cancel", 0), cancel, "İptal", SH_BUTTON_NORMAL)) {
        shd.kind = SH_ASK_NONE;
        return;
    }
    uint64_t ok_id = ShId("ask.ok", 0);
    bool clicked = ShClick(ok_id, okr);
    u32 fill = !can ? t->panel_alt : danger ? t->danger : t->accent;
    if (can && ShHover(okr)) fill = ShMix(fill, 0xFFFFFF, 0.12f);
    ShFillRound(okr, 4, fill);
    ShTextIn(SH_FONT_BOLD, okr, 13, !can ? t->dim : danger ? 0xFFFFFF : t->accent_text, ok_label, SH_ALIGN_CENTER);
    if (can && (clicked || enter)) ShAskApply();
}

// Okunamayan dosya: her rol ekraninda ayni kart. Ne oldugu, motorun soyledigi, dosyayi (hatali satirda) ac, yedekten getir.
static bool ShBackupOpen(const wchar_t* manifest); // shell_backup.c
static int ShErrorLine(const char* text) { // "line 12", "dosya:12": hata metnindeki satir; yoksa 1
    const char* p = strstr(text, "line ");
    if (!p) p = strstr(text, "LINE ");
    if (p) return atoi(p + 5) > 0 ? atoi(p + 5) : 1;
    for (p = strchr(text, ':'); p; p = strchr(p + 1, ':'))
        if (p[1] >= '1' && p[1] <= '9') return atoi(p + 1);
    return 1;
}
static bool ShBrokenOpen(int asset, const char* error) {
    wchar_t path[1024];
    return asset >= 0 && asset < ed.project.count && MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) &&
           EdOpenLocation(path, ShErrorLine(error));
}
static void ShBroken(ShRect r, int asset, const char* error) {
    const ShTheme* t = &shu.theme;
    static char why[400]; // ed.error cizim sirasinda degisebilir
    snprintf(why, sizeof(why), "%s", error && error[0] ? error : "Dosya bulunamadı ya da boş.");
    const f32 w = fminf(ShDp(520), r.w - ShDp(24)), x = r.x + (r.w - w) * 0.5f, inner = w - ShDp(36);
    const int lines = ShWrapLines(SH_FONT_BODY, inner, 13, why);
    const f32 body = (f32)(lines > 5 ? 5 : lines) * ShLineHeight(13), h = ShDp(140) + body;
    f32 y = r.y + fmaxf(ShDp(8), (r.h - h) * 0.35f);
    ShFillRound((ShRect){x, y, w, h}, 8, t->border);
    ShFillRound(ShInset((ShRect){x, y, w, h}, 1), 7, t->panel_alt);
    if (ShIconReady()) ShIcon((ShRect){x + ShDp(16), y + ShDp(14), ShDp(22), ShDp(22)}, SHI_ERROR, 16, t->danger);
    ShTextIn(SH_FONT_BOLD, (ShRect){x + ShDp(46), y + ShDp(12), w - ShDp(60), ShDp(26)}, 15, t->text, "Bu dosya okunamıyor", SH_ALIGN_LEFT);
    if (asset >= 0 && asset < ed.project.count)
        ShPvLine((ShRect){x + ShDp(46), y + ShDp(38), w - ShDp(60), ShDp(20)}, 12, t->dim, ed.project.entries[asset].file);
    ShTextWrap(SH_FONT_BODY, (ShRect){x + ShDp(18), y + ShDp(66), inner, body}, 13, t->danger, why, 5);
    y += ShDp(78) + body;
    const f32 half = (inner - ShDp(8)) * 0.5f;
    const ShRect open = {x + ShDp(18), y, half, ShDp(34)}, back = {open.x + half + ShDp(8), y, half, ShDp(34)};
    ShFieldSeen(ShId("broken.open", 0), open), ShFieldSeen(ShId("broken.backup", 0), back);
    if (ShButton(ShId("broken.open", 0), open, "Dosyayı aç", SH_BUTTON_PRIMARY)) (void)ShBrokenOpen(asset, why);
    if (ShButton(ShId("broken.backup", 0), back, half > ShDp(170) ? "Yedekten geri getir…" : "Yedekler…", SH_BUTTON_NORMAL)) (void)ShBackupOpen(NULL);
}

// Bildirim: altta ortada kisa sure.
static void ShToastDraw(f32 w, f32 h) {
    if (shd.toast_frames <= 0 || !shd.toast[0]) return;
    --shd.toast_frames;
    const ShTheme* t = &shu.theme;
    f32 tw = fminf(ShTextWidth(SH_FONT_BODY, shd.toast, 13) + ShDp(32), w - ShDp(40)), th = ShDp(34);
    ShRect r = {floorf((w - tw) * 0.5f), h - th - ShDp(48), tw, th};
    ShFillRound(r, 6, ShMix(t->border, 0xFFFFFF, 0.1f));
    ShFillRound(ShInset(r, 1), 5, ShMix(t->panel_alt, 0xFFFFFF, 0.04f));
    ShPvLine((ShRect){r.x + ShDp(16), r.y, r.w - ShDp(32), r.h}, 13, t->text, shd.toast);
}
