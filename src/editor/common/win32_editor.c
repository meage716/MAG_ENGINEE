#include <commdlg.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shlobj.h>
static bool ExWorkspaceClose(bool ask);
static void ExWorkspaceOpen(int asset);
static void ExWorkspaceBook(void);
static void ExWorkspaceNotes(void);
static void ExInit(HINSTANCE instance);
static void ExLayout(void);
static bool ExToolbar(int id);
static void ExTick(void);
static bool ExKey(MSG* msg);
static bool ExProbe(const char* mode);
// Native text controls provide Unicode editing; the scene uses the real software renderer.
enum {
    ED_OPEN = 100,
    ED_SAVE,
    ED_UNDO,
    ED_REDO,
    ED_ADD,
    ED_DUP,
    ED_DELETE,
    ED_FIT,
    ED_GRID,
    ED_PLAY,
    ED_ROLE,
    ED_SEARCH,
    ED_ASSETS,
    ED_OBJECTS,
    ED_APPLY,
    ED_COLOR,
    ED_USES,
    ED_PAUSE,
    ED_WRITEBACK,
    ED_LINKS,
    ED_LINK_KIND,
    ED_LINK_FN,
    ED_LINK_SET,
    ED_LINK_REMOVE,
    ED_LINK_CODE,
    ED_LINK_RENAME,
    ED_NEW_ROOM,
    ED_NEW_ITEM,
    ED_ENTRY,
    ED_NEW_CHARACTER,
    ED_TEMPLATE,
    ED_ALIGN,
    ED_ADD_DOOR,
    ED_ADD_AREA,
    ED_WALLS,
    ED_TARGET,
    ED_NEW_PROJECT,
    ED_CONTENT,
    ED_C_IMPORT,
    ED_C_RENAME,
    ED_C_DUPLICATE,
    ED_C_REIMPORT,
    ED_C_USES,
    ED_C_DELETE,
    ED_C_ANIMATION,
    ED_C_ASEPRITE,
    ED_C_TILEMAP,
    ED_C_ASE_REIMPORT,
    ED_C_BOOK,
    ED_C_GRAPH,
    ED_PROBLEMS,
    ED_PROBLEM_LIST,
    ED_LAYERS,
    ED_LAYER,
    ED_LV_HIDE,
    ED_LV_HIDE1,
    ED_LV_HIDE2,
    ED_LV_LOCK,
    ED_LV_LOCK1,
    ED_LV_LOCK2,
    ED_STORY,
    ED_C_FONT,
    ED_C_LANG,
    ED_C_SCREEN,
    ED_C_READY,
    ED_PROPERTIES = 200
};
enum { ED_METRICS = 290 }; // Olcum paneli (22.2a)
// Yeni kabuk (25.1a, win32_shell.c): baslangic ekrani ve rol ekranlari; klasik gorunume gecis ve geri donus.
static void ShWin32FlushFields(void);
enum { ED_SHELL = 291 };
static void ShWin32Init(HINSTANCE instance);
static void ShWin32Show(bool show);
static void EdOpenLast(void); // win32_shell.c: acilista son proje
static void EdCrashInstall(void); // win32_shell.c: cokme raporu
static void ShWin32Resize(void);
static bool ShWin32Route(MSG* msg);
static bool ShWin32Probe(void);
static bool ShWin32PreviewProbe(void);
static bool ShWin32LevelProbe(void);
static bool ShWin32AnimatorProbe(void);
static void ShWin32Timer(void); // canli onizlemenin karesi (25.2a)
static HANDLE ShWin32PaceTimer(void);
static bool ShWin32PaceWait(HANDLE pace);
// Ortak Geri al / Yinele (25.1b, win32_workspace_window.c): oda, icerik ve dosya adimlari tek sirada.
static void EdUndoAction(bool redo);
static bool ed_metrics_open;
static HWND ed_window, ed_canvas, ed_assets, ed_objects, ed_uses, ed_search, ed_role, ed_status, ed_fields[7], ed_labels[7],
    ed_info, ed_play_button;
