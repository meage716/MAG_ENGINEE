// UI ogelerinin agaci (28.4): birden cok ogeyi birlikte tasi, hizala, dagit, sil, cogalt, baska ekrana yapistir; grupla (gorunmez
// panel); agacta sirala ve baska panele koy (ekrandaki yeri degismez); bilesen yap / kullan / ayir / bilesendeki hale dondur;
// ok tuslariyla gezinme denetimi ve Tab sirasini yerlesime gore duzeltme. Her islem tek dosya yazimi = tek Geri al adimi.
static MagScreenRect EdUiAbs(const MagScreenDef* d, int i) { // tasarim biriminde, ekrana gore
    const MagScreenRect view = {0, 0, (f32)d->design_w, (f32)d->design_h, 1};
    return i < 0 ? view : MagScreenBox(d, i, view);
}
static bool EdUiInside(const MagScreenDef* d, int i, int panel) { // i, panelin icinde mi (kendisi degil)
    for (i = d->item[i].parent; i >= 0; i = d->item[i].parent)
        if (i == panel) return true;
    return false;
}
static int EdUiRoot(const MagScreenDef* d, int i) { // bilesenden gelen ogenin paneli; degilse kendisi
    return i >= 0 && i < d->count && d->item[i].use ? d->use[d->item[i].use - 1].first : i;
}
// Secimin ustleri: bilesen icindekiler panelleri, baska bir secilenin icindekiler cikar. Sira dosyadaki sira.
static int EdUiTops(const MagScreenDef* d, const int* list, int n, int out[MAG_SCREEN_ITEMS]) {
    static bool on[MAG_SCREEN_ITEMS];
    int k = 0;
    memset(on, 0, sizeof(on));
    for (int i = 0; i < n; ++i)
        if (list[i] >= 0 && list[i] < d->count) on[EdUiRoot(d, list[i])] = true;
    for (int i = 0; i < d->count; ++i) {
        bool inner = false;
        for (int p = d->item[i].parent; p >= 0; p = d->item[p].parent) inner = inner || on[p];
        if (on[i] && !inner) out[k++] = i;
    }
    return k;
}
static bool EdUiBlock(const MagScreenDef* d, const int* tops, int n, bool take[MAG_SCREEN_ITEMS]) { // ustler ve icindekiler
    memset(take, 0, sizeof(bool) * MAG_SCREEN_ITEMS);
    for (int i = 0; i < n; ++i) take[tops[i]] = true;
    for (int i = 0; i < d->count; ++i)
        if (d->item[i].parent >= 0 && take[d->item[i].parent]) take[i] = true;
    return n > 0;
}
// Yeni ad: taban, taban_2 ... (bilesenin icindekiler de sigmali).
static bool EdUiFreshName(const MagScreenDef* d, const char* base, char out[32]) {
    char stem[32];
    strncpy_s(stem, sizeof(stem), base, 20);
    for (int n = 1; n < 1000; ++n) {
        if (n == 1) strcpy_s(out, 32, stem);
        else snprintf(out, 32, "%s_%d", stem, n);
        const size_t len = strlen(out);
        bool used = false;
        for (int k = 0; k < d->count && !used; ++k)
            used = !strcmp(d->item[k].name, out) || (!strncmp(d->item[k].name, out, len) && d->item[k].name[len] == '_' && d->item[k].use);
        if (!used) return true;
    }
    return false;
}
// from'daki alinan ogeleri w'nin sonuna ekler; parent -2: eski ebeveyn (ayni ekran). Donus: ilk eklenen, -1 hata.
static int EdUiAppend(MagScreenDef* w, const MagScreenDef* from, const bool take[MAG_SCREEN_ITEMS], int parent, f32 dx, f32 dy) {
    static int to[MAG_SCREEN_ITEMS];
    const int start = w->count;
    for (int i = 0; i < from->count; ++i) {
        to[i] = -1;
        if (!take[i]) continue;
        if (w->count == MAG_SCREEN_ITEMS) return EdFail("En çok 160 öğe."), -1;
        const MagScreenItem* src = &from->item[i];
        const MagScreenUse* u = src->use ? &from->use[src->use - 1] : NULL;
        MagScreenItem it = *src;
        const bool top = src->parent < 0 || !take[src->parent];
        if (top) it.parent = parent == -2 ? src->parent : parent, it.x += dx, it.y += dy;
        else it.parent = to[src->parent];
        if (u && i != u->first) { // bilesenin icindeki: ad yeni panelden
            const char* child = src->name + strlen(from->item[u->first].name);
            const char* name = w->item[w->use[w->uses - 1].first].name;
            if (strlen(name) + strlen(child) >= sizeof(it.name)) return EdFail("Bileşenin adı çok uzun."), -1;
            snprintf(it.name, sizeof(it.name), "%s%s", name, child);
        } else if (!EdUiFreshName(w, src->name, it.name))
            return EdFail("Öğeye ad bulunamadı."), -1;
        to[i] = w->count;
        if (u && i == u->first) {
            if (w->uses == MAG_SCREEN_USES) return EdFail("En çok 32 bileşen."), -1;
            w->use[w->uses] = *u;
            w->use[w->uses].first = w->count;
            strcpy_s(w->use[w->uses].name, 32, it.name);
            ++w->uses;
        }
        it.use = u ? w->uses : 0;
        it.focus = u ? w->use[w->uses - 1].first + src->focus - u->first : w->count;
        w->item[w->count++] = it;
    }
    return start;
}
static bool EdUiDeleteMany(const int* list, int n) {
    static MagScreenDef w;
    static bool take[MAG_SCREEN_ITEMS];
    int tops[MAG_SCREEN_ITEMS];
    if (!EdUiBegin(&w)) return false;
    n = EdUiTops(&w, list, n, tops);
    return EdUiBlock(&w, tops, n, take) && EdScreenDrop(&w, take) && EdUiCommit(&w);
}
static bool EdUiDelete(int i) { // panel icindekilerle gider (yalniz grubu cozmek: EdUiUngroup)
    return EdUiDeleteMany(&i, 1);
}
// Yeni secim made'e yazilir (yalniz ustler).
static int EdUiDuplicateMany(const int* list, int n, int made[MAG_SCREEN_ITEMS]) {
    static MagScreenDef w, from;
    static bool take[MAG_SCREEN_ITEMS];
    int tops[MAG_SCREEN_ITEMS];
    if (!EdUiBegin(&w)) return 0;
    from = w;
    n = EdUiTops(&w, list, n, tops);
    if (!EdUiBlock(&w, tops, n, take)) return 0;
    const int start = EdUiAppend(&w, &from, take, -2, 16, 16);
    if (start < 0 || !EdUiCommit(&w)) return 0;
    int k = 0;
    for (int i = start, j = 0; i < ed_ui.def.count; ++i, ++j)
        if (ed_ui.def.item[i].parent < start) made[k++] = i;
    return k;
}
static int EdUiDuplicate(int i) {
    int made[MAG_SCREEN_ITEMS];
    return EdUiDuplicateMany(&i, 1, made) ? made[0] : -1;
}
// Pano: ekrandan ekrana.
static struct {
    MagScreenDef def;
    bool take[MAG_SCREEN_ITEMS];
    int tops;
} ed_ui_clip;
static bool EdUiCopy(const int* list, int n) {
    int tops[MAG_SCREEN_ITEMS];
    if (!ed_ui.ok) return false;
    ed_ui_clip.tops = EdUiTops(&ed_ui.def, list, n, tops);
    ed_ui_clip.def = ed_ui.def;
    return EdUiBlock(&ed_ui.def, tops, ed_ui_clip.tops, ed_ui_clip.take);
}
static int EdUiPaste(int parent, int made[MAG_SCREEN_ITEMS]) { // ayni ekranda biraz kayik, baska ekranda ayni yerde
    static MagScreenDef w;
    if (!ed_ui_clip.tops) return EdFail("Pano boş: önce öğeyi kopyala."), 0;
    if (!EdUiBegin(&w)) return 0;
    if (w.component)
        for (int i = 0; i < ed_ui_clip.def.count; ++i)
            if (ed_ui_clip.take[i] && ed_ui_clip.def.item[i].use) return EdFail("Bileşenin içine bileşen konmaz."), 0;
    if (w.component && parent < 0) parent = w.count ? 0 : -1;
    const bool same = !strcmp(ed_ui_clip.def.id, w.id);
    const int start = EdUiAppend(&w, &ed_ui_clip.def, ed_ui_clip.take, parent, same ? 16.0f : 0, same ? 16.0f : 0);
    if (start < 0 || !EdUiCommit(&w)) return 0;
    int k = 0;
    for (int i = start; i < ed_ui.def.count; ++i)
        if (ed_ui.def.item[i].parent < start) made[k++] = i;
    return k;
}
static bool EdUiMoveMany(const int* list, int n, int dx, int dy) {
    static MagScreenDef w;
    int tops[MAG_SCREEN_ITEMS];
    if (!EdUiBegin(&w)) return false;
    n = EdUiTops(&w, list, n, tops);
    for (int i = 0; i < n; ++i) w.item[tops[i]].x += (f32)dx, w.item[tops[i]].y += (f32)dy;
    return n > 0 && EdUiCommit(&w);
}
// Birbirine gore hizala: 0 sol, 1 yatay orta, 2 sag, 3 ust, 4 dikey orta, 5 alt (secimin dis kutusu).
static bool EdUiBounds(const MagScreenDef* d, const int* list, int n, f32 box[4]) {
    for (int i = 0; i < n; ++i) {
        const MagScreenRect r = EdUiAbs(d, list[i]);
        if (!i) box[0] = r.x, box[1] = r.y, box[2] = r.x + r.w, box[3] = r.y + r.h;
        box[0] = fminf(box[0], r.x), box[1] = fminf(box[1], r.y), box[2] = fmaxf(box[2], r.x + r.w), box[3] = fmaxf(box[3], r.y + r.h);
    }
    return n > 0;
}
static bool EdUiAlignMany(const int* list, int n, int mode) {
    static MagScreenDef w;
    int tops[MAG_SCREEN_ITEMS];
    f32 b[4];
    if (!EdUiBegin(&w)) return false;
    n = EdUiTops(&w, list, n, tops);
    if (n < 2) return n == 1 && EdUiAlign(tops[0], mode);
    (void)EdUiBounds(&w, tops, n, b);
    for (int i = 0; i < n; ++i) {
        const MagScreenRect r = EdUiAbs(&w, tops[i]);
        MagScreenItem* it = &w.item[tops[i]];
        if (mode == 0) it->x += b[0] - r.x;
        else if (mode == 1) it->x += (f32)(int)((b[0] + b[2] - r.w) * 0.5f - r.x);
        else if (mode == 2) it->x += b[2] - r.w - r.x;
        else if (mode == 3) it->y += b[1] - r.y;
        else if (mode == 4) it->y += (f32)(int)((b[1] + b[3] - r.h) * 0.5f - r.y);
        else it->y += b[3] - r.h - r.y;
    }
    return EdUiCommit(&w);
}
static bool EdUiSpread(const int* list, int n, bool down) { // aralarindaki bosluk esit; uctakiler yerinde
    static MagScreenDef w;
    int tops[MAG_SCREEN_ITEMS];
    if (!EdUiBegin(&w)) return false;
    n = EdUiTops(&w, list, n, tops);
    if (n < 3) return EdFail("Dağıtmak için en az üç öğe seç.");
    for (int i = 0; i < n; ++i) // yerine gore sirala
        for (int k = i + 1; k < n; ++k) {
            const MagScreenRect a = EdUiAbs(&w, tops[i]), b = EdUiAbs(&w, tops[k]);
            if (down ? b.y < a.y : b.x < a.x) {
                const int t = tops[i];
                tops[i] = tops[k], tops[k] = t;
            }
        }
    const MagScreenRect first = EdUiAbs(&w, tops[0]), last = EdUiAbs(&w, tops[n - 1]);
    f32 sum = 0;
    for (int i = 0; i < n; ++i) sum += down ? EdUiAbs(&w, tops[i]).h : EdUiAbs(&w, tops[i]).w;
    const f32 gap = ((down ? last.y + last.h - first.y : last.x + last.w - first.x) - sum) / (f32)(n - 1);
    f32 at = down ? first.y : first.x;
    for (int i = 0; i < n; ++i) {
        const MagScreenRect r = EdUiAbs(&w, tops[i]);
        const f32 to = floorf(at + 0.5f);
        if (i && i < n - 1) *(down ? &w.item[tops[i]].y : &w.item[tops[i]].x) += to - (down ? r.y : r.x);
        at += (down ? r.h : r.w) + gap;
    }
    return EdUiCommit(&w);
}
// Baska panele: ekrandaki yeri ve ankraji kalir.
static void EdUiAdopt(MagScreenDef* w, int i, int parent) {
    const MagScreenRect r = EdUiAbs(w, i), p = EdUiAbs(w, parent);
    MagScreenItem* it = &w->item[i];
    it->parent = parent;
    it->x = (f32)(int)(r.x - p.x - (f32)(it->anchor % 3) * 0.5f * (p.w - r.w));
    it->y = (f32)(int)(r.y - p.y - (f32)(it->anchor / 3) * 0.5f * (p.h - r.h));
}
// Alinanlar (bloklar) kalanlarin arasina, "before" numarali ogenin onune (-1: en sona) dizilir.
static bool EdUiMoveBlock(MagScreenDef* w, const bool take[MAG_SCREEN_ITEMS], int before) {
    int order[MAG_SCREEN_ITEMS], n = 0;
    for (int i = 0; i <= w->count; ++i) {
        if (i == before || (before < 0 && i == w->count))
            for (int k = 0; k < w->count; ++k)
                if (take[k]) order[n++] = k;
        if (i < w->count && !take[i]) order[n++] = i;
    }
    return EdScreenOrder(w, order, n);
}
// Agacta birakma: parent'in icine, before'un onune (-1: icindekilerin sonuna = en one). Donus: ogenin yeni numarasi.
static int EdUiPlaceIn(int i, int parent, int before) {
    static MagScreenDef w;
    static bool take[MAG_SCREEN_ITEMS];
    if (!EdUiBegin(&w) || i < 0 || i >= w.count) return -1;
    i = EdUiRoot(&w, i);
    if (parent >= 0 && (parent >= w.count || w.item[parent].kind != SC_PANEL)) return EdFail("Öğe yalnız panelin içine konur."), -1;
    if (parent >= 0 && w.item[parent].use) return EdFail("Bileşenin içine öğe eklemek için bileşeni aç."), -1;
    if (parent == i || (parent >= 0 && EdUiInside(&w, parent, i))) return EdFail("Panel kendi içine konamaz."), -1;
    if (w.component && parent < 0 && i) return EdFail("Bileşende her şey ilk panelin içinde durur."), -1;
    char name[32];
    strcpy_s(name, sizeof(name), w.item[i].name);
    EdUiAdopt(&w, i, parent);
    (void)EdUiBlock(&w, &i, 1, take);
    if (before >= 0 && take[before]) return i; // kendi yeri
    if (before < 0 && parent >= 0) { // panelin son cocugunun arkasina
        int last = parent;
        for (int k = 0; k < w.count; ++k)
            if (!take[k] && EdUiInside(&w, k, parent)) last = k;
        before = last + 1;
        while (before < w.count && take[before]) ++before;
        if (before >= w.count) before = -1;
    }
    if (!EdUiMoveBlock(&w, take, before) || !EdUiCommit(&w)) return -1;
    for (int k = 0; k < ed_ui.def.count; ++k)
        if (!strcmp(ed_ui.def.item[k].name, name)) return k;
    return -1;
}
// Sira (cizim): 0 bir one, 1 bir arkaya, 2 en one, 3 en arkaya; ayni panelin icinde.
static int EdUiRaise(int i, int how) {
    const MagScreenDef* d = &ed_ui.def;
    if (!ed_ui.ok || i < 0 || i >= d->count) return -1;
    i = EdUiRoot(d, i);
    int sib[MAG_SCREEN_ITEMS], n = 0, at = 0;
    for (int k = 0; k < d->count; ++k)
        if (d->item[k].parent == d->item[i].parent && EdUiRoot(d, k) == k) {
            if (k == i) at = n;
            sib[n++] = k;
        }
    if (how == 0 ? at == n - 1 : how == 1 ? at == 0 : false) return i;
    const int before = how == 0 ? (at + 2 < n ? sib[at + 2] : -1) : how == 1 ? sib[at - 1] : how == 2 ? -1 : at ? sib[0] : i;
    return EdUiPlaceIn(i, d->item[i].parent, before);
}
// Grupla: gorunmez panel (look=hidden) secimin dis kutusunda, secilenler icinde. Donus: grubun numarasi.
static int EdUiGroupOn(MagScreenDef* w, const int* list, int n) {
    static bool take[MAG_SCREEN_ITEMS];
    int tops[MAG_SCREEN_ITEMS], order[MAG_SCREEN_ITEMS], k = 0;
    n = EdUiTops(w, list, n, tops);
    if (!n) return EdFail("Önce öğe seç."), -1;
    if (w->count == MAG_SCREEN_ITEMS) return EdFail("En çok 160 öğe."), -1;
    int parent = w->item[tops[0]].parent, last = 0;
    for (int i = 1; i < n; ++i)
        if (w->item[tops[i]].parent != parent) parent = w->component ? 0 : -1;
    if (w->component && parent < 0) return EdFail("Bileşenin ilk paneli gruplanmaz."), -1;
    f32 b[4];
    (void)EdUiBounds(w, tops, n, b);
    (void)EdUiBlock(w, tops, n, take);
    for (int i = 0; i < w->count; ++i)
        if (take[i]) last = i;
    const int g = w->count++; // once sona, sonra sirasina
    MagScreenItem* it = &w->item[g];
    memset(it, 0, sizeof(*it));
    const MagScreenRect p = EdUiAbs(w, parent);
    it->kind = SC_PANEL, it->parent = parent, it->look = 1, it->size = 1, it->max = 100, it->rows = 4, it->focus = g;
    it->x = b[0] - p.x, it->y = b[1] - p.y, it->w = fmaxf(8, b[2] - b[0]), it->h = fmaxf(8, b[3] - b[1]);
    --w->count;
    const bool named = EdUiFreshName(w, "grup", it->name);
    ++w->count;
    if (!named) return -1;
    char name[32];
    strcpy_s(name, sizeof(name), it->name);
    // Sira: once parent'i yazilmamis ogeler dogru cizilsin diye grup, icindekilerin en ondekinin yerine.
    for (int i = 0; i < g; ++i) {
        if (!take[i]) order[k++] = i;
        if (i == last) {
            order[k++] = g;
            for (int j = 0; j < g; ++j)
                if (take[j]) order[k++] = j;
        }
    }
    static int from[MAG_SCREEN_ITEMS];
    for (int i = 0; i < n; ++i) from[i] = tops[i];
    if (!EdScreenOrder(w, order, k)) return -1;
    int now = -1;
    for (int i = 0; i < w->count; ++i)
        if (!strcmp(w->item[i].name, name)) now = i;
    for (int i = 0; i < n; ++i) {
        int at = -1;
        for (int j = 0; j < k; ++j)
            if (order[j] == from[i]) at = j;
        EdUiAdopt(w, at, now);
    }
    return now;
}
static int EdUiGroup(const int* list, int n) {
    static MagScreenDef w;
    if (!EdUiBegin(&w)) return -1;
    const int g = EdUiGroupOn(&w, list, n);
    return g >= 0 && EdUiCommit(&w) ? g : -1;
}
static bool EdUiUngroup(int panel) { // panel gider, icindekiler yerinde kalir
    static MagScreenDef w;
    int order[MAG_SCREEN_ITEMS], n = 0;
    if (!EdUiBegin(&w) || panel < 0 || panel >= w.count || w.item[panel].kind != SC_PANEL) return EdFail("Grup ya da panel seç.");
    if (w.item[panel].use) return EdFail("Bileşenden ayırmak için: Bileşenden ayır.");
    if (w.component && !panel) return EdFail("Bileşenin ilk paneli çözülmez.");
    for (int i = 0; i < w.count; ++i) {
        if (w.item[i].parent == panel) EdUiAdopt(&w, i, w.item[panel].parent);
        if (i != panel) order[n++] = i;
    }
    return EdScreenOrder(&w, order, n) && EdUiCommit(&w);
}
// --- Bilesen ---------------------------------------------------------------------------------------------------------
static bool EdUiIsComponent(int asset) { // dosyanin basliginda "component true"
    static struct {
        unsigned revision;
        int count;
        signed char on[MAG_CONTENT_LIMIT];
    } seen = {0xFFFFFFFFu, 0, {0}};
    if (asset < 0 || asset >= ed.project.count || ed.project.entries[asset].type != MAG_CONTENT_UI) return false;
    if (seen.revision != ed_revision || seen.count != ed.project.count) {
        seen.revision = ed_revision, seen.count = ed.project.count;
        memset(seen.on, -1, sizeof(seen.on));
    }
    if (seen.on[asset] < 0) {
        static char text[EX_BYTES];
        wchar_t path[1024];
        seen.on[asset] = MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) && EdRead(path, text, sizeof(text)) &&
                         strstr(text, "\ncomponent true") != NULL;
    }
    return seen.on[asset] == 1;
}
static int EdUiComponents(int* out, int cap) {
    int n = 0;
    for (int i = 0; i < ed.project.count && n < cap; ++i)
        if (EdUiIsComponent(i)) out[n++] = i;
    return n;
}
// Secimden bilesen: ui.<ad> dosyasi olusur, secim onun ilk yeri olur. Donus: bilesenin icerik sirasi.
static int EdUiMakeComponent(const int* list, int n, const char* name) {
    static MagScreenDef w, comp;
    static bool take[MAG_SCREEN_ITEMS];
    static char text[EX_BYTES];
    int tops[MAG_SCREEN_ITEMS];
    if (!EdUiBegin(&w)) return -1;
    if (w.component) return EdFail("Bileşenin içine bileşen konmaz."), -1;
    n = EdUiTops(&w, list, n, tops);
    if (!n) return EdFail("Önce öğe seç."), -1;
    int root = tops[0];
    if (n > 1 || w.item[root].kind != SC_PANEL) root = EdUiGroupOn(&w, tops, n);
    if (root < 0) return -1;
    if (w.item[root].use) return EdFail("Bu zaten bir bileşen."), -1;
    // Blok ard arda dursun.
    (void)EdUiBlock(&w, &root, 1, take);
    int last = root, before;
    char root_name[32];
    strcpy_s(root_name, sizeof(root_name), w.item[root].name);
    for (int i = 0; i < w.count; ++i)
        if (take[i]) last = i;
    for (before = last + 1; before < w.count && take[before]; ++before) {}
    if (!EdUiMoveBlock(&w, take, before < w.count ? before : -1)) return -1;
    for (int i = 0; i < w.count; ++i)
        if (!strcmp(w.item[i].name, root_name)) root = i;
    int count = 1;
    while (root + count < w.count && EdUiInside(&w, root + count, root)) ++count;
    // Bilesen dosyasi: ayni tema, panel ortada.
    comp = w;
    comp.count = count, comp.uses = 0, comp.component = true, comp.modal = comp.back = false;
    comp.backdrop[0] = 0, comp.enter = comp.enter_ms = 0;
    for (int i = 0; i < count; ++i) {
        MagScreenItem* it = &comp.item[i];
        *it = w.item[root + i];
        it->use = it->own = 0, it->focus = i;
        it->parent = i ? it->parent - root : -1;
        if (!i) it->x = it->y = 0, it->anchor = 4, it->page = 0, it->show[0] = it->enable[0] = 0;
    }
    if (!EdScreenWrite(&comp, text, sizeof(text))) return -1;
    char stem[64], ref[80], id[80], file[96], place[32];
    EdNameFromText(name && name[0] ? name : root_name, stem, sizeof(stem));
    for (int k = 1;; ++k) {
        snprintf(id, sizeof(id), k == 1 ? "ui.%.40s" : "ui.%.40s_%d", stem, k);
        snprintf(ref, sizeof(ref), "@%s", id);
        if (EdFindAsset(ref) < 0) break;
        if (k == 99) return EdFail("Bileşene ad bulunamadı."), -1;
    }
    snprintf(file, sizeof(file), "screens/%s.mag", id + 3);
    const int host = ed_ui.asset;
    const MagScreenItem keep = w.item[root];
    const int asset = EdRegisterContent(MAG_CONTENT_UI, id, file, text, NULL);
    if (asset < 0) return -1;
    // Eski blogun yerine "use".
    mag_project = ed.project;
    MagDataSession(mag_data_session);
    MagScreensReset();
    static MagScreenDef made;
    memset(&made, 0, sizeof(made));
    char why[200];
    const MagScreenDef* read = MagScreenComponent(ref, why);
    if (!read) return EdFail(why), -1;
    size_t longest = 0;
    for (int i = 1; i < read->count; ++i) longest = max(longest, strlen(read->item[i].name) + 1);
    snprintf(place, sizeof(place), "%.*s", (int)(longest < 27 ? 31 - longest : 4), id + 3);
    for (int i = 0; i < count; ++i) w.item[root + i].name[0] = 0; // yerine gelenin adi bunlarla cakismaz
    if (!EdUiFreshName(&w, place, place) || !MagScreenPlace(&made, read, ref, place, (int)keep.x, (int)keep.y, 0))
        return EdFail(made.error[0] ? made.error : "Öğe adları çok uzun: kısalt."), -1;
    if (read->count != count || w.uses == MAG_SCREEN_USES) return EdFail("Bileşen yerine konamadı."), -1;
    int uses = 0, later = 0;
    for (int u = 0; u < w.uses; ++u) {
        if (w.use[u].first >= root && w.use[u].first < root + count) continue; // icindekiler dosyaya duz yazildi
        if (w.use[u].first < root) ++later;
        w.use[uses++] = w.use[u];
    }
    memmove(&w.use[later + 1], &w.use[later], (size_t)(uses - later) * sizeof(w.use[0]));
    w.use[later] = made.use[0];
    w.use[later].first = root;
    w.uses = uses + 1;
    for (int i = 0; i < count; ++i) {
        MagScreenItem* it = &w.item[root + i];
        *it = made.item[i];
        it->focus += root;
        it->parent = i ? it->parent + root : keep.parent;
        if (!i) it->anchor = keep.anchor, it->page = keep.page, strcpy_s(it->show, 64, keep.show), strcpy_s(it->enable, 64, keep.enable);
    }
    for (int u = 0; u < w.uses; ++u)
        for (int i = 0; i < w.use[u].count; ++i) w.item[w.use[u].first + i].use = u + 1;
    ed_ui.asset = host;
    return EdUiCommit(&w) ? EdFindAsset(ref) : -1;
}
// Var olan bileseni ekrana koyar. Donus: panelin numarasi.
static int EdUiUse(int component, int parent, int x, int y) {
    static MagScreenDef w;
    char ref[80], place[32], why[200];
    if (!EdUiIsComponent(component)) return EdFail("Bileşen seç."), -1;
    if (!EdUiBegin(&w)) return -1;
    if (w.component) return EdFail("Bileşenin içine bileşen konmaz."), -1;
    snprintf(ref, sizeof(ref), "@%s", ed.project.entries[component].id);
    const MagScreenDef* read = MagScreenComponent(ref, why);
    if (!read) return EdFail(why), -1;
    size_t longest = 0;
    for (int i = 1; i < read->count; ++i) longest = max(longest, strlen(read->item[i].name) + 1);
    snprintf(place, sizeof(place), "%.*s", (int)(longest < 25 ? 28 - longest : 3), ed.project.entries[component].id + 3);
    if (parent >= 0 && (parent >= w.count || w.item[parent].kind != SC_PANEL || w.item[parent].use)) parent = -1;
    const int at = w.count;
    if (!EdUiFreshName(&w, place, place) || !MagScreenPlace(&w, read, ref, place, x / 4 * 4, y / 4 * 4, 0)) return EdFail(w.error), -1;
    w.item[at].parent = parent;
    return EdUiCommit(&w) ? at : -1;
}
static bool EdUiDetach(int i) { // bu yer siradan ogelere doner; bilesen degisince artik degismez
    static MagScreenDef w;
    if (!EdUiBegin(&w) || i < 0 || i >= w.count || !w.item[i].use) return EdFail("Bileşenden gelen bir öğe seç.");
    const int u = w.item[i].use - 1;
    for (int k = 0; k < w.count; ++k)
        if (w.item[k].use == u + 1) w.item[k].use = w.item[k].own = 0;
        else if (w.item[k].use > u + 1) --w.item[k].use;
    memmove(&w.use[u], &w.use[u + 1], (size_t)(w.uses - u - 1) * sizeof(w.use[0]));
    --w.uses;
    return EdUiCommit(&w);
}
static bool EdUiExpected(const MagScreenDef* d, int i, MagScreenItem* out) { // ogenin bilesendeki hali (bu yerdeki adi ve yeriyle)
    char why[200];
    const MagScreenUse* u = d->item[i].use ? &d->use[d->item[i].use - 1] : NULL;
    const MagScreenDef* read = u ? MagScreenComponent(u->ref, why) : NULL;
    if (!read || i - u->first >= read->count) return false;
    *out = read->item[i - u->first];
    const MagScreenItem* it = &d->item[i];
    out->use = it->use, out->parent = it->parent, out->x = it->x, out->y = it->y, out->anchor = it->anchor, out->line = it->line;
    out->focus += u->first;
    strcpy_s(out->name, sizeof(out->name), it->name);
    return true;
}
static bool EdUiChanged(int i) { // bu yerde bilesenden farkli mi
    static EdScreenPair a[ED_SCREEN_PAIRS], b[ED_SCREEN_PAIRS];
    MagScreenItem from;
    if (!ed_ui.ok || i < 0 || i >= ed_ui.def.count || !ed_ui.def.item[i].use || !EdUiExpected(&ed_ui.def, i, &from)) return false;
    const int n = EdScreenPairs(&ed_ui.def.item[i], a), m = EdScreenPairs(&from, b);
    if (n != m) return true;
    for (int k = 0; k < n; ++k)
        if (strcmp(a[k].key, b[k].key) || strcmp(a[k].value, b[k].value)) return true;
    return false;
}
static bool EdUiRevert(int i) {
    static MagScreenDef w;
    MagScreenItem from;
    if (!EdUiBegin(&w) || i < 0 || i >= w.count || !EdUiExpected(&w, i, &from)) return EdFail("Bileşenden gelen bir öğe seç.");
    w.item[i] = from;
    return EdUiCommit(&w);
}
// Bilesendeki ogenin adi degisti: kullanan ekranlarda "eski." -> "yeni.".
static bool EdUiRenameInHosts(int component, const char* from, const char* to) {
    static char text[EX_BYTES], out[EX_BYTES];
    char ref[80], old[40], now[40];
    if (component < 0) return true;
    snprintf(ref, sizeof(ref), " @%s ", ed.project.entries[component].id);
    snprintf(old, sizeof(old), " %s.", from);
    snprintf(now, sizeof(now), " %s.", to);
    for (int a = 0; a < ed.project.count; ++a) {
        wchar_t path[1024];
        if (ed.project.entries[a].type != MAG_CONTENT_UI || a == component) continue;
        if (!MagEditorAssetPath(ed.project.entries[a].file, path, 1024) || !EdRead(path, text, sizeof(text)) || !strstr(text, ref)) continue;
        size_t at = 0;
        bool changed = false;
        out[0] = 0;
        for (const char* row = text; *row;) {
            const char* end = strchr(row, '\n');
            const size_t len = end ? (size_t)(end - row) + 1 : strlen(row);
            const char* link = strstr(row, ref);
            const bool use = !strncmp(row, "use ", 4) && link && link < row + len;
            for (const char* p = row; p < row + len;) {
                if (use && !strncmp(p, old, strlen(old))) {
                    if (!AseAppend(out, sizeof(out), &at, "%s", now)) return EdFail("Ekran dosyası çok büyük.");
                    p += strlen(old), changed = true;
                } else if (!AseAppend(out, sizeof(out), &at, "%c", *p++))
                    return EdFail("Ekran dosyası çok büyük.");
            }
            row += len;
        }
        if (changed && !EdWriteText(path, out)) return EdFail("Ekran dosyası yazılamadı.");
    }
    MagDataSession(mag_data_session);
    MagScreensReset();
    return true;
}
// --- Gezinme ---------------------------------------------------------------------------------------------------------
static void EdUiNavText(const MagScreenDef* d, const MagScreenNavIssue* v, char* out, size_t cap) { // bulgu (screens.c) Turkce
    char a[96] = "", b[96] = "";
    if (v->item >= 0) MagUTF8Copy(a, sizeof(a), d->item[v->item].text[0] ? d->item[v->item].text : d->item[v->item].name);
    if (v->kind == MAG_NAV_OVERLAP) MagUTF8Copy(b, sizeof(b), d->item[v->other].text[0] ? d->item[v->other].text : d->item[v->other].name);
    if (v->kind == MAG_NAV_ARROWS) snprintf(out, cap, "\"%s\" öğesine ok tuşlarıyla ulaşılmıyor (fare ve Tab ulaşır).", a);
    else if (v->kind == MAG_NAV_IDLE) snprintf(out, cap, "\"%s\" düğmesi bir şey yapmıyor: Eylem seç.", a);
    else if (v->kind == MAG_NAV_OVERLAP) snprintf(out, cap, "\"%s\" ile \"%s\" üst üste: tık yanlış olana gidebilir.", a, b);
    else if (v->kind == MAG_NAV_PAGE) snprintf(out, cap, "%d. sayfayı açan düğme yok (eylem page:%d ya da page:next).", v->other, v->other);
    else snprintf(out, cap, "Bu ekran oyunu durduruyor ama kapatan düğmesi yok ve P ile kapanmıyor.");
}
// Tab sirasi yerlesime gore: yukaridan asagiya, ayni satirda soldan saga.
static bool EdUiFixOrder(void) {
    static MagScreenDef w;
    int list[MAG_SCREEN_ITEMS], n = 0;
    if (!EdUiBegin(&w)) return false;
    for (int i = 0; i < w.count; ++i)
        if (MagScreenFocusable(&w.item[i]) && !w.item[i].use) list[n++] = i;
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0; --k) {
            const MagScreenRect a = EdUiAbs(&w, list[k - 1]), b = EdUiAbs(&w, list[k]);
            const f32 ay = a.y + a.h * 0.5f, by = b.y + b.h * 0.5f, line = fminf(a.h, b.h) * 0.5f;
            const bool swap = fabsf(ay - by) <= line ? b.x < a.x : by < ay;
            if (!swap) break;
            const int t = list[k];
            list[k] = list[k - 1], list[k - 1] = t;
        }
    int order[MAG_SCREEN_ITEMS]; // yalniz odaklananlar yer degistirir; numaralari ayni kumeden
    memcpy(order, list, sizeof(order));
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0 && order[k] < order[k - 1]; --k) {
            const int t = order[k];
            order[k] = order[k - 1], order[k - 1] = t;
        }
    for (int i = 0; i < n; ++i) w.item[list[i]].focus = order[i];
    return EdUiCommit(&w);
}
