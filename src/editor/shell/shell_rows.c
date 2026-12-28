// Panel satir yardimcilari (25.5c'de animatorde dogdu; senarist, ses, UI, test, olay sayfasi ve veritabani da kullanir).
// AnRows: dikey satir akisi; AnShown gorunen aralik disindaki satiri cizdirmez (kaydirmali paneller).
static bool LoRowButton(uint64_t id, ShRect r, const char* label, bool on); // level_objects_screen.c
typedef struct {
    ShRect area;
    f32 y, h, scroll; // scroll: panelin kaydirmasi (animator ve senarist ayni satir yardimcilarini kullanir)
    uint64_t panel; // != 0: Tab gorunmeyen alana gecince panel kayar (ShFieldScroll)
    ShRect last; // son satir (AnHint)
    bool closed; // basligina tiklanip kapatilmis bolumdeyiz: satirlar yer kaplamaz, gorunmez
} AnRows;
static ShRect AnNext(AnRows* L) {
    if (L->closed) return L->last = (ShRect){L->area.x, -1e6f, L->area.w, L->h};
    ShRect r = {L->area.x, L->y - L->scroll, L->area.w, L->h};
    L->y += L->h + ShDp(3);
    L->last = r;
    return r;
}
// Yuksek satir (resim, cok satirli yazi): son satirdan sonra ek yer.
static void AnGrow(AnRows* L, f32 extra) {
    if (!L->closed) L->y += extra;
}
static bool AnShown(const AnRows* L, ShRect r) {
    return r.y >= L->area.y - 0.5f && r.y + r.h <= L->area.y + L->area.h + 0.5f;
}
// Yazi alani satiri: gorunuyor mu; gorunmuyorsa Tab sirasina yine girer.
static bool AnFieldRow(AnRows* L, ShRect r, uint64_t id) {
    if (AnShown(L, r)) return true;
    if (L->closed) return false; // kapali bolum Tab sirasinda yok
    ShFieldHidden(id, r, L->area, L->panel);
    return false;
}
static void AnHint(const AnRows* L, const char* text) { // son satirin ipucu (uzerinde durunca)
    if (AnShown(L, L->last)) ShHint(L->last, text);
}
static void AnHead(AnRows* L, const char* title) {
    L->closed = false;
    L->y += ShDp(4);
    ShRect r = AnNext(L);
    L->closed = ShSectionHeader(r, AnShown(L, r), title);
}
static void AnInfo(AnRows* L, const char* text) {
    ShRect r = AnNext(L);
    if (AnShown(L, r)) ShPvLine(r, 12, shu.theme.dim, text);
}
static bool AnNum(AnRows* L, const char* key, int index, const char* label, int* v, int low, int high, int step) {
    ShRect r = AnNext(L);
    return AnFieldRow(L, r, ShId(key, index * 4)) && ShFieldNumber(ShId(key, index * 4), r, label, v, low, high, step);
}
static bool AnTog(AnRows* L, const char* key, int index, const char* label, bool* v) {
    ShRect r = AnNext(L);
    return AnShown(L, r) && ShFieldToggle(ShId(key, index), r, label, v);
}
static bool AnTxt(AnRows* L, const char* key, int index, const char* label, char* v, size_t cap) {
    ShRect r = AnNext(L);
    return AnFieldRow(L, r, ShId(key, index)) && ShFieldText(ShId(key, index), r, label, v, cap);
}
static bool AnPick(AnRows* L, const char* key, int index, const char* label, const char* shown, const char* const* items,
                   int count, int* picked) {
    ShRect r = AnNext(L);
    return AnShown(L, r) && ShFieldChoice(ShId(key, index), r, label, shown, items, count, picked);
}
static bool AnBtn(AnRows* L, const char* key, int index, const char* label, bool on) {
    ShRect r = AnNext(L);
    if (AnShown(L, r)) ShFieldSeen(ShId(key, index), r); // testler bulur
    return AnShown(L, r) && LoRowButton(ShId(key, index), r, label, on);
}
static void AnDone(bool ok, const char* text) {
    AnSetStatus(ok ? text : ed.error);
}
// Ekip notlari paneli (27.5g): anahtarin notlari (yazar, tarih, metin), yeni not, kendi notunu sil, yazar adi.
static void ShSettingsSave(void); // shell.c
static void AnNotes(AnRows* L, const char* key) {
    // Notlar ust cubuktaki panelde (her rolde): burada yalniz bu yerin sayisi ve paneli acan satir; yer panele bildirilir.
    char where[128], label[64];
    ShNoteWhere(key, where, sizeof(where));
    ShNotesContext(key, where);
    snprintf(label, sizeof(label), "Notlar (%d): göster, ekle", EdNotesCount(key));
    if (AnBtn(L, "nt.open", 0, label, false)) ShNotesOpen(0);
}