static void SbTick(void);
static void SbOpen(void); // film seridi penceresi (win32_storyboard.c)
// Oda yapisi: kapi hedef odasi listesi ve surukleme (editor_structure.c).
static HWND ed_target, ed_layer, ed_problem_list;
static bool ed_problems_open;
static int ed_problem_rows[128];
static int ed_target_rows[64];
static bool ed_sdrag;
static f32 ed_sdrag_dx, ed_sdrag_dy;
static EdDoor ed_sdoor;
static EdArea ed_sarea;
static EdSpawn ed_sspawn;
static HWND ed_links_list, ed_link_kind, ed_link_fn, ed_pause_button, ed_entry, ed_align;
static bool ed_band, ed_band_add;
static f32 ed_band_x0, ed_band_y0, ed_band_x1, ed_band_y1;
static int ed_link_rows[ED_LINK_LIMIT + 8];
static bool ed_live_drag;
static int ed_live_index;
static f32 ed_live_dx, ed_live_dy;
static const char* ed_link_kinds[] = {"use", "enter", "exit", "arrive", "hurt", "death", "done", "fail", "cancel"};
static HFONT ed_font;
static int ed_asset_rows[128], ed_use_rows[128];
static bool ed_refreshing, ed_pending, ed_grid = true, ed_drag, ed_pan;
static f32 ed_zoom = 0.5f, ed_origin_x = 20, ed_origin_y = 20, ed_drag_dx, ed_drag_dy;
static int ed_drag_x, ed_drag_y, ed_pan_x, ed_pan_y;
static ULONGLONG ed_tick;
static double ed_accumulator;
static GameOffscreenBuffer ed_buffer;
static GameInput ed_input;
static const wchar_t* ed_roles[] = {L"Tasarımcı", L"Animatör", L"Senarist", L"UI/UX", L"Simülasyoncu", L"Yazılımcı"};
static void EdWide(const char* in, wchar_t* out, int capacity) {
    if (!MultiByteToWideChar(CP_UTF8, 0, in, -1, out, capacity)) out[0] = 0;
}
static void EdStatus(void) {
    wchar_t text[640], detail[256], group[96];
    EdWide(ed.error, detail, 256);
    int marked = ed.loaded ? EdMarkCount() : 0;
    swprintf_s(group, 96, L"%d nesne seçili: sürükle, Hizala, Çoğalt, Sil, Şablon yap (birincil)", marked);
    const wchar_t* state =
        ed.error[0]       ? detail
        : ed_dll.building ? L"C kodu derleniyor... (build/game/build.log)"
        : ed.playing
            ? (ed.paused ? L"Duraklatıldı: nesneyi sürükle, sonra Kaynağa yaz. Belge ancak o zaman değişir."
               : ed.play_c
                   ? L"Oyun çalışıyor (C/DLL): src/game kaydedilince kod anında yüklenir, oyun durumu korunur. Belge değişmez."
               : ed.play_entry >= 0 ? L"Oyun çalışıyor (script.main): WASD, Shift, E, P, Space. Belge değişmez."
                                    : L"Önizleme: WASD / Shift. Belge değişmez.")
        : ed.pick_kind == ED_PICK_DOOR ? L"Kapı: sürükle (en yakın kenara geçer); hedef oda ve Kullan olayı sağda. Delete: sil"
        : ed.pick_kind == ED_PICK_AREA ? L"Alan: sürükle; ad, ölçü, Girince/Çıkınca olayları sağda. Delete: sil"
        : ed.pick_kind == ED_PICK_SPAWN
            ? L"Şablondan nesne: sürükle; ad, konum, şablon ve nesneye özel farklar (alan=değer) sağda. Şablon değişince farklar korunur. Delete: sil"
        : marked > 1 ? group
                     : L"Sol sürükle: taşı   Ctrl+tık / boşta sürükle: çoklu seçim   Sağ sürükle: kaydır   Tekerlek: yakınlaştır";
    swprintf_s(text, 640, L"%ls   |   %hs%ls   |   %ls", ed_roles[ed.role], ed.file, EdDirty() ? L" *" : L"", state);
    SetWindowTextW(ed_status, text);
}
static HWND EdControl(const wchar_t* type, const wchar_t* label, DWORD style, int id, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(!wcscmp(type, L"EDIT") ? WS_EX_CLIENTEDGE : 0, type, label, WS_CHILD | WS_VISIBLE | style, x, y, w,
                             h, ed_window, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)ed_font, TRUE);
    return c;
}
static void EdNumber(HWND field, int n) {
    wchar_t text[32];
    swprintf_s(text, 32, L"%d", n);
    SetWindowTextW(field, text);
}
static bool EdInteger(HWND field, int base, int maximum, int* result) {
    wchar_t text[64], *end;
    GetWindowTextW(field, text, 64);
    errno = 0;
    long value = wcstol(text, &end, base);
    if (errno || end == text || *end || value < 0 || value > maximum) return false;
    *result = (int)value;
    return true;
}
// Nesne secilince kalici ad alani daralir, yanina katman secimi gelir (yalniz sahne gorunurken).
static void EdPlaceLayerBox(void) {
    RECT r;
    GetClientRect(ed_window, &r);
    int right = r.right - 264;
    bool show = ed.loaded && ed.selected >= 0 && (GetWindowLongW(ed_canvas, GWL_STYLE) & WS_VISIBLE) != 0;
    MoveWindow(ed_fields[0], right, 104, show ? 150 : 244, 25, TRUE);
    MoveWindow(ed_layer, right + 154, 104, 90, 200, TRUE);
    ShowWindow(ed_layer, show ? SW_SHOW : SW_HIDE);
}
static void EdProperties(void) {
    ed_refreshing = true;
    ed_pending = false;
    EdStructureRefresh();
    bool object = ed.loaded && ed.selected >= 0, door = ed.loaded && ed.pick_kind == ED_PICK_DOOR,
         area = ed.loaded && ed.pick_kind == ED_PICK_AREA, spawn = ed.loaded && ed.pick_kind == ED_PICK_SPAWN,
         editable = ed.loaded && !ed.playing;
    MagLayoutProp* p = object ? &ed.doc.props[ed.selected] : NULL;
    const wchar_t* object_labels[] = {L"Kalıcı ad",       L"X", L"Y (ayak kutusu)", L"Genişlik", L"Derinlik", L"Renk (RGB hex)",
                                      L"Görsel (@kimlik)"};
    const wchar_t* room_labels[] = {L"Oda",
                                    L"Başlangıç X",
                                    L"Başlangıç Y",
                                    L"Oda genişliği",
                                    L"Oda yüksekliği",
                                    L"Arka plan (hex)",
                                    L"Başlık (oda girişinde)"};
    const wchar_t* door_labels[] = {
        L"Kapı",      L"Kenar: left / right / top / bottom",  L"Kenar boyunca konum",
        L"Hedef oda", L"Kullan olayı (boşsa doğrudan geçer)", L"Kilit: anahtar eşya (@item.ad, boş: yok)",
        L""};
    const wchar_t* area_labels[] = {
        L"Alan adı", L"X", L"Y", L"Genişlik", L"Derinlik", L"Girince olayı (enter)", L"Çıkınca olayı (exit)"};
    const wchar_t* spawn_labels[] = {L"Ad (şablondan nesne)",
                                     L"X",
                                     L"Y",
                                     L"Şablon (@template.ad)",
                                     L"Nesneye özel farklar: alan=değer (patrol=40,0)",
                                     L"",
                                     L""};
    const wchar_t** labels = door     ? door_labels
                             : area   ? area_labels
                             : spawn  ? spawn_labels
                             : object ? object_labels
                                      : room_labels;
    wchar_t text[300];
    for (int i = 0; i < 7; ++i) {
        SetWindowTextW(ed_labels[i], labels[i]);
        EnableWindow(ed_fields[i], editable && (door    ? (i == 1 || i == 2 || i == 4 || i == 5)
                                                : area  ? true
                                                : spawn ? i < 5
                                                        : i != 0));
    }
    if (door) {
        const EdDoor* d = &ed_doors[ed.pick];
        char head[64];
        sprintf_s(head, sizeof(head), "door %s %d", ed_sides[d->side], d->offset);
        EdWide(head, text, 300);
        SetWindowTextW(ed_fields[0], text);
        EdWide(ed_sides[d->side], text, 300);
        SetWindowTextW(ed_fields[1], text);
        EdNumber(ed_fields[2], d->offset);
        SetWindowTextW(ed_fields[3], L"");
        EdWide(d->use, text, 300);
        SetWindowTextW(ed_fields[4], text);
        EdWide(d->lock, text, 300);
        SetWindowTextW(ed_fields[5], text);
        SetWindowTextW(ed_fields[6], L"");
        SendMessageW(ed_target, CB_RESETCONTENT, 0, 0);
        int rows = 0, current = -1;
        for (int i = 0; i < ed.project.count && rows < 64; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_ROOM) {
                swprintf_s(text, 300, L"@%hs", ed.project.entries[i].id);
                if (!strcmp(d->target + 1, ed.project.entries[i].id)) current = rows;
                ed_target_rows[rows++] = i;
                SendMessageW(ed_target, CB_ADDSTRING, 0, (LPARAM)text);
            }
        SendMessageW(ed_target, CB_SETCURSEL, (WPARAM)current, 0);
    } else if (spawn) {
        const EdSpawn* s = &ed_spawns[ed.pick];
        char over[400];
        EdWide(s->name, text, 300);
        SetWindowTextW(ed_fields[0], text);
        EdNumber(ed_fields[1], s->x);
        EdNumber(ed_fields[2], s->y);
        EdWide(s->ref, text, 300);
        SetWindowTextW(ed_fields[3], text);
        EdSpawnOverridesLine(s, over, sizeof(over));
        EdWide(over, text, 300);
        SetWindowTextW(ed_fields[4], text);
        SetWindowTextW(ed_fields[5], L"");
        SetWindowTextW(ed_fields[6], L"");
    } else if (area) {
        const EdArea* a = &ed_areas[ed.pick];
        EdWide(a->name, text, 300);
        SetWindowTextW(ed_fields[0], text);
        EdNumber(ed_fields[1], a->x);
        EdNumber(ed_fields[2], a->y);
        EdNumber(ed_fields[3], a->w);
        EdNumber(ed_fields[4], a->d);
        EdWide(a->enter, text, 300);
        SetWindowTextW(ed_fields[5], text);
        EdWide(a->exit, text, 300);
        SetWindowTextW(ed_fields[6], text);
    } else {
        EdWide(object ? p->name : ed.file, text, 300);
        SetWindowTextW(ed_fields[0], text);
        EdNumber(ed_fields[1], object ? p->x : ed.doc.x);
        EdNumber(ed_fields[2], object ? p->y : ed.doc.y);
        EdNumber(ed_fields[3], object ? p->w : ed.doc.width);
        EdNumber(ed_fields[4], object ? p->d : ed.doc.height);
        swprintf_s(text, 300, L"%06X", object ? p->color : ed.doc.background);
        SetWindowTextW(ed_fields[5], text);
        char title[64];
        if (!object) EdTitle(title, sizeof(title));
        EdWide(object ? p->sprite : title, text, 300);
        SetWindowTextW(ed_fields[6], text);
    }
    // Kapi secilince hedef oda alani listeye donusur (yalniz sahne gorunurken).
    bool scene = (GetWindowLongW(ed_canvas, GWL_STYLE) & WS_VISIBLE) != 0;
    ShowWindow(ed_fields[3], scene && !door ? SW_SHOW : SW_HIDE);
    if (object) SendMessageW(ed_layer, CB_SETCURSEL, (WPARAM)(EdLayerOf(ed.extras, p->name) + 1), 0);
    EnableWindow(ed_layer, editable);
    EdPlaceLayerBox();
    ShowWindow(ed_target, scene && door ? SW_SHOW : SW_HIDE);
    EnableWindow(ed_target, editable);
    SendMessageW(GetDlgItem(ed_window, ED_WALLS), BM_SETCHECK, ed.loaded && EdWallsOn() ? BST_CHECKED : BST_UNCHECKED, 0);
    ed_refreshing = false;
    EdStatus();
}
static bool EdFieldText(HWND field, char* out, int capacity) {
    wchar_t w[300];
    GetWindowTextW(field, w, 300);
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, -1, out, capacity, NULL, NULL) > 0;
}
static bool EdApplyFields(void) {
    if (!ed_pending) return true;
    if (ed.playing || !ed.loaded) return false;
    EdStructureRefresh();
    if (ed.pick_kind == ED_PICK_DOOR) {
        EdDoor d = ed_doors[ed.pick];
        char side[16];
        if (!EdFieldText(ed_fields[1], side, 16) || (d.side = EdSideIndex(side)) < 0)
            return EdFail("Kapının duvarı: left, right, top ya da bottom.");
        if (!EdInteger(ed_fields[2], 10, 100000, &d.offset)) return EdFail("Kapının yeri (offset) geçerli bir sayı değil.");
        int t = (int)SendMessageW(ed_target, CB_GETCURSEL, 0, 0);
        if (t >= 0 && t < 64) sprintf_s(d.target, 64, "@%s", ed.project.entries[ed_target_rows[t]].id);
        if (!EdFieldText(ed_fields[4], d.use, 64) || !EdFieldText(ed_fields[5], d.lock, 64)) return EdFail("Ad çok uzun.");
        if (!EdSetDoor(ed.pick, &d)) return false;
        ed_pending = false;
        return true;
    }
    if (ed.pick_kind == ED_PICK_SPAWN) {
        EdSpawn s = ed_spawns[ed.pick];
        char over[300];
        if (!EdFieldText(ed_fields[0], s.name, 32) || !EdFieldText(ed_fields[3], s.ref, 64) ||
            !EdFieldText(ed_fields[4], over, 300))
            return EdFail("Yaratığın alanı çok uzun.");
        if (!MagLayoutName(s.name)) return EdFail("Yaratık adı: harf, rakam, _ ya da - (en fazla 31).");
        if (!EdInteger(ed_fields[1], 10, 100000, &s.x) || !EdInteger(ed_fields[2], 10, 100000, &s.y))
            return EdFail("Özellik sıfır ya da daha büyük bir sayı olmalı.");
        if (!EdSpawnParseOverrides(&s, over) || !EdSetSpawn(ed.pick, &s)) return false;
        ed_pending = false;
        return true;
    }
    if (ed.pick_kind == ED_PICK_AREA) {
        EdArea a = ed_areas[ed.pick];
        if (!EdFieldText(ed_fields[0], a.name, 32)) return EdFail("Alan adı: harf, rakam, _ ya da - (en fazla 31).");
        if (!EdInteger(ed_fields[1], 10, 100000, &a.x) || !EdInteger(ed_fields[2], 10, 100000, &a.y) ||
            !EdInteger(ed_fields[3], 10, 100000, &a.w) || !EdInteger(ed_fields[4], 10, 100000, &a.d))
            return EdFail("Özellik sıfır ya da daha büyük bir sayı olmalı.");
        if (!EdFieldText(ed_fields[5], a.enter, 64) || !EdFieldText(ed_fields[6], a.exit, 64))
            return EdFail("Olay adı çok uzun.");
        if (!EdSetArea(ed.pick, &a)) return false;
        ed_pending = false;
        return true;
    }
    int values[5];
    for (int i = 0; i < 5; ++i)
        if (!EdInteger(ed_fields[i + 1], i == 4 ? 16 : 10, i == 4 ? 0xFFFFFF : 100000, &values[i]))
            return EdFail("Özellik sıfır ya da daha büyük bir sayı olmalı.");
    MagLayout next = ed.doc;
    if (ed.selected >= 0) {
        MagLayoutProp* p = &next.props[ed.selected];
        p->x = values[0];
        p->y = values[1];
        p->w = values[2];
        p->d = values[3];
        p->color = (u32)values[4];
        if (!EdFieldText(ed_fields[6], p->sprite, 256)) return EdFail("Görsel başvurusu çok uzun.");
        if (!EdCommit(&next)) return false;
    } else {
        next.x = values[0];
        next.y = values[1];
        next.width = values[2];
        next.height = values[3];
        next.background = (u32)values[4];
        // Oda olculeri ve baslik ayni geri alma adimi; kapilar yeni olcuye gore denetlenir.
        char title[200], extras[ED_EXTRAS_BYTES];
        if (!EdFieldText(ed_fields[6], title, 200)) title[0] = 0;
        if (!EdTitleText(title, extras, sizeof(extras)) || !EdCommitAll(&next, extras)) return false;
    }
    ed_pending = false;
    return true;
}
static bool EdResolveDirty(void) {
    if (!ExWorkspaceClose(true)) return false;
    if (ed.playing) {
        EdStop();
        SetWindowTextW(ed_play_button, L"Oynat");
        EnableWindow(ed_pause_button, FALSE);
        EnableWindow(GetDlgItem(ed_window, ED_WRITEBACK), FALSE);
    }
    if (!EdApplyFields()) {
        EdStatus();
        return false;
    }
    if (!EdDirty()) return true;
    int choice = MessageBoxW(ed_window, L"Kaydedilmemiş sahne değişiklikleri var. Kaydedilsin mi?", L"MAG Engine",
                             MB_YESNOCANCEL | MB_ICONQUESTION);
    if (choice == IDCANCEL) return false;
    if (choice == IDYES) {
        if (!EdSave()) {
            EdStatus();
            return false;
        }
    } else {
        ed.doc = ed.saved;
        strcpy_s(ed.extras, sizeof(ed.extras), ed.saved_extras);
        ed_pending = false;
        EdDeleteDraft(ed.file);
    }
    return true;
}
static void EdFit(void) {
    RECT r;
    GetClientRect(ed_canvas, &r);
    if (!ed.loaded) return;
    ed_zoom = fminf((r.right - 40.0f) / ed.doc.width, (r.bottom - 40.0f) / ed.doc.height);
    ed_zoom = Clamp(ed_zoom, 0.005f, 4);
    ed_origin_x = ((f32)r.right - ed.doc.width * ed_zoom) * 0.5f;
    ed_origin_y = ((f32)r.bottom - ed.doc.height * ed_zoom) * 0.5f;
}
static bool EdRoleAccept(MagContentType type) {
    if (type == MAG_CONTENT_ROOM) return true;
    switch (ed.role) {
    case 1:
        return type == MAG_CONTENT_ANIMATION || type == MAG_CONTENT_ACTION || type == MAG_CONTENT_IMAGE ||
               type == MAG_CONTENT_SOUND;
    case 2:
        return type == MAG_CONTENT_CHARACTER || type == MAG_CONTENT_DIALOGUE || type == MAG_CONTENT_QUEST ||
               type == MAG_CONTENT_SCENARIO;
    case 3: return type == MAG_CONTENT_IMAGE || type == MAG_CONTENT_SETTINGS || type == MAG_CONTENT_SCRIPT;
    case 4: return type == MAG_CONTENT_SCENARIO || type == MAG_CONTENT_SCRIPT;
    case 5: return true;
    default:
        return type == MAG_CONTENT_IMAGE || type == MAG_CONTENT_ITEM || type == MAG_CONTENT_SETTINGS ||
               type == MAG_CONTENT_TEMPLATE;
    }
}
static void EdAssetLabel(int asset, wchar_t* label, size_t cap) {
    const MagContent* a = &ed.project.entries[asset];
    if (ed.role == 5) {
        swprintf_s(label, cap, L"%hs [%hs]", a->id, mag_content_types[a->type]);
        return;
    }
    static const char* ids[] = {"room.office",     "room.hall",  "room.arena",  "anim.hero",  "anim.enemy",   "anim.media",
                                "ui.editor_panel", "image.hero", "image.enemy", "image.desk", "image.cabinet"};
    static const wchar_t* names[] = {L"Ofis",
                                     L"Koridor",
                                     L"Dövüş odası",
                                     L"Oyuncu animasyonları",
                                     L"Düşman animasyonları",
                                     L"Olaylı animasyon örneği",
                                     L"Örnek arayüz paneli",
                                     L"Oyuncu görseli",
                                     L"Düşman görseli",
                                     L"Masa görseli",
                                     L"Dolap görseli"};
    for (int i = 0; i < 11; ++i)
        if (!strcmp(a->id, ids[i])) {
            swprintf_s(label, cap, L"%ls", names[i]);
            return;
        }
    const char* tail = strrchr(a->id, '.');
    EdWide(tail ? tail + 1 : a->id, label, (int)cap);
    for (wchar_t* c = label; *c; ++c)
        if (*c == '_') *c = ' ';
}
static void EdAssets(void) {
    wchar_t query[128];
    GetWindowTextW(ed_search, query, 128);
    SendMessageW(ed_assets, LB_RESETCONTENT, 0, 0);
    int row = 0;
    for (int i = 0; i < ed.project.count; ++i) {
        MagContent* a = &ed.project.entries[i];
        wchar_t label[320];
        EdAssetLabel(i, label, 320);
        if (!EdRoleAccept(a->type)) continue;
        if (ed.role == 3 && a->type == MAG_CONTENT_SCRIPT && strncmp(a->id, "ui.", 3)) continue;
        if (query[0] && !wcsstr(label, query)) continue;
        ed_asset_rows[row] = i;
        SendMessageW(ed_assets, LB_ADDSTRING, 0, (LPARAM)label);
        if (i == ed.asset) SendMessageW(ed_assets, LB_SETCURSEL, (WPARAM)row, 0);
        ++row;
    }
}
static void EdObjects(void) {
    SendMessageW(ed_objects, LB_RESETCONTENT, 0, 0);
    SendMessageW(ed_objects, LB_ADDSTRING, 0, (LPARAM)L"[Oda özellikleri]");
    for (int i = 0; i < ed.doc.count && ed.loaded; ++i) {
        wchar_t name[64], label[72];
        EdWide(ed.doc.props[i].name, name, 64);
        int layer = EdLayerOf(ed.extras, ed.doc.props[i].name);
        swprintf_s(label, 72, L"%ls%ls%ls", EdMarked(i) && i != ed.selected ? L"+ " : L"", name,
                   layer < 0   ? L" · arka"
                   : layer > 0 ? L" · ön"
                               : L"");
        SendMessageW(ed_objects, LB_ADDSTRING, 0, (LPARAM)label);
    }
    EdStructureRefresh();
    for (int i = 0; i < ed_door_count; ++i) {
        wchar_t label[160];
        swprintf_s(label, 160, L"[kapı] %hs %d → %hs", ed_sides[ed_doors[i].side], ed_doors[i].offset, ed_doors[i].target);
        SendMessageW(ed_objects, LB_ADDSTRING, 0, (LPARAM)label);
    }
    for (int i = 0; i < ed_area_count; ++i) {
        wchar_t label[80];
        swprintf_s(label, 80, L"[alan] %hs", ed_areas[i].name);
        SendMessageW(ed_objects, LB_ADDSTRING, 0, (LPARAM)label);
    }
    for (int i = 0; i < ed_spawn_count; ++i) {
        wchar_t label[140];
        swprintf_s(label, 140, L"[şablon] %hs ← %hs%ls", ed_spawns[i].name, ed_spawns[i].ref, ed_spawns[i].over ? L" *" : L"");
        SendMessageW(ed_objects, LB_ADDSTRING, 0, (LPARAM)label);
    }
    int row = ed.pick_kind == ED_PICK_DOOR    ? 1 + ed.doc.count + ed.pick
              : ed.pick_kind == ED_PICK_AREA  ? 1 + ed.doc.count + ed_door_count + ed.pick
              : ed.pick_kind == ED_PICK_SPAWN ? 1 + ed.doc.count + ed_door_count + ed_area_count + ed.pick
                                              : ed.selected + 1;
    SendMessageW(ed_objects, LB_SETCURSEL, (WPARAM)row, 0);
}
static void EdObjectRow(int row) {
    int door = row - 1 - ed.doc.count, area = door - ed_door_count, spawn = area - ed_area_count;
    if (spawn >= 0 && spawn < ed_spawn_count)
        EdPick(ED_PICK_SPAWN, spawn);
    else if (area >= 0 && area < ed_area_count)
        EdPick(ED_PICK_AREA, area);
    else if (door >= 0 && door < ed_door_count)
        EdPick(ED_PICK_DOOR, door);
    else
        EdSelect(row - 1);
}
static void EdUses(void) {
    SendMessageW(ed_uses, LB_RESETCONTENT, 0, 0);
    EdRefreshLinks();
    int row = 0, target = ed.asset;
    // Secili nesne/kapi/alan: butun baglari gosteren kart (cift tik: olay tanimina ya da kod satirina git).
    int card = EdObjectCard();
    for (int k = 0; k < card && row < 128; ++k) {
        wchar_t text[220];
        EdWide(ed_card[k].text, text, 220);
        ed_use_rows[row++] = -2 - k;
        SendMessageW(ed_uses, LB_ADDSTRING, 0, (LPARAM)text);
    }
    if (ed.selected >= 0 && ed.loaded) {
        int image = EdFindAsset(ed.doc.props[ed.selected].sprite);
        if (image >= 0) target = image;
    }
    if (target >= 0 && !card) {
        for (int i = 0; i < ed.project.count; ++i)
            if (MagReportUses(&ed.report, i, target)) {
                wchar_t name[128];
                EdWide(ed.project.entries[i].id, name, 128);
                ed_use_rows[row++] = i;
                SendMessageW(ed_uses, LB_ADDSTRING, 0, (LPARAM)name);
            }
    }
    if (!row) {
        ed_use_rows[0] = -1;
        SendMessageW(ed_uses, LB_ADDSTRING, 0, (LPARAM)L"Kayıtlı doğrudan kullanım yok");
    }
    wchar_t detail[600];
    if (target >= 0)
        swprintf_s(detail, 600, L"%hs — %hs\r\nBağlantı kontrolü: %d hata, %d uyarı.", ed.project.entries[target].id,
                   ed.project.entries[target].file, ed.report.errors, ed.report.warnings);
    else
        wcscpy_s(detail, 600, L"İçerik veya görseli olan bir nesne seçin.");
    SetWindowTextW(ed_info, detail);
}
// Nesne paneli: secili nesnenin (yoksa odanin) olay baglantilari; kopuk olanlar isaretli.
static void EdLinksPanel(void) {
    SendMessageW(ed_links_list, LB_RESETCONTENT, 0, 0);
    EdScanEvents();
    EdLinksRefresh();
    int row = 0;
    const char* name = ed.loaded && ed.selected >= 0 ? ed.doc.props[ed.selected].name : NULL;
    // Secili kapi/alan: baglanti satirlarindaki hedef adiyla suzulur ("door right 600" / alan adi).
    char door_name[64];
    EdStructureRefresh();
    if (ed.loaded && ed.pick_kind == ED_PICK_DOOR) {
        sprintf_s(door_name, sizeof(door_name), "door %s %d", ed_sides[ed_doors[ed.pick].side], ed_doors[ed.pick].offset);
        name = door_name;
    } else if (ed.loaded && ed.pick_kind == ED_PICK_AREA)
        name = ed_areas[ed.pick].name;
    else if (ed.loaded && ed.pick_kind == ED_PICK_SPAWN)
        name = ed_spawns[ed.pick].name;
    for (int i = 0; i < ed_link_count; ++i) {
        const EdLink* l = &ed_links[i];
        if (name && strcmp(l->target, name)) continue;
        wchar_t text[200];
        swprintf_s(text, 200, L"%ls%hs%hs%hs → %hs%ls", EdLinkBroken(l) ? L"⚠ " : L"", name ? "" : l->target, name ? "" : " ",
                   l->kind, l->function, EdLinkBroken(l) ? L"  (kopuk: tanım yok)" : L"");
        ed_link_rows[row++] = i;
        SendMessageW(ed_links_list, LB_ADDSTRING, 0, (LPARAM)text);
    }
    if (!row) {
        ed_link_rows[0] = -1;
        SendMessageW(ed_links_list, LB_ADDSTRING, 0,
                     (LPARAM)(name ? L"Bağlantı yok: olay ve fonksiyon seçip Bağla" : L"Bu odada olay bağlantısı yok"));
    }
    int broken = EdBrokenLinks();
    if (broken && row < ED_LINK_LIMIT) {
        wchar_t text[120];
        swprintf_s(text, 120, L"⚠ Odada %d kopuk bağlantı: seç, yeni adı yaz, Adı taşı", broken);
        ed_link_rows[row++] = -1;
        SendMessageW(ed_links_list, LB_ADDSTRING, 0, (LPARAM)text);
    }
    wchar_t current[80];
    GetWindowTextW(ed_link_fn, current, 80);
    SendMessageW(ed_link_fn, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < ed_event_count; ++i)
        if (strncmp(ed_events[i].name, "ROOM_", 5)) {
            wchar_t n[64];
            EdWide(ed_events[i].name, n, 64);
            SendMessageW(ed_link_fn, CB_ADDSTRING, 0, (LPARAM)n);
        }
    SetWindowTextW(ed_link_fn, current);
}
static const EdLink* EdSelectedLink(void) {
    int row = (int)SendMessageW(ed_links_list, LB_GETCURSEL, 0, 0);
    return row >= 0 && row < ED_LINK_LIMIT + 8 && ed_link_rows[row] >= 0 ? &ed_links[ed_link_rows[row]] : NULL;
}
// Kucuk ad sorusu: kendi mesaj dongusuyle kalici pencere (Tamam / Enter, Iptal / Esc).
static bool ed_prompt_done, ed_prompt_ok;
static LRESULT CALLBACK EdPromptProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND && (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL)) {
        ed_prompt_ok = LOWORD(wp) == IDOK;
        ed_prompt_done = true;
        return 0;
    }
    if (msg == WM_CLOSE) {
        ed_prompt_done = true;
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
static bool EdPromptText(const wchar_t* title, const wchar_t* hint, const wchar_t* initial, char* out, int capacity) {
    static bool registered;
    if (!registered) {
        WNDCLASSW wc = {0};
        wc.lpfnWndProc = EdPromptProc;
        wc.hInstance = GetModuleHandleW(NULL);
        wc.lpszClassName = L"MagEditorPrompt";
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
        registered = RegisterClassW(&wc) != 0;
    }
    RECT r;
    GetWindowRect(ed_window, &r);
    HWND w = CreateWindowExW(WS_EX_DLGMODALFRAME, L"MagEditorPrompt", title, WS_POPUP | WS_CAPTION | WS_SYSMENU, r.left + 200,
                             r.top + 160, 380, 150, ed_window, NULL, GetModuleHandleW(NULL), NULL);
    if (!w) return false;
    HWND label = CreateWindowW(L"STATIC", hint, WS_CHILD | WS_VISIBLE, 12, 10, 350, 20, w, NULL, NULL, NULL);
    HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", initial, WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 12, 34,
                                350, 26, w, NULL, NULL, NULL);
    SendMessageW(edit, EM_SETSEL, 0, -1);
    HWND ok = CreateWindowW(L"BUTTON", L"Tamam", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 182, 72, 86, 28, w,
                            (HMENU)(INT_PTR)IDOK, NULL, NULL),
         cancel = CreateWindowW(L"BUTTON", L"İptal", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 276, 72, 86, 28, w,
                                (HMENU)(INT_PTR)IDCANCEL, NULL, NULL);
    HWND parts[] = {label, edit, ok, cancel};
    for (int i = 0; i < 4; ++i) SendMessageW(parts[i], WM_SETFONT, (WPARAM)ed_font, TRUE);
    EnableWindow(ed_window, FALSE);
    ShowWindow(w, SW_SHOW);
    SetFocus(edit);
    ed_prompt_done = ed_prompt_ok = false;
    MSG m;
    while (!ed_prompt_done && GetMessageW(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN) {
            ed_prompt_ok = ed_prompt_done = true;
            break;
        }
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) {
            ed_prompt_done = true;
            break;
        }
        if (!IsDialogMessageW(w, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    wchar_t text[256];
    GetWindowTextW(edit, text, 256);
    EnableWindow(ed_window, TRUE);
    DestroyWindow(w);
    SetForegroundWindow(ed_window);
    return ed_prompt_ok && WideCharToMultiByte(CP_UTF8, 0, text, -1, out, capacity, NULL, NULL) > 0 && out[0];
}
static bool EdPrompt(const wchar_t* title, char* out, int capacity) {
    return EdPromptText(title, L"Ad: küçük harf, rakam ve _ (ör. cellar, oil_lamp)", L"", out, capacity);
}
// Oda acilinca onceki oturumdan kalan taslak varsa sorar: kurtar (belge kaydedilmemis olur) ya da at.
static bool ed_unattended; // --check modlari: soru penceresi acilmaz
static void EdOfferDraft(void) {
    if (ed_unattended || !ed.loaded || ed.playing || !EdDraftExists(ed.file)) return;
    wchar_t text[400];
    swprintf_s(
        text, 400,
        L"%hs için kaydedilmemiş bir taslak bulundu (editör kaydetmeden kapanmış).\r\n\r\nKurtarılsın mı? Hayır: taslak silinir.",
        ed.file);
    if (MessageBoxW(ed_window, text, L"Taslak kurtarma", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        EdDeleteDraft(ed.file);
        return;
    }
    bool stale = false;
    if (!EdRecoverDraft(&stale)) return;
    if (stale)
        MessageBoxW(
            ed_window,
            L"Dosya taslaktan sonra dışarıdan değişmiş. Taslak açıldı; kaydetmeden önce karşılaştır (Kaydet çakışmayı reddeder, Geri al dosyadaki hâle döner).",
            L"Taslak kurtarma", MB_OK | MB_ICONWARNING);
}
static void EdActivateAsset(int asset);
// Sorunlar paneli ve dugmesi (hata/uyari sayisi).
static void EdProblemsPanel(void) {
    EdRefreshLinks();
    wchar_t label[64];
    int warnings = ed_problem_count - ed_problem_errors;
    if (ed_problem_errors)
        swprintf_s(label, 64, L"Sorunlar: %d ⚠", ed_problem_errors);
    else if (warnings)
        swprintf_s(label, 64, L"Sorunlar: %d uyarı", warnings);
    else
        wcscpy_s(label, 64, L"Sorun yok");
    SetWindowTextW(GetDlgItem(ed_window, ED_PROBLEMS), label);
    if (!ed_problems_open) return;
    SendMessageW(ed_problem_list, LB_RESETCONTENT, 0, 0);
    int row = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < ed_problem_count && row < 128; ++i)
            if (ed_problems[i].error == (pass == 0)) {
                const EdProblem* p = &ed_problems[i];
                wchar_t text[520];
                swprintf_s(text, 520, L"%ls  [%hs]  %hs", p->error ? L"⚠ HATA " : L"Uyarı",
                           p->asset >= 0 ? ed.project.entries[p->asset].id : "proje", p->text);
                ed_problem_rows[row++] = i;
                SendMessageW(ed_problem_list, LB_ADDSTRING, 0, (LPARAM)text);
            }
    if (!row) {
        ed_problem_rows[0] = -1;
        SendMessageW(ed_problem_list, LB_ADDSTRING, 0,
                     (LPARAM)L"Sorun yok: proje denetimi (bağlantılar, kilitler, anlatı) temiz.");
    }
}
// Sorun satiri: oda dosyasindaysa oda editorde acilir; diger dosyalar (diyalog, kod) satirinda.
static void EdOpenProblem(int row) {
    if (row < 0 || row >= 128 || ed_problem_rows[row] < 0) return;
    const EdProblem* p = &ed_problems[ed_problem_rows[row]];
    int room = p->file[0] ? EdFindAsset(p->file) : p->asset;
    if (room >= 0 && ed.project.entries[room].type == MAG_CONTENT_ROOM) {
        EdActivateAsset(room);
        SetWindowTextW(ed_status, L"Sorunun odası açıldı; satır kart ve bağlantı panelinde.");
        return;
    }
    if (p->path[0]) {
        if (!EdOpenLocation(p->path, p->line > 0 ? p->line : 1)) EdStatus();
    } else if (p->asset >= 0)
        EdActivateAsset(p->asset);
}
static void EdRefresh(void) {
    EdProblemsPanel();
    if (ed_entry) SendMessageW(ed_entry, CB_SETCURSEL, (WPARAM)ed.entry, 0);
    EdAssets();
    EdObjects();
    EdProperties();
    EdUses();
    EdLinksPanel();
    InvalidateRect(ed_canvas, NULL, FALSE);
}
static void EdActivateAsset(int asset) {
    if (asset < 0) return;
    if (ed.project.entries[asset].type == MAG_CONTENT_ANIMATION || ed.project.entries[asset].type == MAG_CONTENT_SCRIPT ||
        ed.project.entries[asset].type == MAG_CONTENT_RIG || ed.project.entries[asset].type == MAG_CONTENT_MOTION ||
        ed.project.entries[asset].type == MAG_CONTENT_DIALOGUE || ed.project.entries[asset].type == MAG_CONTENT_FONT ||
        ed.project.entries[asset].type == MAG_CONTENT_UI || ed.project.entries[asset].type == MAG_CONTENT_TEMPLATE) {
        if (!EdResolveDirty()) return;
        ExWorkspaceOpen(asset);
        return;
    }
    if (ed.project.entries[asset].type == MAG_CONTENT_ROOM) {
        if (!EdResolveDirty()) return;
        if (EdOpenRoom(asset)) {
            EdFit();
            EdOfferDraft();
        }
    } else
        ed.asset = asset;
    EdRefresh();
}
static void EdChooseProject(void) {
    if (!EdResolveDirty()) return;
    wchar_t path[1024] = L"";
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = ed_window;
    ofn.lpstrFilter = L"MAG proje (*.mag)\0*.mag\0\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = 1024;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return;
    if (EdOpenProjectSafe(path)) {
        EdFit();
        EdOfferDraft();
    }
    EdRefresh();
}
static bool EdBuffer(int w, int h) {
    if (w < 64 || h < 80 || w > 4096 || h > 2160) return false;
    if (w == ed_buffer.width && h == ed_buffer.height) return true;
    void* data = realloc(ed_buffer.memory, (size_t)w * h * 4);
    if (!data) return false;
    ed_buffer = (GameOffscreenBuffer){data, w, h, w * 4};
    return true;
}
static void EdDrawScene(void) {
    mag_buffer = &ed_buffer;
    MagImageTarget(&ed_buffer);
    Clear(0x151B22);
    if (ed.loaded) {
        Rect(ed_origin_x, ed_origin_y, ed.doc.width * ed_zoom, ed.doc.height * ed_zoom, ed.doc.background);
        if (ed_grid && 16 * ed_zoom >= 8) {
            for (int x = 0; x <= ed.doc.width; x += 16)
                Rect(ed_origin_x + x * ed_zoom, ed_origin_y, 1, ed.doc.height * ed_zoom, 0x34404B);
            for (int y = 0; y <= ed.doc.height; y += 16)
                Rect(ed_origin_x, ed_origin_y + y * ed_zoom, ed.doc.width * ed_zoom, 1, 0x34404B);
        }
        // Oda yapisi: duvar bandi ve alanlar nesnelerin altinda, kapilar ustte.
        EdStructureRefresh();
        f32 z = ed_zoom, ox = ed_origin_x, oy = ed_origin_y;
        if (EdWallsOn()) {
            MagWallLook wl = EdWallLook(); // 25.4e: stil ve kalinlik oyundaki gibi
            MagWallView view = {ox, oy, z};
            MagDrawWallsAt(&wl, (f32)ed.doc.width, (f32)ed.doc.height, &view);
        }
        for (int i = 0; i < ed_area_count; ++i) {
            EdArea a = ed_areas[i];
            bool sel = ed.pick_kind == ED_PICK_AREA && ed.pick == i;
            if (sel && ed_sdrag) a = ed_sarea;
            u32 c = sel ? 0xFFD27A : 0x4FB3C8;
            f32 x = ox + a.x * z, y = oy + a.y * z, w = a.w * z, h = a.d * z;
            Rect(x, y, w, 2, c);
            Rect(x, y + h - 2, w, 2, c);
            Rect(x, y, 2, h, c);
            Rect(x + w - 2, y, 2, h, c);
            Text(x + 5, y + 5, c, a.name);
        }
        // Oyundaki 2.5D sira: katman (arka, normal, on), katman icinde ayak cizgisi. Gizli katman cizilmez.
        static int order[MAG_LAYOUT_LIMIT], layers[MAG_LAYOUT_LIMIT];
        for (int i = 0; i < ed.doc.count; ++i) {
            layers[i] = EdLayerOf(ed.extras, ed.doc.props[i].name);
            order[i] = i;
            int j = i;
            while (j > 0 &&
                   (layers[order[j - 1]] > layers[order[j]] ||
                    (layers[order[j - 1]] == layers[order[j]] && ed.doc.props[order[j - 1]].y + ed.doc.props[order[j - 1]].d >
                                                                     ed.doc.props[order[j]].y + ed.doc.props[order[j]].d))) {
                int swap = order[j];
                order[j] = order[j - 1];
                order[j - 1] = swap;
                --j;
            }
        }
        for (int n = 0; n < ed.doc.count; ++n) {
            int i = order[n];
            if (ed_layer_hide[layers[i] + 1]) continue;
            MagLayoutProp p = ed.doc.props[i];
            if (ed_drag && EdMarked(i)) {
                p.x += ed_drag_x - ed.doc.props[ed.selected].x;
                p.y += ed_drag_y - ed.doc.props[ed.selected].y;
            }
            f32 x = ed_origin_x + p.x * ed_zoom, y = ed_origin_y + (p.y - 40) * ed_zoom, w = p.w * ed_zoom,
                h = (40 + p.d) * ed_zoom;
            int image = p.sprite[0] ? MagLoadImage(p.sprite) : -1;
            const MagImage* img = MagImageAt(image);
            if (img)
                MagDrawImageScaled(image, 0, 0, img->width, img->height, x, y, w / img->width, h / img->height);
            else
                Rect(x, y, w, h, p.color);
            f32 fy = ed_origin_y + p.y * ed_zoom;
            u32 c = i == ed.selected ? 0xFFD27A : EdMarked(i) ? 0xF2A65A : 0x7893AA;
            Rect(x, fy, w, 2, c);
            Rect(x, fy + p.d * ed_zoom - 2, w, 2, c);
            Rect(x, fy, 2, p.d * ed_zoom, c);
            Rect(x + w - 2, fy, 2, p.d * ed_zoom, c);
        }
        // Sablondan yerlestirilenler (21.5): sablonun turu/olcusu/rengi, mor cerceve; ad ve sablon etiketi.
        for (int i = 0; i < ed_spawn_count; ++i) {
            EdSpawn s = ed_spawns[i];
            bool sel = ed.pick_kind == ED_PICK_SPAWN && ed.pick == i;
            if (sel && ed_sdrag) s = ed_sspawn;
            f32 x = ox + s.x * z, y = oy + s.y * z, w = s.w * z, h = s.d * z;
            u32 c = sel ? 0xFFD27A : s.resolved ? 0xB78BE6 : 0xF26B7A;
            if (s.kind != 2) Rect(x, y, w, h, s.color);
            Rect(x, y, w, 2, c);
            Rect(x, y + h - 2, w, 2, c);
            Rect(x, y, 2, h, c);
            Rect(x + w - 2, y, 2, h, c);
            char label[120];
            sprintf_s(label, sizeof(label), "%s ← %s%s", s.name, s.ref[0] == '@' ? s.ref + 1 : s.ref, s.over ? " *" : "");
            Text(x, y - 18, c, label);
        }
        Rect(ed_origin_x + ed.doc.x * ed_zoom, ed_origin_y + ed.doc.y * ed_zoom, 30 * ed_zoom, 40 * ed_zoom, 0x71CBA5);
        for (int i = 0; i < ed_door_count; ++i) {
            EdDoor d = ed_doors[i];
            bool sel = ed.pick_kind == ED_PICK_DOOR && ed.pick == i;
            if (sel && ed_sdrag) d = ed_sdoor;
            int rx, ry, rw, rh;
            EdDoorRect(&d, &ed.doc, &rx, &ry, &rw, &rh);
            f32 x = ox + rx * z, y = oy + ry * z, w = rw * z, h = rh * z;
            Rect(x, y, w, h, sel ? 0xFFD27A : 0xD08A3A);
            const char* label = d.target[0] == '@' ? d.target + 1 : d.target;
            f32 tw = (f32)TextWidth(label);
            Text(d.side == 0   ? x + w + 6
                 : d.side == 1 ? x - tw - 6
                               : x + w * 0.5f - tw * 0.5f,
                 d.side == 2   ? y + h + 6
                 : d.side == 3 ? y - 22
                               : y + h * 0.5f - 8,
                 0xF2C48D, label);
        }
        if (ed_band) {
            f32 x0 = ed_origin_x + fminf(ed_band_x0, ed_band_x1) * ed_zoom,
                y0 = ed_origin_y + fminf(ed_band_y0, ed_band_y1) * ed_zoom, w = fabsf(ed_band_x1 - ed_band_x0) * ed_zoom,
                h = fabsf(ed_band_y1 - ed_band_y0) * ed_zoom;
            Rect(x0, y0, w, 1, 0xFFD27A);
            Rect(x0, y0 + h, w, 1, 0xFFD27A);
            Rect(x0, y0, 1, h, 0xFFD27A);
            Rect(x0 + w, y0, 1, h, 0xFFD27A);
        }
    }
    mag_buffer = NULL;
    MagImageTarget(NULL);
}
static void EdPaint(HWND window, HDC supplied) {
    PAINTSTRUCT ps;
    HDC dc = supplied ? supplied : BeginPaint(window, &ps);
    RECT r;
    GetClientRect(window, &r);
    if (EdBuffer(r.right, r.bottom)) {
        if (ed.playing) {
            if (!EdGuardDraw(&ed_buffer)) {
                EdStop();
                EdFail("Önizlemenin boyu değişti; Oynat ile yeniden başlat.");
                EdDrawScene();
            }
        } else
            EdDrawScene();
        // Olcum paneli (22.2a): oyun goruntusunun ustunde; adim, kare, VM, yukleme, bellek.
        if (ed_metrics_open) {
            char report[1024];
            MagMetricsReport(report, sizeof(report));
            GameOffscreenBuffer* keep = mag_buffer;
            mag_buffer = &ed_buffer;
            f32 x = (f32)ed_buffer.width - 760, y = 8;
            if (x < 8) x = 8;
            Rect(x, y, 752, 132, 0x101419);
            Rect(x, y, 3, 132, 0xBFA77A);
            int row = 0;
            for (char* p = report; *p && row < 6; ++row) {
                char* end = strchr(p, '\n');
                char line[300];
                size_t n = end ? (size_t)(end - p) : strlen(p);
                if (n >= sizeof(line)) n = sizeof(line) - 1;
                memcpy(line, p, n);
                line[n] = 0;
                MagFontTextRaw(0, x + 12, y + 10 + (f32)row * 22, 0xEBE9E3, line, 1.0f);
                p = end ? end + 1 : p + n;
            }
            mag_buffer = keep;
        }
        BITMAPINFO info = {0};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = ed_buffer.width;
        info.bmiHeader.biHeight = -ed_buffer.height;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        SetDIBitsToDevice(dc, 0, 0, (DWORD)r.right, (DWORD)r.bottom, 0, 0, 0, (UINT)r.bottom, ed_buffer.memory, &info,
                          DIB_RGB_COLORS);
    }
    if (!supplied) EndPaint(window, &ps);
}
static LRESULT CALLBACK EdCanvasProc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
    switch (msg) {
    case WM_PAINT: EdPaint(window, NULL); return 0;
    case WM_PRINTCLIENT: EdPaint(window, (HDC)wp); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_LBUTTONDOWN:
        if (ed.playing) {
            if (!ed.paused) return 0;
            f32 wx = MagRenderCameraX() + x / MagCameraZoom(), wy = MagRenderCameraY() + y / MagCameraZoom();
            ed_live_index = EdLiveHit(wx, wy);
            if (ed_live_index >= 0) {
                int h = EdLiveObject(ed_live_index);
                ed_live_drag = true;
                ed_live_dx = wx - Get(h, X);
                ed_live_dy = wy - Get(h, Y);
                EdSelect(ed_live_index);
                SetCapture(window);
                EdObjects();
                EdLinksPanel();
            }
            return 0;
        }
        if (!EdApplyFields()) {
            EdStatus();
            return 0;
        }
        SetFocus(window);
        {
            f32 wx = (x - ed_origin_x) / ed_zoom, wy = (y - ed_origin_y) / ed_zoom;
            int hit = EdHit(wx, wy);
            bool ctrl = (wp & MK_CONTROL) != 0;
            // Kapi (kenarda) nesneden once, alan nesnelerden sonra secilir; ikisi de surukleyerek tasinir.
            int door = ctrl ? -1 : EdHitDoor(wx, wy), spawn = ctrl || door >= 0 ? -1 : EdHitSpawn(wx, wy),
                area = ctrl || door >= 0 || spawn >= 0 || hit >= 0 ? -1 : EdHitArea(wx, wy);
            if (spawn >= 0) {
                EdPick(ED_PICK_SPAWN, spawn);
                ed_sspawn = ed_spawns[spawn];
                ed_sdrag_dx = wx - (f32)ed_sspawn.x;
                ed_sdrag_dy = wy - (f32)ed_sspawn.y;
                ed_sdrag = true;
                SetCapture(window);
                EdObjects();
                EdProperties();
                EdUses();
                EdLinksPanel();
                InvalidateRect(window, NULL, FALSE);
                return 0;
            }
            if (door >= 0 || area >= 0) {
                EdPick(door >= 0 ? ED_PICK_DOOR : ED_PICK_AREA, door >= 0 ? door : area);
                if (door >= 0)
                    ed_sdoor = ed_doors[door];
                else {
                    ed_sarea = ed_areas[area];
                    ed_sdrag_dx = wx - (f32)ed_sarea.x;
                    ed_sdrag_dy = wy - (f32)ed_sarea.y;
                }
                ed_sdrag = true;
                SetCapture(window);
                EdObjects();
                EdProperties();
                EdUses();
                EdLinksPanel();
                InvalidateRect(window, NULL, FALSE);
                return 0;
            }
            // Ctrl+tik grubu degistirir; gruptaki nesneye tik grubu birlikte tasir; bosluk bant secimi baslatir.
            if (ctrl && hit >= 0)
                EdToggleMark(hit);
            else if (hit >= 0 && EdMarked(hit)) {
                ed.marked[ed.selected] = true;
                ed.selected = hit;
                ed.marked[hit] = false;
            } else if (hit >= 0 || !ctrl)
                EdSelect(hit);
            EdObjects();
            EdProperties();
            EdUses();
            EdLinksPanel();
            if (hit >= 0 && EdMarked(hit)) {
                MagLayoutProp* p = &ed.doc.props[ed.selected];
                ed_drag = true;
                ed_drag_x = p->x;
                ed_drag_y = p->y;
                ed_drag_dx = wx - p->x;
                ed_drag_dy = wy - p->y;
                SetCapture(window);
            } else if (hit < 0) {
                ed_band = true;
                ed_band_add = ctrl;
                ed_band_x0 = ed_band_x1 = wx;
                ed_band_y0 = ed_band_y1 = wy;
                SetCapture(window);
            }
        }
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_RBUTTONDOWN:
        if (!ed.playing) {
            ed_pan = true;
            ed_pan_x = x;
            ed_pan_y = y;
            SetCapture(window);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (ed_sdrag) {
            f32 wx = (x - ed_origin_x) / ed_zoom, wy = (y - ed_origin_y) / ed_zoom;
            int grid = ed_grid ? 16 : 1;
            if (ed.pick_kind == ED_PICK_DOOR)
                ed_sdoor = EdDoorAt(&ed_sdoor, wx, wy, grid);
            else if (ed.pick_kind == ED_PICK_SPAWN)
                ed_sspawn = EdSpawnAt(&ed_sspawn, wx - ed_sdrag_dx, wy - ed_sdrag_dy, grid);
            else
                ed_sarea = EdAreaAt(&ed_sarea, wx - ed_sdrag_dx, wy - ed_sdrag_dy, grid);
            InvalidateRect(window, NULL, FALSE);
            return 0;
        }
        if (ed_live_drag) {
            f32 wx = MagRenderCameraX() + x / MagCameraZoom() - ed_live_dx,
                wy = MagRenderCameraY() + y / MagCameraZoom() - ed_live_dy;
            (void)EdLiveMove(ed_live_index, (int)lroundf(wx), (int)lroundf(wy));
            InvalidateRect(window, NULL, FALSE);
            return 0;
        }
        if (ed_drag) {
            MagLayoutProp* p = &ed.doc.props[ed.selected];
            f32 wx = (x - ed_origin_x) / ed_zoom - ed_drag_dx, wy = (y - ed_origin_y) / ed_zoom - ed_drag_dy;
            int grid = ed_grid ? 16 : 1;
            // Grup oda icinde kalir: kaymayi her nesne icin daraltarak sinirla.
            int dx = (int)(floorf(wx / grid + 0.5f) * grid) - p->x, dy = (int)(floorf(wy / grid + 0.5f) * grid) - p->y;
            for (int i = 0; i < ed.doc.count; ++i)
                if (EdMarked(i)) {
                    const MagLayoutProp* q = &ed.doc.props[i];
                    if (q->x + dx < 0) dx = -q->x;
                    if (q->x + q->w + dx > ed.doc.width) dx = ed.doc.width - q->w - q->x;
                    if (q->y + dy < 0) dy = -q->y;
                    if (q->y + q->d + dy > ed.doc.height) dy = ed.doc.height - q->d - q->y;
                }
            ed_drag_x = p->x + dx;
            ed_drag_y = p->y + dy;
            InvalidateRect(window, NULL, FALSE);
        } else if (ed_band) {
            ed_band_x1 = (x - ed_origin_x) / ed_zoom;
            ed_band_y1 = (y - ed_origin_y) / ed_zoom;
            InvalidateRect(window, NULL, FALSE);
        } else if (ed_pan) {
            ed_origin_x += (f32)(x - ed_pan_x);
            ed_origin_y += (f32)(y - ed_pan_y);
            ed_pan_x = x;
            ed_pan_y = y;
            InvalidateRect(window, NULL, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (ed_sdrag) {
            ed_sdrag = false;
            ReleaseCapture();
            if (ed.pick_kind == ED_PICK_DOOR)
                EdSetDoor(ed.pick, &ed_sdoor);
            else if (ed.pick_kind == ED_PICK_AREA)
                EdSetArea(ed.pick, &ed_sarea);
            else if (ed.pick_kind == ED_PICK_SPAWN &&
                     (ed_sspawn.x != ed_spawns[ed.pick].x || ed_sspawn.y != ed_spawns[ed.pick].y))
                EdSetSpawn(ed.pick, &ed_sspawn);
            EdRefresh();
            return 0;
        }
        if (ed_live_drag) {
            ed_live_drag = false;
            ReleaseCapture();
            EdStatus();
            return 0;
        }
        if (ed_drag) {
            ed_drag = false;
            ReleaseCapture();
            EdMoveGroup(ed_drag_x - ed.doc.props[ed.selected].x, ed_drag_y - ed.doc.props[ed.selected].y);
            EdRefresh();
        } else if (ed_band) {
            ed_band = false;
            ReleaseCapture();
            if (fabsf(ed_band_x1 - ed_band_x0) > 2 || fabsf(ed_band_y1 - ed_band_y0) > 2)
                EdMarkRect(ed_band_x0, ed_band_y0, ed_band_x1, ed_band_y1, ed_band_add);
            EdRefresh();
        }
        return 0;
    case WM_RBUTTONUP:
        ed_pan = false;
        ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        ed_drag = ed_pan = ed_live_drag = ed_band = ed_sdrag = false;
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_MOUSEWHEEL:
        if (!ed.playing) {
            POINT pt = {x, y};
            ScreenToClient(window, &pt);
            f32 before = ed_zoom;
            ed_zoom = Clamp(ed_zoom * (GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1.2f : 1.0f / 1.2f), 0.005f, 4);
            ed_origin_x = pt.x - (pt.x - ed_origin_x) * ed_zoom / before;
            ed_origin_y = pt.y - (pt.y - ed_origin_y) * ed_zoom / before;
            InvalidateRect(window, NULL, FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE && (ed_drag || ed_sdrag)) {
            ed_drag = ed_sdrag = false;
            ReleaseCapture();
            InvalidateRect(window, NULL, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(window, msg, wp, lp);
}
static void EdLayout(void) {
    ShWin32Resize();
    RECT r;
    GetClientRect(ed_window, &r);
    int w = r.right, h = r.bottom, right = w - 264, panel = ed_problems_open ? 150 : 0;
    MoveWindow(ed_canvas, 238, 80, w - 514, h - 116 - panel, TRUE);
    MoveWindow(ed_problem_list, 238, h - 36 - panel + 4, w - 514, panel - 4, TRUE);
    ShowWindow(ed_problem_list, ed_problems_open ? SW_SHOW : SW_HIDE);
    MoveWindow(ed_status, 12, h - 30, w - 24, 24, TRUE);
    MoveWindow(ed_assets, 12, 128, 214, (h - 204) / 2, TRUE);
    MoveWindow(ed_objects, 12, 136 + (h - 204) / 2, 214, (h - 204) / 2, TRUE);
    for (int i = 0; i < 7; ++i) {
        MoveWindow(ed_labels[i], right, 86 + i * 49, 244, 18, TRUE);
        MoveWindow(ed_fields[i], right, 104 + i * 49, 244, 25, TRUE);
    }
    MoveWindow(GetDlgItem(ed_window, ED_APPLY), right, 434, 120, 28, TRUE);
    MoveWindow(GetDlgItem(ed_window, ED_COLOR), right + 128, 434, 116, 28, TRUE);
    for (int i = 0; i < 3; ++i)
        MoveWindow(GetDlgItem(ed_window, ED_ADD_DOOR + i), right + i * 82, 474, i == 2 ? 80 : 78, 26, TRUE);
    MoveWindow(ed_info, right, 504, 244, 54, TRUE);
    MoveWindow(ed_target, right, 104 + 3 * 49, 244, 220, TRUE);
    EdPlaceLayerBox();
    MoveWindow(ed_links_list, right, 560, 244, 110, TRUE);
    MoveWindow(ed_link_kind, right, 676, 84, 200, TRUE);
    MoveWindow(ed_link_fn, right + 90, 676, 154, 200, TRUE);
    for (int i = 0; i < 4; ++i) MoveWindow(GetDlgItem(ed_window, ED_LINK_SET + i), right + i * 62, 708, 58, 26, TRUE);
    MoveWindow(ed_uses, right, 742, 244, h - 786 > 40 ? h - 786 : 40, TRUE);
    ExLayout();
}
// Katman gorunumu: her katman icin goster ve kilitle (editor ayari; belgeye yazilmaz).
static void EdLayersMenu(int x, int y) {
    HMENU m = CreatePopupMenu();
    if (!m) return;
    static const wchar_t* names[] = {L"Arka katman (zemin)", L"Normal katman", L"Ön katman (üst)"};
    wchar_t text[80];
    for (int k = 0; k < 3; ++k) {
        if (k) AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        swprintf_s(text, 80, L"%ls: göster", names[k]);
        AppendMenuW(m, MF_STRING | (ed_layer_hide[k] ? 0 : MF_CHECKED), ED_LV_HIDE + k, text);
        swprintf_s(text, 80, L"%ls: kilitle", names[k]);
        AppendMenuW(m, MF_STRING | (ed_layer_lock[k] ? MF_CHECKED : 0), ED_LV_LOCK + k, text);
    }
    TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, x, y, 0, ed_window, NULL);
    DestroyMenu(m);
}
// Icerik listesinde secili icerik (acik odadan bagimsiz).
static int EdContentSelection(void) {
    int row = (int)SendMessageW(ed_assets, LB_GETCURSEL, 0, 0);
    return row >= 0 && row < 128 ? ed_asset_rows[row] : -1;
}
static void EdContentMenu(int x, int y) {
    int a = EdContentSelection();
    bool image = a >= 0 && ed.project.entries[a].type == MAG_CONTENT_IMAGE;
    UINT on = a >= 0 && !ed.playing ? MF_STRING : MF_STRING | MF_GRAYED;
    HMENU m = CreatePopupMenu();
    if (!m) return;
    AppendMenuW(m, ed.playing || !ed_manifest_path[0] ? MF_STRING | MF_GRAYED : MF_STRING, ED_C_IMPORT,
                L"Görsel içeri al (PNG)…");
    AppendMenuW(m, ed.playing || !ed_manifest_path[0] ? MF_STRING | MF_GRAYED : MF_STRING, ED_C_ASEPRITE,
                L"Aseprite içeri al (animasyon)…");
    AppendMenuW(m, ed.playing || !ed_manifest_path[0] ? MF_STRING | MF_GRAYED : MF_STRING, ED_C_TILEMAP,
                L"Tilemap içeri al (Tiled .tmx / LDtk .ldtk)…");
    AppendMenuW(m, ed.playing || !ed_manifest_path[0] ? MF_STRING | MF_GRAYED : MF_STRING, ED_C_BOOK,
                L"Karakter, lore ve görev kitabı…");
    AppendMenuW(m, ed.playing || !ed_manifest_path[0] ? MF_STRING | MF_GRAYED : MF_STRING, ED_C_FONT,
                L"Font ekle (TTF, OTF ya da PNG)…");
    AppendMenuW(m, ed.playing || !ed_manifest_path[0] ? MF_STRING | MF_GRAYED : MF_STRING, ED_C_SCREEN, L"Yeni UI ekranı…");
    AppendMenuW(m, ed.playing || !ed_manifest_path[0] ? MF_STRING | MF_GRAYED : MF_STRING, ED_C_READY,
                L"Hazır ekranları ekle (menü, duraklat, ayarlar, kayıt, envanter, görevler)");
    AppendMenuW(m, ed.playing || !ed_manifest_path[0] ? MF_STRING | MF_GRAYED : MF_STRING, ED_C_LANG,
                L"Çeviri dili ekle / eksikleri tamamla…");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, on, ED_C_RENAME, L"Dosya adını değiştir…");
    AppendMenuW(m, on, ED_C_DUPLICATE, L"Çoğalt…");
    AppendMenuW(m, image && !ed.playing ? MF_STRING : MF_STRING | MF_GRAYED, ED_C_REIMPORT, L"Yeniden içeri al…");
    AppendMenuW(m, image && !ed.playing ? MF_STRING : MF_STRING | MF_GRAYED, ED_C_ANIMATION, L"Bu sayfadan yeni animasyon…");
    AppendMenuW(m, AseHasBase(a) && !ed.playing ? MF_STRING : MF_STRING | MF_GRAYED, ED_C_ASE_REIMPORT,
                L"Aseprite'tan yeniden içeri al");
    AppendMenuW(m, a >= 0 ? MF_STRING : MF_STRING | MF_GRAYED, ED_C_USES, L"Kullanıldığı yerler");
    AppendMenuW(m, ed_manifest_path[0] ? MF_STRING : MF_STRING | MF_GRAYED, ED_C_GRAPH, L"Kilit ve takılma analizi");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, on, ED_C_DELETE, L"Sil…");
    TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, x, y, 0, ed_window, NULL);
    DestroyMenu(m);
}
static bool EdPickAseprite(wchar_t* path) {
    path[0] = 0;
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = ed_window;
    ofn.lpstrTitle = L"Aseprite dosyası";
    ofn.lpstrFilter = L"Aseprite (*.aseprite;*.ase)\0*.aseprite;*.ase\0\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = 1024;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&ofn) != 0;
}
static bool EdPickFile(const wchar_t* title, wchar_t* path) {
    path[0] = 0;
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = ed_window;
    ofn.lpstrTitle = title;
    ofn.lpstrFilter = L"PNG görsel (*.png)\0*.png\0\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = 1024;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&ofn) != 0;
}
// Yeni proje: ust klasor secilir, proje adi sorulur, giris (betik / C) secilir; proje acilir ve ilk oda gelir.
static void EdNewProjectDialog(void) {
    if (!EdResolveDirty()) return;
    (void)CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    BROWSEINFOW bi = {0};
    wchar_t parent[MAX_PATH];
    bi.hwndOwner = ed_window;
    bi.lpszTitle = L"Yeni projenin oluşturulacağı klasör";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE list = SHBrowseForFolderW(&bi);
    if (!list) return;
    bool picked = SHGetPathFromIDListW(list, parent) != 0;
    CoTaskMemFree(list);
    if (!picked) return;
    char name[64];
    if (!EdPromptText(L"Yeni proje", L"Proje klasörünün adı (ör. ilk_oyun)", L"", name, 64)) return;
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar, en fazla 40).");
        EdStatus();
        return;
    }
    int choice = MessageBoxW(
        ed_window,
        L"Oyunun girişi betik olsun mu (data/main.magc)?\r\n\r\nHayır: C kodu (src/game/main_game.c; editörde DLL ile çalışır, Visual Studio derleyicisi gerekir).",
        L"Yeni proje", MB_YESNOCANCEL | MB_ICONQUESTION);
    if (choice == IDCANCEL) return;
    wchar_t folder[1100], manifest[1200];
    swprintf_s(folder, 1100, L"%ls\\%hs", parent, name);
    if (!EdNewProject(folder, choice == IDNO)) {
        EdStatus();
        return;
    }
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    if (EdOpenProject(manifest)) {
        for (int i = 0; i < ed.project.count; ++i)
            if (ed.project.entries[i].type == MAG_CONTENT_ROOM) {
                EdOpenRoom(i);
                break;
            }
        EdFit();
    }
    EdRefresh();
    wchar_t text[300];
    swprintf_s(text, 300, L"Proje oluşturuldu: %ls. Oynat ile dene; kapıdan ikinci odaya geçilir.", folder);
    SetWindowTextW(ed_status, text);
}
// Icerik menusu komutlari; hepsi diske yazar, bu yuzden once oda belgesi kaydedilir.
static void EdContentCommand(int id) {
    int a = EdContentSelection();
    wchar_t path[1024], text[400];
    char name[256];
    if (id == ED_C_USES) {
        if (a < 0) return;
        char* uses = malloc(8192);
        if (!uses) return;
        int n = EdContentUses(a, uses, 8192);
        SendMessageW(ed_uses, LB_RESETCONTENT, 0, 0);
        for (int k = 0; k < 128; ++k) ed_use_rows[k] = -1;
        swprintf_s(text, 400, L"%hs kullanımları: %d", ed.project.entries[a].id, n);
        SendMessageW(ed_uses, LB_ADDSTRING, 0, (LPARAM)text);
        for (char *context = NULL, *t = strtok_s(uses, "\n", &context); t; t = strtok_s(NULL, "\n", &context)) {
            EdWide(t, text, 400);
            SendMessageW(ed_uses, LB_ADDSTRING, 0, (LPARAM)text);
        }
        free(uses);
        return;
    }
    if (id == ED_C_GRAPH) {
        if (!EdResolveDirty()) return;
        int errors = EdGraphReport();
        SendMessageW(ed_uses, LB_RESETCONTENT, 0, 0);
        for (int k = 0; k < ed_card_count && k < 128; ++k) {
            wchar_t row[260];
            EdWide(ed_card[k].text, row, 260);
            ed_use_rows[k] = -2 - k;
            SendMessageW(ed_uses, LB_ADDSTRING, 0, (LPARAM)row);
        }
        swprintf_s(text, 400,
                   errors > 0 ? L"Kilit analizi: %d hata (sağ altta; çift tık satıra gider)" : L"Kilit analizi: hata yok (%d)",
                   errors);
        SetWindowTextW(ed_status, text);
        return;
    }
    if (!EdResolveDirty()) return;
    if (id == ED_C_IMPORT) {
        if (!EdPickFile(L"Görsel içeri al", path)) return;
        EdImageName(path, name, 64);
        int asset = EdImportImage(path, name);
        EdRefresh();
        if (asset >= 0) {
            swprintf_s(text, 400, L"Görsel eklendi: @%hs (%hs). Nesnenin Görsel alanına yaz.", ed.project.entries[asset].id,
                       ed.project.entries[asset].file);
            SetWindowTextW(ed_status, text);
        }
        return;
    }
    if (id == ED_C_ASEPRITE) {
        if (!EdPickAseprite(path)) return;
        EdImageName(path, name, 64);
        wchar_t initial[64];
        EdWide(name, initial, 64);
        if (!EdPromptText(L"Aseprite içeri al", L"Ad: sayfa image.ad, animasyon anim.ad olur", initial, name, 64)) return;
        int anim = EdImportAseprite(path, name);
        EdRefresh();
        if (anim < 0) {
            EdStatus();
            return;
        }
        ExWorkspaceOpen(anim);
        wchar_t report[720];
        EdWide(ase_report, report, 700);
        wcscat_s(report, 720, L". Oynat: önizle.");
        SetWindowTextW(ed_status, report);
        return;
    }
    if (id == ED_C_TILEMAP) { // 25.3b: Tiled / LDtk; acik odaya baglanir
        path[0] = 0;
        OPENFILENAMEW ofn = {0};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = ed_window;
        ofn.lpstrTitle = L"Tilemap içeri al";
        ofn.lpstrFilter = L"Tiled ya da LDtk (*.tmx;*.ldtk)\0*.tmx;*.ldtk\0\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = 1024;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameW(&ofn)) return;
        EdImageName(path, name, 64);
        wchar_t initial[64];
        EdWide(name, initial, 64);
        if (!EdPromptText(L"Tilemap içeri al", L"Ad: görsel image.ad, tileset tileset.ad, harita tilemaps/ad.mag", initial, name,
                          64))
            return;
        bool ok = EdImportTilemap(path, name);
        if (ok && ed.loaded)
            ok = EdAttachTiles(ed.asset >= 0 && ed.project.entries[ed.asset].type == MAG_CONTENT_ROOM ? ed.asset
                                                                                                      : EdFindAsset(ed.file),
                               ed_ti_file);
        EdRefresh();
        if (!ok) {
            EdStatus();
            return;
        }
        wchar_t report[400];
        swprintf_s(report, 400, L"Tilemap içeri alındı: %hs%ls.", ed_ti_file, ed.loaded ? L" (açık odaya bağlandı)" : L"");
        SetWindowTextW(ed_status, report);
        return;
    }
    if (id == ED_C_BOOK) {
        ExWorkspaceBook();
        return;
    }
    if (id == ED_C_READY) {
        int made = EdReadyScreens();
        EdRefresh();
        if (made >= 0) {
            char m[200];
            snprintf(m, sizeof(m), "%d hazır ekran eklendi; ayar dosyası: menu @ui.main_menu, pause @ui.pause (P duraklatır).",
                     made);
            EdFail(m);
            int p = EdFindAsset("@ui.pause");
            if (p >= 0) ExWorkspaceOpen(p);
        }
        EdStatus();
        return;
    }
    if (id == ED_C_SCREEN) {
        if (!EdPromptText(L"Yeni UI ekranı", L"Ad: ui.ad olur (küçük harf, rakam, _); oyun kodu Screen(\"@ui.ad\")", L"pause",
                          name, 64))
            return;
        int s = EdNewScreen(name);
        EdRefresh();
        if (s >= 0) ExWorkspaceOpen(s);
        EdStatus();
        return;
    }
    if (id == ED_C_LANG) {
        char code[16];
        if (!EdPromptText(L"Çeviri dili", L"Dil kodu (en, de, pt-br): lang/<kod>.tsv oluşturulur ya da eksik kimlikler eklenir",
                          L"en", code, 16))
            return;
        int n = EdNewLanguage(code);
        if (n >= 0) {
            char m[200];
            snprintf(m, sizeof(m), "lang/%s.tsv: %d eksik kimlik eklendi (boş çeviri). Sorunlar paneli eksikleri gösterir.", code,
                     n);
            EdFail(m);
            ed.links_stale = true;
            EdRefreshLinks();
        }
        EdStatus();
        return;
    }
    if (id == ED_C_FONT) {
        path[0] = 0;
        OPENFILENAMEW ofn = {0};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = ed_window;
        ofn.lpstrTitle = L"Yazı tipi";
        ofn.lpstrFilter = L"Yazı tipi (*.ttf;*.otf;*.ttc;*.png)\0*.ttf;*.otf;*.ttc;*.png\0\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = 1024;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameW(&ofn)) return;
        EdImageName(path, name, 64);
        wchar_t initial[64];
        EdWide(name, initial, 64);
        if (!EdPromptText(L"Font ekle", L"Ad: font.ad olur (küçük harf, rakam, _)", initial, name, 64)) return;
        int size = 18;
        const wchar_t* e = wcsrchr(path, L'.');
        if (e && _wcsicmp(e, L".png")) {
            char px[16];
            if (!EdPromptText(L"Font boyutu", L"Piksel yüksekliği (4..200)", L"18", px, 16)) return;
            size = atoi(px);
        }
        int font = EdImportFont(path, name, size);
        EdRefresh();
        if (font >= 0) ExWorkspaceOpen(font);
        EdStatus();
        return;
    }
    if (a < 0) return;
    MagContent c = ed.project.entries[a];
    if (id == ED_C_RENAME) {
        wchar_t initial[256];
        EdWide(c.file, initial, 256);
        if (EdPromptText(L"Dosya adını değiştir", L"Yeni yol (data/ altında). Kimlik ve bağlantılar aynı kalır.", initial, name,
                         256) &&
            EdRenameContentFile(a, name)) {
            EdRefresh();
            swprintf_s(text, 400, L"%hs artık %hs dosyasında; bağlantılar korundu.", c.id, name);
            SetWindowTextW(ed_status, text);
            return;
        }
    } else if (id == ED_C_DUPLICATE) {
        if (EdPrompt(L"Çoğalt", name, 64)) {
            int copy = EdDuplicateContent(a, name);
            if (copy >= 0) {
                EdRefresh();
                swprintf_s(text, 400, L"Kopya: @%hs (%hs)", ed.project.entries[copy].id, ed.project.entries[copy].file);
                SetWindowTextW(ed_status, text);
                return;
            }
        }
    } else if (id == ED_C_ANIMATION) {
        if (EdPrompt(L"Yeni animasyon", name, 64)) {
            int anim = ExNewAnimation(name, a);
            EdRefresh();
            if (anim >= 0) {
                ExWorkspaceOpen(anim);
                SetWindowTextW(ed_status,
                               L"Animasyon oluşturuldu: Böl aracıyla ilk kareyi çiz, sonra her klip için kareleri sürükle.");
                return;
            }
        }
    } else if (id == ED_C_ASE_REIMPORT) {
        bool ok = EdReimportAseprite(a, NULL);
        if (!ok && strstr(ed.error, "acilamadi") && EdPickAseprite(path)) ok = EdReimportAseprite(a, path);
        EdRefresh();
        if (ok) {
            wchar_t report[720];
            EdWide(ase_report, report, 720);
            SetWindowTextW(ed_status, report);
            return;
        }
    } else if (id == ED_C_REIMPORT) {
        if (EdPickFile(L"Yeniden içeri al", path) && EdReimportImage(a, path)) {
            EdRefresh();
            SetWindowTextW(ed_status, L"Görsel yenilendi; kimlik ve kullanımlar aynı.");
            return;
        }
    } else if (id == ED_C_DELETE) {
        char* uses = malloc(4096);
        if (!uses) return;
        int n = EdContentUses(a, uses, 4096);
        if (n) {
            wchar_t* list = malloc(sizeof(wchar_t) * 5000);
            if (list) {
                swprintf_s(list, 5000, L"%hs silinemez: %d yerde kullanılıyor.\r\n\r\n", c.id, n);
                int shown = 0;
                for (char *context = NULL, *t = strtok_s(uses, "\n", &context); t && shown < 15;
                     t = strtok_s(NULL, "\n", &context), ++shown) {
                    wchar_t row[300];
                    EdWide(t, row, 300);
                    wcscat_s(list, 5000, row);
                    wcscat_s(list, 5000, L"\r\n");
                }
                MessageBoxW(ed_window, list, L"Silme", MB_OK | MB_ICONWARNING);
                free(list);
            }
            free(uses);
            EdStatus();
            return;
        }
        free(uses);
        int later = EdLaterOfType(a);
        if (later) {
            swprintf_s(
                text, 400,
                L"Bu türden sonraki %d içeriğin sabit numarası bir kayar (ör. ROOM_*). Eski kayıt dosyaları onları yanlış okuyabilir. Yine de silinsin mi?",
                later);
            if (MessageBoxW(ed_window, text, L"Silme", MB_YESNO | MB_ICONWARNING) != IDYES) return;
        }
        swprintf_s(text, 400, L"%hs silinsin mi?\r\n\r\nKayıt project.mag'den çıkar, dosya Geri Dönüşüm Kutusu'na taşınır.",
                   c.id);
        if (MessageBoxW(ed_window, text, L"Silme", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        if (EdDeleteContent(a, true, true)) {
            EdRefresh();
            swprintf_s(text, 400, L"%hs silindi (Geri Dönüşüm Kutusu).", c.id);
            SetWindowTextW(ed_status, text);
            return;
        }
    }
    EdRefresh();
}
// Oynat dugmeleri ve giris secimi oyun durumuna gore.
static void EdPlayButtons(void) {
    SetWindowTextW(ed_play_button, ed.playing ? L"Durdur" : ed_dll.building && ed_dll.play_after ? L"Derleniyor…" : L"Oynat");
    SetWindowTextW(ed_pause_button, ed.paused ? L"Devam" : L"Duraklat");
    EnableWindow(ed_pause_button, ed.playing);
    EnableWindow(GetDlgItem(ed_window, ED_WRITEBACK), ed.playing);
    EnableWindow(ed_entry, !ed.playing);
    EdProperties();
    InvalidateRect(ed_canvas, NULL, FALSE);
}
static void EdBeginPlay(void) {
    RECT r;
    GetClientRect(ed_canvas, &r);
    if (!EdPlay(r.right, r.bottom)) EdDllUnload();
    ed_tick = GetTickCount64();
    ed_accumulator = 0;
    SetFocus(ed_canvas);
}
static LRESULT CALLBACK EdWindowProc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_SIZE) {
        if (ed_canvas) {
            if (ed.playing) {
                EdStop();
                EdPlayButtons();
            }
            EdLayout();
        }
        return 0;
    }
    if (msg == WM_GETMINMAXINFO) {
        MINMAXINFO* m = (MINMAXINFO*)lp;
        m->ptMinTrackSize.x = 1330;
        m->ptMinTrackSize.y = 880;
        return 0;
    }
    if (msg == WM_CLOSE) {
        ShWin32FlushFields(); // yazilmakta olan alan once kaydedilir
        if (!EdPoseFlush()) ShToast(ed.error); // katman pozlarinin bekleyen kareleri (poz dosyasi zaten yazili)
        if (EdResolveDirty()) DestroyWindow(window);
        return 0;
    }
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    if (msg == WM_CONTEXTMENU && (HWND)wp == ed_assets) {
        POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        if (lp == -1) {
            RECT r;
            int row = (int)SendMessageW(ed_assets, LB_GETCURSEL, 0, 0);
            if (SendMessageW(ed_assets, LB_GETITEMRECT, (WPARAM)(row < 0 ? 0 : row), (LPARAM)&r) == LB_ERR)
                GetClientRect(ed_assets, &r);
            pt.x = r.left + 8;
            pt.y = r.bottom;
            ClientToScreen(ed_assets, &pt);
        } else {
            POINT local = pt;
            ScreenToClient(ed_assets, &local);
            LRESULT hit = SendMessageW(ed_assets, LB_ITEMFROMPOINT, 0, MAKELPARAM(local.x, local.y));
            if (!HIWORD(hit)) SendMessageW(ed_assets, LB_SETCURSEL, LOWORD(hit), 0);
        }
        EdContentMenu(pt.x, pt.y);
        return 0;
    }
    if (msg == WM_TIMER) ExTick();
    if (msg == WM_TIMER) ShWin32Timer();
    // Taslak: kaydedilmemis oda 2 saniyede bir build/editor-drafts/ altina (icerik degistiyse) yazilir.
    if (msg == WM_TIMER && !ed.playing) {
        static ULONGLONG last;
        ULONGLONG now = GetTickCount64();
        if (now - last >= 2000) {
            last = now;
            (void)EdWriteDraft();
            (void)ExWriteDraft(); // acik icerik belgesi (25.1b)
        }
    }
    // C girisi: derleme bitti mi, kaynak degisti mi? Oyun calisirken yeni kod durumu bozmadan yuklenir.
    if (msg == WM_TIMER) {
        int dll = EdDllTick();
        if (dll == 1) EdBeginPlay();
        if (dll) {
            EdPlayButtons();
            if (dll == 2) {
                wchar_t text[120];
                swprintf_s(text, 120, L"C kodu anında yüklendi (%d). Oyun durumu korundu.", ed_dll.reloads);
                SetWindowTextW(ed_status, text);
            }
        }
    }
    if (msg == WM_TIMER && ed.playing && (SaveBusy() || StoryBusy())) {
        MagServiceSave(&ed_buffer);
        MagStoryService();
    } // film seridi: arka planda yeniden yurutme
    if (msg == WM_TIMER) SbTick();
    if (msg == WM_TIMER && ed.playing && Engine_QuitRequested()) {
        EdStop();
        EdPlayButtons();
        SetWindowTextW(ed_status, L"Oyun çıkış istedi (QuitGame / UI quit): önizleme durdu.");
    }
    if (msg == WM_TIMER && ed.playing) {
        ULONGLONG now = GetTickCount64();
        double elapsed = (double)(now - ed_tick) / 1000.0;
        ed_tick = now;
        if (GetForegroundWindow() == ed_window && !ed.paused) {
            ed_accumulator += elapsed > 0.1 ? 0.1 : elapsed;
            static const int letters[26] = {KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I,
                                            KEY_J, KEY_K, KEY_L, KEY_M, KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R,
                                            KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z};
            static const int digits[10] = {KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9};
            static const int vk[] = {VK_UP,     VK_DOWN, VK_LEFT,   VK_RIGHT, VK_SHIFT,   VK_CONTROL, VK_SPACE,
                                     VK_RETURN, VK_TAB,  VK_ESCAPE, VK_BACK,  VK_LBUTTON, VK_RBUTTON},
                             keys[] = {KEY_UP,    KEY_DOWN, KEY_LEFT,   KEY_RIGHT,     KEY_SHIFT,      KEY_CTRL,       KEY_SPACE,
                                       KEY_ENTER, KEY_TAB,  KEY_ESCAPE, KEY_BACKSPACE, KEY_MOUSE_LEFT, KEY_MOUSE_RIGHT};
            for (int i = 0; i < 26; ++i) Engine_SetButton(&ed_input.keys[letters[i]], (GetAsyncKeyState('A' + i) & 0x8000) != 0);
            for (int i = 0; i < 10; ++i) Engine_SetButton(&ed_input.keys[digits[i]], (GetAsyncKeyState('0' + i) & 0x8000) != 0);
            for (int i = 0; i < (int)(sizeof(vk) / sizeof(vk[0])); ++i)
                Engine_SetButton(&ed_input.keys[keys[i]], (GetAsyncKeyState(vk[i]) & 0x8000) != 0);
            while (ed_accumulator >= 1.0 / 60.0) {
                (void)EdGuardStep(&ed_input);
                if (ed_guard_text[0]) { // oyunun kodu coktu: Oynat durur, editor acik kalir
                    ed_accumulator = 0;
                    EdStop();
                    EdPlayButtons();
                    wchar_t text[400];
                    MultiByteToWideChar(CP_UTF8, 0, ed_guard_text, -1, text, 400);
                    ed_guard_text[0] = 0;
                    SetWindowTextW(ed_status, text);
                    break;
                }
                Engine_BeginInputFrame(&ed_input);
                ed_accumulator -= 1.0 / 60.0;
            }
        } else
            ed_accumulator = 0;
        InvalidateRect(ed_canvas, NULL, FALSE);
        return 0;
    }
    if (msg == WM_COMMAND) {
        int id = LOWORD(wp), event = HIWORD(wp);
        if (id >= ED_PROPERTIES && id < ED_PROPERTIES + 7 && event == EN_CHANGE && !ed_refreshing) {
            ed_pending = true;
            return 0;
        }
        if (id == ED_SEARCH && event == EN_CHANGE) {
            EdAssets();
            return 0;
        }
        if (id == ED_ENTRY && event == CBN_SELCHANGE) {
            int entry = (int)SendMessageW(ed_entry, CB_GETCURSEL, 0, 0);
            if (!ed.playing && entry >= 0) ed.entry = entry;
            SendMessageW(ed_entry, CB_SETCURSEL, (WPARAM)ed.entry, 0);
            EdStatus();
            return 0;
        }
        if (id == ED_LAYER && event == CBN_SELCHANGE) {
            if (!ed_refreshing && EdApplyFields()) EdSetLayer((int)SendMessageW(ed_layer, CB_GETCURSEL, 0, 0) - 1);
            EdRefresh();
            SetFocus(ed_canvas);
            return 0;
        }
        if (id == ED_TARGET && event == CBN_SELCHANGE) {
            if (!ed_refreshing) {
                ed_pending = true;
                EdApplyFields();
                EdRefresh();
            }
            return 0;
        }
        if (id == ED_ALIGN && event == CBN_SELCHANGE) {
            int mode = (int)SendMessageW(ed_align, CB_GETCURSEL, 0, 0) - 1;
            SendMessageW(ed_align, CB_SETCURSEL, 0, 0);
            if (mode >= 0 && EdApplyFields()) EdAlign(mode);
            EdRefresh();
            SetFocus(ed_canvas);
            return 0;
        }
        if (id == ED_ROLE && event == CBN_SELCHANGE) {
            if (!ExWorkspaceClose(true)) {
                SendMessageW(ed_role, CB_SETCURSEL, (WPARAM)ed.role, 0);
                return 0;
            }
            ed.role = (int)SendMessageW(ed_role, CB_GETCURSEL, 0, 0);
            EdAssets();
            EdStatus();
            return 0;
        }
        if (id == ED_ASSETS) {
            int row = (int)SendMessageW(ed_assets, LB_GETCURSEL, 0, 0);
            if (row >= 0) {
                if (event == LBN_DBLCLK)
                    EdActivateAsset(ed_asset_rows[row]);
                else if (event == LBN_SELCHANGE) {
                    ed.asset = ed_asset_rows[row];
                    int selection = ed.selected;
                    ed.selected = -1;
                    EdUses();
                    ed.selected = selection;
                }
            }
            return 0;
        }
        if (id == ED_PROBLEM_LIST && event == LBN_DBLCLK) {
            EdOpenProblem((int)SendMessageW(ed_problem_list, LB_GETCURSEL, 0, 0));
            return 0;
        }
        if (id == ED_USES && event == LBN_DBLCLK) {
            int row = (int)SendMessageW(ed_uses, LB_GETCURSEL, 0, 0);
            if (row < 0 || row >= 128) return 0;
            int v = ed_use_rows[row];
            if (v >= 0)
                EdActivateAsset(v);
            else if (v <= -2 && -2 - v < ed_card_count) {
                const EdCardRow* c = &ed_card[-2 - v];
                if ((c->function[0] && !EdOpenEvent(c->function)) ||
                    (!c->function[0] && c->path[0] && !EdOpenLocation(c->path, c->line)))
                    EdStatus();
            }
            return 0;
        }
        if (id == ED_OBJECTS && event == LBN_SELCHANGE) {
            if (EdApplyFields()) {
                EdObjectRow((int)SendMessageW(ed_objects, LB_GETCURSEL, 0, 0));
                EdProperties();
                EdUses();
                EdLinksPanel();
                InvalidateRect(ed_canvas, NULL, FALSE);
            } else
                EdStatus();
            return 0;
        }
        if (event != BN_CLICKED) return 0;
        if (id == 300) {
            if (ed.playing) EdStop();
            if (EdApplyFields()) ExWorkspaceNotes();
            return 0;
        }
        if (id == 301) {
            if (ExWorkspaceClose(true)) EdRefresh();
            return 0;
        }
        if (id == ED_SHELL) {
            ShWin32Show(true);
            return 0;
        }
        if (id == ED_OPEN) {
            EdChooseProject();
            return 0;
        }
        if (id == ED_NEW_PROJECT) {
            if (!ed.playing) EdNewProjectDialog();
            return 0;
        }
        if (id == ED_STORY) {
            SbOpen();
            return 0;
        }
        if (id == ED_METRICS) {
            ed_metrics_open = !ed_metrics_open;
            InvalidateRect(ed_canvas, NULL, FALSE);
            EdFail(ed_metrics_open
                       ? "Ölçüm paneli: adım (CPU), kare listesi ve piksel, VM, yükleme, bellek. Oynat sırasında canlı."
                       : "Ölçüm paneli kapandı.");
            EdStatus();
            return 0;
        }
        if (id == ED_PROBLEMS) {
            ed_problems_open = !ed_problems_open;
            EdLayout();
            EdProblemsPanel();
            InvalidateRect(ed_canvas, NULL, FALSE);
            return 0;
        }
        if (id == ED_LAYERS) {
            RECT r;
            GetWindowRect(GetDlgItem(window, ED_LAYERS), &r);
            EdLayersMenu(r.left, r.bottom);
            return 0;
        }
        if (id >= ED_LV_HIDE && id <= ED_LV_LOCK2) {
            int k = (id - ED_LV_HIDE) % 3;
            bool* flag = id < ED_LV_LOCK ? &ed_layer_hide[k] : &ed_layer_lock[k];
            *flag = !*flag;
            // Gizlenen ya da kilitlenen katmandaki secim birakilir.
            if (ed.selected >= 0 && !EdLayerPickable(ed.doc.props[ed.selected].name)) EdSelect(-1);
            EdRefresh();
            return 0;
        }
        if (id == ED_CONTENT) {
            RECT r;
            GetWindowRect(GetDlgItem(window, ED_CONTENT), &r);
            EdContentMenu(r.left, r.bottom);
            return 0;
        }
        if (id >= ED_C_IMPORT && id <= ED_C_GRAPH) {
            if (!ed.playing || id == ED_C_USES) EdContentCommand(id);
            return 0;
        }
        if (ExToolbar(id)) return 0;
        if (id == ED_PLAY) {
            // C girisi: guncel DLL yoksa once arka planda derlenir; bitince Oynat kendiliginden baslar. Ikinci tik bekleyen Oynat'i iptal eder.
            if (ed.playing)
                EdStop();
            else if (ed_dll.building && ed_dll.play_after)
                ed_dll.play_after = false;
            else if (!EdApplyFields()) {
                EdStatus();
                return 0;
            } else if (ed.entry == ED_ENTRY_C) {
                bool ready = false;
                ed.error[0] = 0;
                if (EdDllPrepare(&ready) && ready) EdBeginPlay();
            } else
                EdBeginPlay();
            EdPlayButtons();
            return 0;
        }
        if (id == ED_PAUSE) {
            if (ed.playing) {
                ed.paused = !ed.paused;
                ed_accumulator = 0;
                EdPlayButtons();
            }
            return 0;
        }
        if (id == ED_WRITEBACK) {
            int n = EdWriteBack();
            if (n >= 0) {
                wchar_t text[80];
                swprintf_s(text, 80, L"Kaynağa yazıldı: %d nesne. Kaydet ile dosyaya geçer.", n);
                SetWindowTextW(ed_status, text);
                EdObjects();
            } else
                EdStatus();
            return 0;
        }
        if (id == ED_LINK_CODE) {
            const EdLink* l = EdSelectedLink();
            char fn[64];
            wchar_t w[64];
            GetWindowTextW(ed_link_fn, w, 64);
            if (l)
                strcpy_s(fn, 64, l->function);
            else if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, fn, 64, NULL, NULL))
                fn[0] = 0;
            if (fn[0] && EdOpenEvent(fn)) {
                char uses[2048];
                int n = EdEventUses(fn, uses, sizeof(uses));
                SendMessageW(ed_uses, LB_RESETCONTENT, 0, 0);
                for (int k = 0; k < 128; ++k) ed_use_rows[k] = -1;
                wchar_t line[200];
                swprintf_s(line, 200, L"%hs kullanımları: %d", fn, n);
                SendMessageW(ed_uses, LB_ADDSTRING, 0, (LPARAM)line);
                for (char *context = NULL, *t = strtok_s(uses, "\n", &context); t; t = strtok_s(NULL, "\n", &context)) {
                    EdWide(t, line, 200);
                    SendMessageW(ed_uses, LB_ADDSTRING, 0, (LPARAM)line);
                }
            } else
                EdStatus();
            return 0;
        }
        if (ed.playing) return 0;
        if (id == ED_NEW_ROOM || id == ED_NEW_ITEM) {
            if (!EdResolveDirty()) return 0;
            char name[64];
            if (EdPrompt(id == ED_NEW_ROOM ? L"Yeni oda" : L"Yeni eşya", name, 64)) {
                int asset = EdNewContent(id == ED_NEW_ROOM ? MAG_CONTENT_ROOM : MAG_CONTENT_ITEM, name);
                if (asset >= 0) {
                    if (id == ED_NEW_ROOM && EdOpenRoom(asset))
                        EdFit();
                    else
                        ed.asset = asset;
                    EdRefresh();
                    SetWindowTextW(ed_status,
                                   L"Oluşturuldu ve project.mag sonuna eklendi. C kodunda sabit için catalog.bat çalıştır.");
                    return 0;
                }
            }
            EdRefresh();
            return 0;
        }
        if (id == ED_ADD_DOOR) {
            if (EdApplyFields()) EdAddDoor();
            EdRefresh();
            return 0;
        }
        if (id == ED_ADD_AREA) {
            char name[64];
            if (EdApplyFields() && EdPrompt(L"Yeni alan", name, 64)) EdAddArea(name);
            EdRefresh();
            return 0;
        }
        if (id == ED_WALLS) {
            if (EdApplyFields()) EdSetWalls(!EdWallsOn());
            EdRefresh();
            return 0;
        }
        if (id == ED_NEW_CHARACTER) {
            if (!EdResolveDirty()) return 0;
            char name[64];
            if (EdPrompt(L"Yeni karakter", name, 64) && EdNewContent(MAG_CONTENT_CHARACTER, name) >= 0) {
                EdRefresh();
                SetWindowTextW(
                    ed_status,
                    L"Karakter story/ altına yazıldı ve project.mag sonuna eklendi. Diyalogda konuşmacı: @character.ad");
                return 0;
            }
            EdRefresh();
            return 0;
        }
        if (id == ED_TEMPLATE) {
            if (ed.selected < 0) {
                EdFail("Önce bir nesne seç.");
                EdStatus();
                return 0;
            }
            if (!EdResolveDirty()) return 0;
            char name[64];
            if (EdPrompt(L"Nesneden şablon", name, 64) && EdTemplateFromObject(name) >= 0) {
                wchar_t text[200];
                swprintf_s(text, 200,
                           L"Şablon templates/%hs.mag oluşturuldu. catalog.bat sonrası kodda: Spawn(x, y, TEMPLATE_...)", name);
                EdRefresh();
                SetWindowTextW(ed_status, text);
                return 0;
            }
            EdRefresh();
            return 0;
        }
        if (id == ED_LINK_SET || id == ED_LINK_REMOVE || id == ED_LINK_RENAME) {
            wchar_t w[64];
            char fn[64];
            GetWindowTextW(ed_link_fn, w, 64);
            if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, fn, 64, NULL, NULL)) fn[0] = 0;
            const EdLink* l = EdSelectedLink();
            if (id == ED_LINK_SET) {
                int kind = (int)SendMessageW(ed_link_kind, CB_GETCURSEL, 0, 0);
                EdStructureRefresh();
                if (ed.pick_kind == ED_PICK_SPAWN)
                    EdSetLink(ed_spawns[ed.pick].name, ed_link_kinds[kind < 0 ? 0 : kind], fn);
                else if (ed.pick_kind)
                    EdStructureEvent(ed.pick_kind == ED_PICK_DOOR ? ed_doors[ed.pick].row : ed_areas[ed.pick].row,
                                     ed_link_kinds[kind < 0 ? 0 : kind], fn);
                else if (ed.selected < 0)
                    EdFail("Önce bir nesne seç.");
                else
                    EdSetLink(ed.doc.props[ed.selected].name, ed_link_kinds[kind < 0 ? 0 : kind], fn);
            } else if (id == ED_LINK_REMOVE) {
                if (!l)
                    EdFail("Bir bağlantı seç.");
                else if (!l->editable) {
                    int row = l->row;
                    char kind[16];
                    strcpy_s(kind, 16, l->kind);
                    if (!strcmp(kind, "done"))
                        EdFail("Mini oyun bağlantısı oda dosyasında düzenlenir.");
                    else
                        EdStructureEvent(row, kind, "");
                } else {
                    char target[64], kind[16];
                    strcpy_s(target, 64, l->target);
                    strcpy_s(kind, 16, l->kind);
                    EdSetLink(target, kind, "");
                }
            } else {
                if (!l)
                    EdFail("Select the broken link, type the new function name, then Adı taşı");
                else {
                    char from[64];
                    strcpy_s(from, 64, l->function);
                    int n = EdRenameLinks(from, fn);
                    if (n >= 0) {
                        wchar_t text[120];
                        swprintf_s(text, 120, L"%d bağlantı yeni ada taşındı.", n);
                        EdRefresh();
                        SetWindowTextW(ed_status, text);
                        return 0;
                    }
                }
            }
            EdRefresh();
            return 0;
        }
        if (id == ED_UNDO || id == ED_REDO) {
            EdUndoAction(id == ED_REDO);
            return 0;
        } else if (id == ED_GRID) {
            ed_grid = !ed_grid;
            SendMessageW(GetDlgItem(window, ED_GRID), BM_SETCHECK, ed_grid ? BST_CHECKED : BST_UNCHECKED, 0);
        } else if (id == ED_FIT)
            EdFit();
        else if (!EdApplyFields()) {
            EdStatus();
            return 0;
        } else {
            switch (id) {
            case ED_SAVE: EdSave(); break;
            case ED_APPLY: break;
            case ED_ADD: EdAdd(false); break;
            case ED_DUP: EdAdd(true); break;
            case ED_DELETE:
                if (ed.pick_kind)
                    EdDeleteStructure();
                else
                    EdDelete();
                break;
            case ED_COLOR: {
                static COLORREF custom[16];
                CHOOSECOLORW pick = {0};
                pick.lStructSize = sizeof(pick);
                pick.hwndOwner = window;
                pick.lpCustColors = custom;
                pick.Flags = CC_FULLOPEN | CC_RGBINIT;
                u32 color = ed.selected >= 0 ? ed.doc.props[ed.selected].color : ed.doc.background;
                pick.rgbResult = RGB((color >> 16) & 255, (color >> 8) & 255, color & 255);
                if (ChooseColorW(&pick)) {
                    wchar_t hex[16];
                    swprintf_s(hex, 16, L"%02X%02X%02X", (unsigned)GetRValue(pick.rgbResult), (unsigned)GetGValue(pick.rgbResult),
                               (unsigned)GetBValue(pick.rgbResult));
                    SetWindowTextW(ed_fields[5], hex);
                    ed_pending = true;
                    EdApplyFields();
                }
            } break;
            }
        }
        EdRefresh();
        return 0;
    }
    return DefWindowProcW(window, msg, wp, lp);
}
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show) {
    (void)previous;
    SetProcessDPIAware();
    {
        size_t n = strlen(command);
        while (n && command[n - 1] == ' ') command[--n] = 0;
    }
    if (!strncmp(command, "--bot-worker", 12)) { // 25.8: Test rolunun bot iscisi (pencere yok)
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        int code = argv && argc >= 3 ? EdBotWorker(argv[2]) : 9;
        if (argv) LocalFree(argv);
        return code;
    }
    ed_unattended = !strncmp(command, "--check", 7); // Start-Process sona bosluk ekleyebilir
    EdCrashInstall(); // cokme raporu: %LOCALAPPDATA%\MagEngine\cokme (win32_shell.c)
    ed.selected = ed.asset = -1;
    ed_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = EdWindowProc;
    wc.lpszClassName = L"MagEditor";
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    if (!RegisterClassW(&wc)) return 1;
    wc.lpfnWndProc = EdCanvasProc;
    wc.lpszClassName = L"MagEditorCanvas";
    wc.hbrBackground = NULL;
    if (!RegisterClassW(&wc)) return 1;
    ed_window = CreateWindowW(L"MagEditor", L"MAG Engine — Editör", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1380, 900,
                              NULL, NULL, instance, NULL);
    const wchar_t* buttons[] = {L"Proje aç", L"Kaydet", L"Geri al", L"İleri al", L"Ekle", L"Çoğalt", L"Sil", L"Sığdır"};
    for (int i = 0; i < 8; ++i)
        EdControl(L"BUTTON", buttons[i], WS_TABSTOP | BS_PUSHBUTTON, ED_OPEN + i, 12 + i * 84, 10, 78, 28);
    EdControl(L"BUTTON", L"Izgara", BS_CHECKBOX, ED_GRID, 692, 10, 80, 28);
    SendMessageW(GetDlgItem(ed_window, ED_GRID), BM_SETCHECK, BST_CHECKED, 0);
    ed_play_button = EdControl(L"BUTTON", L"Oynat", WS_TABSTOP, ED_PLAY, 784, 10, 100, 28);
    ed_entry = EdControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ED_ENTRY, 892, 10, 160, 200);
    {
        const wchar_t* entries[] = {L"Giriş: main.magc", L"Giriş: C kodu (DLL)", L"Giriş: yalnız oda"};
        for (int i = 0; i < 3; ++i) SendMessageW(ed_entry, CB_ADDSTRING, 0, (LPARAM)entries[i]);
    }
    ed_role = EdControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, ED_ROLE, 1060, 10, 150, 220);
    EdControl(L"BUTTON", L"Sorunlar", WS_TABSTOP, ED_PROBLEMS, 1216, 10, 104, 28);
    EdControl(L"BUTTON", L"Ölçüm", WS_TABSTOP, ED_METRICS, 1326, 10, 72, 28);
    EdControl(L"BUTTON", L"Film şeridi", WS_TABSTOP, ED_STORY, 1326, 10, 104, 28);
    ed_problem_list = EdControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL | WS_BORDER | WS_TABSTOP, ED_PROBLEM_LIST,
                                238, 700, 600, 140);
    SendMessageW(ed_problem_list, LB_SETHORIZONTALEXTENT, 2400, 0);
    ShowWindow(ed_problem_list, SW_HIDE);
    for (int i = 0; i < 6; ++i) SendMessageW(ed_role, CB_ADDSTRING, 0, (LPARAM)ed_roles[i]);
    SendMessageW(ed_role, CB_SETCURSEL, 0, 0);
    EdControl(L"BUTTON", L"Yeni proje", WS_TABSTOP, ED_NEW_PROJECT, 12, 46, 100, 28);
    EdControl(L"BUTTON", L"İçerik ▾", WS_TABSTOP, ED_CONTENT, 116, 46, 110, 28);
    EdControl(L"STATIC", L"İçerik ara / çift tıkla aç", 0, 0, 12, 80, 214, 20);
    ed_search = EdControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, ED_SEARCH, 12, 100, 214, 25);
    ed_assets = EdControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP, ED_ASSETS, 12, 110, 214, 280);
    ed_objects = EdControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP, ED_OBJECTS, 12, 400, 214, 280);
    ed_canvas = CreateWindowW(L"MagEditorCanvas", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, 238, 80, 800, 650,
                              ed_window, NULL, instance, NULL);
    for (int i = 0; i < 7; ++i) {
        ed_labels[i] = EdControl(L"STATIC", L"", 0, 0, 1100, 80 + i * 49, 244, 18);
        ed_fields[i] = EdControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, ED_PROPERTIES + i, 1100, 100 + i * 49, 244, 25);
        SendMessageW(ed_fields[i], EM_SETLIMITTEXT, i == 6 ? 255 : 48, 0);
    }
    EdControl(L"BUTTON", L"Uygula", WS_TABSTOP, ED_APPLY, 1100, 434, 120, 28);
    EdControl(L"BUTTON", L"Kapı ekle", WS_TABSTOP, ED_ADD_DOOR, 1100, 474, 78, 26);
    EdControl(L"BUTTON", L"Alan ekle", WS_TABSTOP, ED_ADD_AREA, 1182, 474, 78, 26);
    EdControl(L"BUTTON", L"Duvarlar", BS_CHECKBOX | WS_TABSTOP, ED_WALLS, 1264, 474, 80, 26);
    ed_target = EdControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ED_TARGET, 1100, 251, 244, 220);
    ShowWindow(ed_target, SW_HIDE);
    EdControl(L"BUTTON", L"Renk seç", WS_TABSTOP, ED_COLOR, 1230, 434, 114, 28);
    ed_info = EdControl(L"STATIC", L"", 0, 0, 1100, 474, 244, 96);
    ed_uses = EdControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP, ED_USES, 1100, 578, 244, 170);
    ed_status = EdControl(L"STATIC", L"", SS_LEFT, 0, 12, 820, 1320, 24);
    EdControl(L"BUTTON", L"İçerik notları", WS_TABSTOP, 300, 238, 46, 120, 28);
    EdControl(L"BUTTON", L"Sahneye dön", WS_TABSTOP, 301, 362, 46, 110, 28);
    EdControl(L"BUTTON", L"Katman ▾", WS_TABSTOP, ED_LAYERS, 476, 46, 82, 28);
    ed_layer = EdControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ED_LAYER, 1254, 104, 90, 200);
    {
        const wchar_t* layers[] = {L"Arka", L"Normal", L"Ön"};
        for (int i = 0; i < 3; ++i) SendMessageW(ed_layer, CB_ADDSTRING, 0, (LPARAM)layers[i]);
    }
    ShowWindow(ed_layer, SW_HIDE);
    ed_pause_button = EdControl(L"BUTTON", L"Duraklat", WS_TABSTOP, ED_PAUSE, 562, 46, 92, 28);
    EnableWindow(ed_pause_button, FALSE);
    EnableWindow(EdControl(L"BUTTON", L"Kaynağa yaz", WS_TABSTOP, ED_WRITEBACK, 660, 46, 110, 28), FALSE);
    EdControl(L"BUTTON", L"Yeni oda", WS_TABSTOP, ED_NEW_ROOM, 776, 46, 80, 28);
    EdControl(L"BUTTON", L"Yeni eşya", WS_TABSTOP, ED_NEW_ITEM, 862, 46, 80, 28);
    EdControl(L"BUTTON", L"Yeni karakter", WS_TABSTOP, ED_NEW_CHARACTER, 948, 46, 95, 28);
    EdControl(L"BUTTON", L"Şablon yap", WS_TABSTOP, ED_TEMPLATE, 1049, 46, 90, 28);
    ed_align = EdControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ED_ALIGN, 1145, 46, 110, 300);
    {
        const wchar_t* modes[] = {L"Hizala…",      L"Sola",         L"Sağa",        L"Üste",       L"Alta",
                                  L"Yatay ortala", L"Dikey ortala", L"Yatay dağıt", L"Dikey dağıt"};
        for (int i = 0; i < 9; ++i) SendMessageW(ed_align, CB_ADDSTRING, 0, (LPARAM)modes[i]);
        SendMessageW(ed_align, CB_SETCURSEL, 0, 0);
    }
    ed_links_list = EdControl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP, ED_LINKS, 1100, 560, 244, 110);
    ed_link_kind = EdControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ED_LINK_KIND, 1100, 676, 84, 200);
    {
        const wchar_t* kinds[] = {L"Kullan", L"Gir", L"Çık", L"Var", L"Hasar", L"Ölüm", L"Bitti", L"Kaybedildi", L"Vazgeçildi"};
        for (int i = 0; i < 9; ++i) SendMessageW(ed_link_kind, CB_ADDSTRING, 0, (LPARAM)kinds[i]);
        SendMessageW(ed_link_kind, CB_SETCURSEL, 0, 0);
    }
    ed_link_fn =
        EdControl(L"COMBOBOX", L"", CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP, ED_LINK_FN, 1190, 676, 154, 200);
    {
        const wchar_t* labels[] = {L"Bağla", L"Kaldır", L"Koda git", L"Adı taşı"};
        for (int i = 0; i < 4; ++i) EdControl(L"BUTTON", labels[i], WS_TABSTOP, ED_LINK_SET + i, 1100 + i * 62, 708, 58, 26);
    }
    ExInit(instance);
    EdControl(L"BUTTON", L"Roller", WS_TABSTOP, ED_SHELL, 1262, 46, 80, 28);
    ShWin32Init(instance); // yeni kabuga don (25.1a)
    EdLayout();
    wchar_t path[1024];
    DWORD n = GetModuleFileNameW(NULL, path, 1024);
    bool checking = !strncmp(command, "--check", 7); // denetimler motorun demosunda, arayuz son projede acilir
    if (!checking)
        EdOpenLast(); // son proje acilamazsa baslangic ekrani projesiz gelir
    else if (n && n < 1024) {
        wchar_t* slash = wcsrchr(path, L'\\');
        if (slash) {
            slash[1] = 0;
            wcscat_s(path, 1024, L"data\\project.mag");
            if (EdOpenProject(path)) {
                for (int i = 0; i < ed.project.count; ++i)
                    if (ed.project.entries[i].type == MAG_CONTENT_ROOM) {
                        EdOpenRoom(i);
                        break;
                    }
            }
        }
    }
    EdOfferDraft();
    EdFit();
    EdRefresh();
    if (!strncmp(command, "--check-dll", 11)) {
        bool fresh = !strcmp(command, "--check-dll-new");
        bool ok = fresh ? EdDllCheckNewProject() : EdDllCheck(true);
        FILE* out = NULL;
        if (!_wfopen_s(&out, fresh ? L"build/editor-dll-new.txt" : L"build/editor-dll.txt", L"wb") && out) {
            fprintf(out, "%s%s\n",
                    ok ? (fresh ? "PASS: new C project built as DLL, played, reloaded and walked through its door"
                                : "PASS: C DLL Play, hot reload kept room, GAME values and event bindings")
                       : "FAIL: ",
                    ok ? "" : ed.error);
            fclose(out);
        }
        DestroyWindow(ed_window);
        DeleteObject(ed_font);
        free(ed_buffer.memory);
        return ok ? 0 : 1;
    }
    if (!strncmp(command, "--check", 7)) {
        SetWindowPos(ed_window, NULL, -16000, -16000, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        ShowWindow(ed_window, SW_SHOWNOACTIVATE);
        UpdateWindow(ed_window);
        bool ok = ed.loaded;
        MagLayout before = ed.doc;
        SendMessageW(ed_window, WM_COMMAND, ED_ADD, 0);
        ok = ok && ed.doc.count == before.count + 1;
        SendMessageW(ed_window, WM_COMMAND, ED_UNDO, 0);
        ok = ok && !memcmp(&before, &ed.doc, sizeof(before));
        ok = ExProbe(command) && ok;
        UpdateWindow(ed_window);
        RECT r;
        GetClientRect(ed_window, &r);
        HDC screen = GetDC(ed_window), memory = CreateCompatibleDC(screen);
        BITMAPINFO bi = {0};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = r.right;
        bi.bmiHeader.biHeight = -r.bottom;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        void* bits = NULL;
        HBITMAP bitmap = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        HGDIOBJ old = SelectObject(memory, bitmap);
        PrintWindow(ed_window, memory, PW_CLIENTONLY);
        wchar_t capture[128];
        swprintf_s(capture, 128, L"build/editor%hs.bmp", command + 7);
        FILE* out = NULL;
        if (!_wfopen_s(&out, capture, L"wb") && out) {
            DWORD bytes = (DWORD)(r.right * r.bottom * 4);
            BITMAPFILEHEADER header = {0};
            header.bfType = 0x4D42;
            header.bfOffBits = sizeof(header) + sizeof(bi.bmiHeader);
            header.bfSize = header.bfOffBits + bytes;
            fwrite(&header, sizeof(header), 1, out);
            fwrite(&bi.bmiHeader, sizeof(bi.bmiHeader), 1, out);
            fwrite(bits, bytes, 1, out);
            fclose(out);
        } else
            ok = false;
        SelectObject(memory, old);
        DeleteObject(bitmap);
        DeleteDC(memory);
        ReleaseDC(ed_window, screen);
        DestroyWindow(ed_window);
        DeleteObject(ed_font);
        free(ed_buffer.memory);
        return ok ? 0 : 1;
    }
    ShowWindow(ed_window, show);
    SetTimer(ed_window, 1, 16, NULL);
    ShWin32Show(true); // editor yeni baslangic ekraniyla acilir (25.1a)
    MSG msg;
    HANDLE pace = ShWin32PaceTimer(); // onizleme her oyun adiminda zamaninda cizilsin (13 Aralik: takilma)
    for (;;) {
        if (ShWin32PaceWait(pace)) {
            ShWin32Timer();
            continue;
        }
        if (!PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) continue;
        if (msg.message == WM_QUIT) break;
        EdJournalBreak(); // her ileti ayri geri al adimi (editor_journal.c)
        if (ShWin32Route(&msg)) continue;
        if (ExKey(&msg)) continue;
        if (msg.message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000)) {
            if (msg.wParam == 'A' && GetFocus() == ed_canvas && ed.loaded && !ed.playing) {
                EdMarkRect(-1.0e9f, -1.0e9f, 1.0e9f, 1.0e9f, false);
                EdRefresh();
                continue;
            }
            int id = msg.wParam == 'S' ? ED_SAVE : msg.wParam == 'Z' ? ED_UNDO : msg.wParam == 'Y' ? ED_REDO : 0;
            wchar_t type[32];
            GetClassNameW(GetFocus(), type, 32);
            if (id && (id == ED_SAVE || wcscmp(type, L"Edit"))) {
                SendMessageW(ed_window, WM_COMMAND, (WPARAM)id, 0);
                continue;
            }
        }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_DELETE && (GetFocus() == ed_canvas || GetFocus() == ed_objects)) {
            SendMessageW(ed_window, WM_COMMAND, ED_DELETE, 0);
            continue;
        }
        if (!ed.playing && IsDialogMessageW(ed_window, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    KillTimer(ed_window, 1);
    if (pace) CloseHandle(pace);
    DeleteObject(ed_font);
    free(ed_buffer.memory);
    return 0;
}

// Rol calisma alanlari role gore klasorlerde; sira onemli (ortak parca once, pencere islemleri sonda).
#include "win32_workspace.c"
#include "../animation/win32_sheet.c"
#include "../story/win32_dialogue.c"
#include "../story/win32_book.c"
#include "../level/win32_templates.c"
#include "../ui/win32_font.c"
#include "../ui/win32_screen.c"
#include "../code/win32_metrics.c"
#include "../story/win32_scene.c"
#include "win32_workspace_window.c"
#include "../shell/win32_shell.c"
#include "../story/win32_storyboard.c"

static bool ExKey(MSG* msg) {
    if (!ex_visible) return false;
    if (msg->message == WM_KEYDOWN && msg->wParam == VK_SPACE && (GetKeyState(VK_CONTROL) & 0x8000) && GetFocus() == ex_code) {
        ExCompletions();
        SendMessageW(ex_complete, LB_SETCURSEL, 0, 0);
        SetFocus(ex_complete);
        return true;
    }
    if (msg->message == WM_KEYDOWN && msg->wParam == VK_RETURN && GetFocus() == ex_complete) {
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_COMPLETE, LBN_DBLCLK), (LPARAM)ex_complete);
        return true;
    }
    return false;
}

static bool ExProbe(const char* mode) {
    if (!strcmp(mode, "--check")) return true;
    if (!strcmp(mode, "--check-shell")) return ShWin32Probe();
    if (!strcmp(mode, "--check-preview")) return ShWin32PreviewProbe();
    if (!strncmp(mode, "--check-roles", 13)) return ShWin32RolesProbe();
    if (!strncmp(mode, "--check-speed", 13)) return ShWin32SpeedProbe();
    if (!strcmp(mode, "--check-level")) return ShWin32LevelProbe();
    if (!strcmp(mode, "--check-animator")) return ShWin32AnimatorProbe();
    if (!strcmp(mode, "--check-story")) return ShWin32StoryProbe();
    if (!strcmp(mode, "--check-dialogue")) return ExDialogueProbe();
    if (!strcmp(mode, "--check-scene")) return ExSceneProbe();
    if (!strcmp(mode, "--check-metrics")) {
        bool ok = ExMetricsProbe();
        static char report[1024];
        MagMetricsReport(report, sizeof(report));
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-metrics.txt", L"wb") && out) {
            fprintf(out, "%s\n%s",
                    ok ? "PASS: play with the metrics panel; frame list, step, VM, load and memory measured" : ed.error, report);
            fclose(out);
        }
        return ok;
    }
    if (!strcmp(mode, "--check-kit")) {
        bool ok = ExKitProbe();
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-kit.txt", L"wb") && out) {
            fprintf(
                out, "%s\n",
                ok ? "PASS: ready screens include the map (settings map @ui.map), map element drawn and added in the UI workspace"
                   : ed.error);
            fclose(out);
        }
        return ok;
    }
    if (!strcmp(mode, "--check-template")) {
        bool ok = ExTemplateProbe();
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-template.txt", L"wb") && out) {
            fprintf(
                out, "%s\n",
                ok ? "PASS: template variant inherits fields, one field overridden in the variant, placed in the room from the template, per-object difference from the scene panel"
                   : ed.error);
            fclose(out);
        }
        return ok;
    }
    if (!strcmp(mode, "--check-ready")) {
        bool ok = ExReadyProbe();
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-ready.txt", L"wb") && out) {
            fprintf(out, "%s\n",
                    ok ? "PASS: seven ready screens + menu/pause settings, resolution and long-text preview shows overflow"
                       : ed.error);
            fclose(out);
        }
        return ok;
    }
    if (!strcmp(mode, "--check-screen")) {
        bool ok = ExScreenProbe();
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-screen.txt", L"wb") && out) {
            fprintf(
                out, "%s\n",
                ok ? "PASS: UI screen created, element dragged and resized, fields applied, element added and aligned, text view"
                   : ed.error);
            fclose(out);
        }
        return ok;
    }
    if (!strcmp(mode, "--check-language")) {
        bool ok = ExLanguageProbe();
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-language.txt", L"wb") && out) {
            fprintf(out, "%s\n",
                    ok ? "PASS: translation table created, dialogue preview in English, missing translation reported" : ed.error);
            fclose(out);
        }
        return ok;
    }
    if (!strcmp(mode, "--check-font")) {
        bool ok = ExFontProbe();
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-font.txt", L"wb") && out) {
            fprintf(out, "%s\n", ok ? "PASS: TTF font import, preview drawn, default font and character font written" : ed.error);
            fclose(out);
        }
        return ok;
    }
    if (!strcmp(mode, "--check-storyboard")) {
        bool ok = SbProbe();
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-storyboard.txt", L"wb") && out) {
            fprintf(
                out, "%s\n",
                ok ? "PASS: storyboard window: moments, retake into named branch (old future stops with reason), compare, go to source"
                   : ed.error);
            fclose(out);
        }
        return ok;
    }
    if (!strcmp(mode, "--check-present")) {
        bool ok = ExPresentProbe();
        FILE* out = NULL;
        if (!_wfopen_s(&out, L"build/editor-present.txt", L"wb") && out) {
            fprintf(out, "%s\n",
                    ok ? "PASS: portrait in book, tags from list, game layout preview, unknown mood rejected" : ed.error);
            fclose(out);
        }
        return ok;
    }
    // Aseprite: gecici yeni projeye ornek dosya tek komutla iceri alinir, animasyon alani acilir, Oynat onizlemeyi baslatir.
    if (!strcmp(mode, "--check-aseprite")) {
        wchar_t base[1024], folder[1100], manifest[1200], sample[1024];
        GetTempPathW(1024, base);
        swprintf_s(folder, 1100, L"%lsmag-aseprite-probe-%lu", base, GetCurrentProcessId());
        if (!GetFullPathNameW(L"examples\\aseprite\\walker.aseprite", 1024, sample, NULL) || !EdNewProject(folder, false))
            return false;
        swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
        bool ok = EdOpenProject(manifest);
        int anim = ok ? EdImportAseprite(sample, "walker") : -1;
        EdRefresh();
        if (anim >= 0) ExWorkspaceOpen(anim);
        ok = anim >= 0 && ex.active && ex.kind == EX_ANIMATION && ex.anim.clips[MAG_ANIM_ATTACK].defined;
        if (ok) {
            ex_selected_clip = MAG_ANIM_WALK;
            ExShowFields();
            SendMessageW(ed_window, WM_COMMAND, ED_PLAY, 0);
            ok = ex_anim_play;
            RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        }
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        if (!ok) SHFileOperationW(&op);
        return ok && SHFileOperationW(&op) == 0;
    }
    if (!strcmp(mode, "--check-layer")) {
        if (!ed.doc.count) return false;
        EdSelect(0);
        EdRefresh();
        return IsWindowVisible(ed_layer) && SendMessageW(ed_layer, CB_GETCURSEL, 0, 0) >= 0;
    }
    if (!strcmp(mode, "--check-problems")) {
        ed_problems_open = true;
        EdLayout();
        EdProblemsPanel();
        return IsWindowVisible(ed_problem_list) && SendMessageW(ed_problem_list, LB_GETCOUNT, 0, 0) > 0;
    }
    if (!strcmp(mode, "--check-door")) {
        EdStructureRefresh();
        if (!ed_door_count) return false;
        EdPick(ED_PICK_DOOR, 0);
        EdRefresh();
        return ed.pick_kind == ED_PICK_DOOR && IsWindowVisible(ed_target);
    }
    bool sheet = !strcmp(mode, "--check-sheet");
    if (sheet) mode = "--check-animation";
    const char* id = !strcmp(mode, "--check-animation") ? "@anim.hero"
                     : !strcmp(mode, "--check-ui")      ? "@ui.editor_panel"
                                                        : "@script.narrative";
    int asset = EdFindAsset(id);
    if (asset < 0) return false;
    ed.role = !strcmp(mode, "--check-animation") ? 1 : !strcmp(mode, "--check-ui") ? 3 : 5;
    SendMessageW(ed_role, CB_SETCURSEL, (WPARAM)ed.role, 0);
    EdAssets();
    ExWorkspaceOpen(asset);
    if (!ex.active) return false;
    bool ok = true;
    if (ex.kind == EX_ANIMATION) {
        ex_selected_clip = 1;
        ExShowFields();
        int before = ex.anim.clips[1].fps;
        SetWindowTextW(ex_fields[5], L"11");
        ok = ExApply() && ex.anim.clips[1].fps == 11;
        ExHistory(false);
        ExShowFields();
        ok = ok && ex.anim.clips[1].fps == before;
        if (sheet) ok = ok && ExSheetProbe();
    } else if (ex.kind == EX_UI) {
        SetWindowTextW(ex_fields[0], L"Örnek panel");
        ok = ExApply() && !strcmp(ex.ui.title, "Örnek panel");
        ExHistory(false);
        ExShowFields();
    } else {
        ExSet(ex_code, "void Game(){UnknownCall();}");
        ex_pending = true;
        ok = !ExApply() && ex_pending && ex.diagnostic.line == 1;
        ExSet(ex_code, "void Game(){Walk();Run();}");
        ex_pending = true;
        ok = ExApply() && ok;
        ExHistory(false);
        ExShowFields();
    }
    if (!strcmp(mode, "--check-notes")) {
        ExWorkspaceClose(false);
        strcpy_s(ex_note_asset, 64, ed.project.entries[asset].id);
        ex_visible = ex_notes_mode = true;
        ex.active = false;
        ExSceneVisible(false);
        ShowWindow(ex_window, SW_SHOW);
        ExShowFields();
        ExNotesRefresh();
    }
    RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    return ok;
}
