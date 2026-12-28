// Rol calisma alanlari: ortak durum, denetimler, yerlesim ve arac cubugu (win32_editor.c icinden, ilk parca).
// Role panels are children of the same editor window, not separate applications.
enum {
    EX_APPLY = 5000,
    EX_CLIP,
    EX_DIRECTION,
    EX_FRAME,
    EX_IMAGE,
    EX_EVENT,
    EX_EVENT_ADD,
    EX_EVENT_DEL,
    EX_EVENTS,
    EX_CODE_TEXT,
    EX_COMPLETE,
    EX_TEMPLATE,
    EX_NOTE_LIST,
    EX_NOTE_AUTHOR,
    EX_NOTE_TEXT,
    EX_NOTE_ADD,
    EX_NOTE_DONE,
    EX_LOOP,
    EX_UICOLOR,
    EX_ANCHOR,
    EX_TOOL,
    EX_POINT_ALL,
    EX_DLG_APPLY,
    EX_DLG_NODE,
    EX_DLG_CHOICE,
    EX_DLG_DELETE,
    EX_DLG_ENTRY,
    EX_DLG_RULE,
    EX_DLG_EFFECT,
    EX_DLG_REMOVE,
    EX_DLG_TALK,
    EX_DLG_TEXTS,
    EX_DLG_KIND,
    EX_DLG_EFFECT_KIND,
    EX_DLG_SPEAKER,
    EX_DLG_TEXT,
    EX_DLG_VALUE,
    EX_DLG_AMOUNT,
    EX_DLG_NAME,
    EX_DLG_TARGET,
    EX_DLG_OP,
    EX_BOOK_LIST,
    EX_BOOK_SAVE,
    EX_BOOK_LORE,
    EX_BOOK_DELETE,
    EX_BOOK_FLAG,
    EX_BOOK_VALUE,
    EX_BOOK_QUEST,
    EX_BOOK_DIALOGUE,
    EX_BOOK_STEPS,
    EX_BOOK_IMAGE,
    EX_BOOK_PORTRAIT,
    EX_DLG_TAG_LIST,
    EX_DLG_TAG,
    EX_FONT_DEFAULT,
    EX_BOOK_FONT_LIST,
    EX_BOOK_FONT,
    EX_DLG_LANG,
    EX_SCR_KIND,
    EX_SCR_ADD,
    EX_SCR_DEL,
    EX_SCR_A0,
    EX_SCR_A1,
    EX_SCR_A2,
    EX_SCR_A3,
    EX_SCR_A4,
    EX_SCR_A5,
    EX_SCR_RAW,
    EX_SCR_RES,
    EX_SCR_TEXT,
    EX_SCENE_TOGGLE,
    EX_SCENE_PICK,
    EX_SCENE_LIST,
    EX_SCENE_KIND,
    EX_SCENE_ADD,
    EX_SCENE_SET,
    EX_SCENE_DEL,
    EX_SCENE_UP,
    EX_SCENE_DOWN,
    EX_SCENE_NEW,
    EX_TPL_LIST,
    EX_TPL_OWN,
    EX_TPL_INHERIT,
    EX_TPL_VARIANT,
    EX_TPL_PLACE,
    EX_FIELD = 5100
};
static HWND ex_window, ex_preview, ex_fields[9], ex_labels[9], ex_clip, ex_direction, ex_frame, ex_image, ex_event, ex_events,
    ex_code, ex_complete, ex_template, ex_anchor, ex_loop, ex_caption, ex_note_list, ex_note_author, ex_note_text, ex_note_detail,
    ex_tool, ex_all;
static bool ex_visible, ex_notes_mode, ex_refreshing, ex_pending, ex_anim_play;
static int ex_selected_clip, ex_selected_frame, ex_selected_direction, ex_image_rows[128], ex_completion_rows[512],
    ex_note_rows[128];
static char ex_note_asset[64];
static ULONGLONG ex_clock;
static double ex_elapsed;
static GameOffscreenBuffer ex_buffer;
// Diyalog grafigi ve karakter/lore kitabi (Asama 20.1).
static HWND ex_dlg_text, ex_dlg_once, ex_dlg_hide, ex_dlg_any, ex_dlg_rules, ex_dlg_effects, ex_dlg_kind, ex_dlg_name, ex_dlg_op,
    ex_dlg_value, ex_dlg_effect, ex_dlg_target, ex_dlg_amount, ex_dlg_speaker, ex_book_list, ex_book_steps, ex_dlg_tag,
    ex_dlg_present, ex_book_image, ex_book_font;
static char ex_book_fonts[34][72];
static int ex_book_font_count;
static HWND ex_dlg_lang;
static void ExScreenShow(void);
static void ExScreenLayout(int w, int h);
static void ExPaintScreen(int w, int h);
static void ExScreenMouse(UINT m, int x, int y);
static bool ExScreenCommand(int id, int event);
static bool ExScreenApplyFields(void);
static void ExScreenInfo(void);
static HWND ex_scr_res, ex_scr_text, ex_scr_info;
static char ex_scr_langs[16][16];
static int ex_scr_lang_count;
static int ex_scr_sel = -1, ex_scr_drag, ex_scr_mx, ex_scr_my;
static f32 ex_scr_ox, ex_scr_oy;
static bool ex_scr_raw;
static HWND ex_scr_kind;
static char ex_dlg_langs[16][16];
static int ex_dlg_lang_count;
static void ExPaintFont(int w, int h);
static bool ex_font_stale = true;
static bool ExFontCommand(int id, int event);
static void ExFontShow(void);
static void ExFontLayout(int w, int h);
static int ex_dlg_node, ex_dlg_choice = -1, ex_dlg_drag, ex_dlg_drag_node, ex_dlg_drag_choice, ex_dlg_mx, ex_dlg_my, ex_dlg_px,
                        ex_dlg_py, ex_dlg_ox, ex_dlg_oy;
static bool ex_book_mode;
static void ExDlgFillTags(void);
static void ExDlgPresent(void);
static int ex_book_images[128];
static int ex_book_image_count;
static char ex_book_moods[8][24];
static void ExDlgShow(void);
static void ExDlgLayout(int w, int h);
static void ExBookShow(void);
static void ExBookLayout(int w, int h);
// Sahne gorunumu (Asama 20.2).
static HWND ex_scene_pick, ex_scene_list, ex_scene_kind;
static bool ex_scene_mode;
static void ExSceneShow(void);
static void ExSceneLayout(int w, int h);
// Sablon alani (Asama 21.5).
static HWND ex_tpl_list;
static EdTplView ex_tpl_view;
static void ExTplShow(void);
static void ExTplLayout(int w, int h);
static void ExTplFill(void);
static bool ExTplCommand(int id, int event);
static const wchar_t* ex_clip_names[] = {L"Bekleme", L"Yürüme",  L"Koşma",     L"Saldırı",   L"Hasar alma",
                                         L"Ölüm",    L"Kaçınma", L"Eşya alma", L"Kapı açma", L"Konuşma",
                                         L"Düşme",   L"Tırmanma"};
_Static_assert(sizeof(ex_clip_names) / sizeof(ex_clip_names[0]) == MAG_ANIM_COUNT, "her animasyon durumunun adı olmalı");
static const wchar_t* ex_type_names[] = {L"bool", L"int", L"fixed", L"string", L"void", L"object", L"function"};
typedef struct {
    const char* name;
    const char* signature;
    const char* summary;
    const char* example;
} ExHelp;
#define MAG_MACRO(...)
#define MAG_API(scope, ret, name, args, category, summary, parameters, returns, phase, effect, errors, cost, example, source, \
                test) \
    {#name, #ret " " #name #args, summary, example},
static const ExHelp ex_help[] = {
#include "../../../api/catalog.inc"
};
#undef MAG_API
#undef MAG_MACRO
static HWND ExControl(const wchar_t* type, const wchar_t* text, DWORD style, int id) {
    HWND c = CreateWindowExW(!wcscmp(type, L"EDIT") ? WS_EX_CLIENTEDGE : 0, type, text, WS_CHILD | style, 0, 0, 100, 25,
                             ex_window, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)ed_font, TRUE);
    return c;
}
static bool ExText(HWND c, char* out, int capacity) {
    int n = GetWindowTextLengthW(c);
    wchar_t* w = malloc(((size_t)n + 1) * sizeof(wchar_t));
    if (!w) return false;
    GetWindowTextW(c, w, n + 1);
    bool ok = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, -1, out, capacity, NULL, NULL) > 0;
    free(w);
    if (ok) {
        char* write = out;
        for (char* read = out; *read; ++read)
            if (*read != '\r') *write++ = *read;
        *write = 0;
    }
    return ok || EdFail("Metin UTF-8 kapasitesini aşıyor.");
}
static void ExSet(HWND c, const char* text) {
    size_t length = strlen(text);
    char* lines = malloc(length * 2 + 1);
    if (!lines) return;
    size_t at = 0;
    for (size_t i = 0; i < length; ++i) {
        if (text[i] == '\r') continue;
        if (text[i] == '\n') lines[at++] = '\r';
        lines[at++] = text[i];
    }
    lines[at] = 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, lines, -1, NULL, 0);
    wchar_t* w = malloc((size_t)n * sizeof(wchar_t));
    if (w) {
        MultiByteToWideChar(CP_UTF8, 0, lines, -1, w, n);
        SetWindowTextW(c, w);
        free(w);
    }
    free(lines);
}

static void ExSceneVisible(bool visible) {
    ShowWindow(ed_canvas, visible ? SW_SHOW : SW_HIDE);
    ShowWindow(ed_objects, visible ? SW_SHOW : SW_HIDE);
    for (int i = 0; i < 7; ++i) {
        ShowWindow(ed_fields[i], visible ? SW_SHOW : SW_HIDE);
        ShowWindow(ed_labels[i], visible ? SW_SHOW : SW_HIDE);
    }
    if (!visible) {
        ShowWindow(ed_target, SW_HIDE);
        ShowWindow(ed_layer, SW_HIDE);
    }
    int ids[] = {ED_APPLY,    ED_COLOR, ED_ADD,      ED_DUP,      ED_DELETE, ED_FIT,   ED_GRID,
                 ED_TEMPLATE, ED_ALIGN, ED_ADD_DOOR, ED_ADD_AREA, ED_WALLS,  ED_LAYERS};
    for (int i = 0; i < 13; ++i) ShowWindow(GetDlgItem(ed_window, ids[i]), visible ? SW_SHOW : SW_HIDE);
    ShowWindow(ed_info, visible ? SW_SHOW : SW_HIDE);
    ShowWindow(ed_uses, visible ? SW_SHOW : SW_HIDE);
}
static void ExCaption(void) {
    wchar_t title[512];
    if (ex_book_mode)
        swprintf_s(
            title, 512,
            L"Karakter ve lore kitabı | Biyografi ve lore oyunu değiştirmez. Görev başlığı/adım/ödül, adlı değerler (bayrak, değer), yeni görev ve diyalog.");
    else if (ex.active && ex.kind == EX_DIALOGUE)
        swprintf_s(
            title, 512,
            L"Diyalog — %hs%ls | Kutuyu sürükle: taşı. Sağdaki ucu bir düğüme sürükle: bağla (boşluk = son). Koşul ve etki adları listeden.",
            ed.project.entries[ex.asset].id, ExDirty() ? L" *" : L"");
    else if (ex.active && ex.kind == EX_TPL)
        swprintf_s(
            title, 512,
            L"Şablon — %hs%ls | Liste: bütün alanlar ve geldiği yer. Metin yalnız bu şablonun kendi alanları: taban değişince farkı olmayan alanlar yeni değeri alır.",
            ed.project.entries[ex.asset].id, ExDirty() || ex_pending ? L" *" : L"");
    else if (ex_notes_mode)
        swprintf_s(title, 512, L"İçerik notları — %hs | Sıra / yazar / rol. Bilgisayarlar arası eşitleme daha sonra.",
                   ex_note_asset);
    else
        swprintf_s(
            title, 512, L"%ls — %hs%ls | %ls",
            ex.kind == EX_ANIMATION ? L"Animasyon"
            : ex.kind == EX_UI      ? L"Arayüz tasarımı"
                                    : L"Kod",
            ed.project.entries[ex.asset].id, ExDirty() || ex_pending ? L" *" : L"",
            ex.kind == EX_ANIMATION
                ? L"Sayfada kareleri sürükle: klip. Böl aracı: ilk kareyi çiz. Şeritte kenarı sürükle: süre. Nokta aracı: kareye tıkla (sağ tık siler)."
            : ex.kind == EX_UI ? L"Şablon + metin + görünüm. Düğme davranışını yazılımcı bağlar."
                : L"Doğrula / Ctrl+Space tamamla. Kaydetmeden önce derlenir.");
    SetWindowTextW(ex_caption, title);
    EdStatus();
}
static void ExLayout(void) {
    if (!ex_window) return;
    RECT outer;
    GetClientRect(ed_window, &outer);
    MoveWindow(ex_window, 238, 80, outer.right - 250, outer.bottom - 116, TRUE);
    RECT r;
    GetClientRect(ex_window, &r);
    int w = r.right, h = r.bottom, side = w - 266;
    MoveWindow(ex_caption, 8, 6, w - 16, 40, TRUE);
    if (ex_notes_mode) {
        MoveWindow(ex_note_list, 8, 54, w - 16, h / 3 - 54, TRUE);
        MoveWindow(ex_note_detail, 8, h / 3 + 8, w - 16, h / 3 - 40, TRUE);
        MoveWindow(ex_labels[0], 8, 2 * h / 3 - 17, 240, 19, TRUE);
        MoveWindow(ex_labels[1], 8, 2 * h / 3 + 33, 240, 19, TRUE);
        MoveWindow(ex_note_author, 8, 2 * h / 3 + 4, 240, 26, TRUE);
        MoveWindow(ex_note_text, 8, 2 * h / 3 + 56, w - 16, h / 3 - 68, TRUE);
        MoveWindow(GetDlgItem(ex_window, EX_NOTE_ADD), 258, 2 * h / 3 + 4, 130, 28, TRUE);
        MoveWindow(GetDlgItem(ex_window, EX_NOTE_DONE), 400, 2 * h / 3 + 4, 210, 28, TRUE);
        return;
    }
    if (ex_book_mode) {
        ExBookLayout(w, h);
        return;
    }
    if (ex.active && ex.kind == EX_DIALOGUE) {
        ExDlgLayout(w, h);
        return;
    }
    if (ex.active && ex.kind == EX_FONT) {
        ExFontLayout(w, h);
        return;
    }
    if (ex.active && ex.kind == EX_SCREEN) {
        ExScreenLayout(w, h);
        return;
    }
    if (ex.active && ex.kind == EX_TPL) {
        ExTplLayout(w, h);
        return;
    }
    if (ex.kind == EX_CODE && ex_scene_mode) {
        ExSceneLayout(w, h);
        return;
    }
    if (ex.kind == EX_CODE) {
        MoveWindow(GetDlgItem(ex_window, EX_SCENE_TOGGLE), side, h - 72, 250, 28, TRUE);
        MoveWindow(ex_code, 8, 54, side - 24, h - 66, TRUE);
        MoveWindow(ex_complete, side, 54, 258, 240, TRUE);
        MoveWindow(ex_labels[0], side, 306, 258, h - 390, TRUE);
        MoveWindow(GetDlgItem(ex_window, EX_APPLY), side, h - 38, 250, 28, TRUE);
        return;
    }
    MoveWindow(ex_preview, 8, 106, side - 24, h - 226, TRUE);
    MoveWindow(ex_clip, 8, 54, 170, 240, TRUE);
    MoveWindow(ex_direction, 186, 54, 120, 200, TRUE);
    MoveWindow(ex_frame, 314, 54, 120, 240, TRUE);
    MoveWindow(ex_image, 8, h - 52, side - 24, 260, TRUE);
    MoveWindow(ex_tool, 8, 81, 240, 240, TRUE);
    MoveWindow(ex_all, 256, 81, 300, 22, TRUE);
    MoveWindow(ex_template, 8, 54, 190, 220, TRUE);
    MoveWindow(ex_anchor, 206, 54, 210, 220, TRUE);
    for (int i = 0; i < 9; ++i) {
        MoveWindow(ex_labels[i], side, 54 + i * 48, 250, 19, TRUE);
        MoveWindow(ex_fields[i], side, 73 + i * 48, 250, 25, TRUE);
    }
    MoveWindow(ex_loop, side, 361, 250, 28, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_APPLY), side, 494, 250, 28, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_UICOLOR), side, 434, 250, 28, TRUE);
    MoveWindow(ex_event, 8, h - 100, 190, 230, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_EVENT_ADD), 206, h - 100, 105, 28, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_EVENT_DEL), 319, h - 100, 100, 28, TRUE);
    MoveWindow(ex_events, side, 536, 250, h - 550, TRUE);
}
static void ExCompletions(void) {
    char source[EX_BYTES];
    if (!ExText(ex_code, source, sizeof(source))) return;
    DWORD a = 0, b = 0;
    SendMessageW(ex_code, EM_GETSEL, (WPARAM)&a, (LPARAM)&b);
    wchar_t prefix[64] = {0};
    int start = (int)a;
    wchar_t* all = malloc(((size_t)GetWindowTextLengthW(ex_code) + 1) * sizeof(wchar_t));
    if (!all) return;
    GetWindowTextW(ex_code, all, GetWindowTextLengthW(ex_code) + 1);
    while (start > 0 && ((all[start - 1] >= 'a' && all[start - 1] <= 'z') || (all[start - 1] >= 'A' && all[start - 1] <= 'Z') ||
                         all[start - 1] == '_'))
        --start;
    int length = (int)a - start;
    if (length > 63) length = 63;
    wmemcpy(prefix, all + start, (size_t)length);
    free(all);
    char narrow[128];
    WideCharToMultiByte(CP_UTF8, 0, prefix, -1, narrow, 128, NULL, NULL);
    SendMessageW(ex_complete, LB_RESETCONTENT, 0, 0);
    int count = 0;
    for (int i = 0; i < (int)(sizeof(mag_script_signatures) / sizeof(mag_script_signatures[0])); ++i)
        if (!strncmp(mag_script_signatures[i].name, narrow, strlen(narrow))) {
            wchar_t name[128];
            EdWide(mag_script_signatures[i].name, name, 128);
            ex_completion_rows[count++] = i;
            SendMessageW(ex_complete, LB_ADDSTRING, 0, (LPARAM)name);
        }
}
static void ExShowFields(void) {
    ex_refreshing = true;
    ex_pending = false;
    for (HWND child = GetWindow(ex_window, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) ShowWindow(child, SW_HIDE);
    ShowWindow(ex_caption, SW_SHOW);
    if (ex_notes_mode) {
        SetWindowTextW(ex_labels[0], L"Yazar adı");
        SetWindowTextW(ex_labels[1], L"Yeni not");
        ShowWindow(ex_labels[0], SW_SHOW);
        ShowWindow(ex_labels[1], SW_SHOW);
        ShowWindow(ex_note_list, SW_SHOW);
        ShowWindow(ex_note_detail, SW_SHOW);
        ShowWindow(ex_note_author, SW_SHOW);
        ShowWindow(ex_note_text, SW_SHOW);
        ShowWindow(GetDlgItem(ex_window, EX_NOTE_ADD), SW_SHOW);
        ShowWindow(GetDlgItem(ex_window, EX_NOTE_DONE), SW_SHOW);
    } else if (ex_book_mode)
        ExBookShow();
    else if (ex.kind == EX_DIALOGUE)
        ExDlgShow();
    else if (ex.kind == EX_FONT)
        ExFontShow();
    else if (ex.kind == EX_SCREEN)
        ExScreenShow();
    else if (ex.kind == EX_TPL)
        ExTplShow();
    else if (ex.kind == EX_CODE && ex_scene_mode)
        ExSceneShow();
    else if (ex.kind == EX_CODE) {
        if (ed.project.entries[ex.asset].type == MAG_CONTENT_SCRIPT) {
            ShowWindow(GetDlgItem(ex_window, EX_SCENE_TOGGLE), SW_SHOW);
            SetWindowTextW(GetDlgItem(ex_window, EX_SCENE_TOGGLE), L"Sahne görünümü (ara sahneler)");
        }
        ShowWindow(ex_code, SW_SHOW);
        ShowWindow(ex_complete, SW_SHOW);
        ShowWindow(ex_labels[0], SW_SHOW);
        ShowWindow(GetDlgItem(ex_window, EX_APPLY), SW_SHOW);
        SetWindowTextW(GetDlgItem(ex_window, EX_APPLY), L"Derle / doğrula");
        ExSet(ex_code, ex.text);
        SetWindowTextW(ex_labels[0], L"Fonksiyonu seç: açıklama. Çift tıkla: koda ekle. Hata halinde imleç ilgili satıra gider.");
        ExCompletions();
    } else {
        ShowWindow(ex_preview, SW_SHOW);
        ShowWindow(GetDlgItem(ex_window, EX_APPLY), SW_SHOW);
        SetWindowTextW(GetDlgItem(ex_window, EX_APPLY), L"Uygula");
        if (ex.kind == EX_ANIMATION) {
            const wchar_t* labels[] = {
                L"Kare genişliği",  L"Kare yüksekliği", L"İlk yön satırı (0'dan)", L"İlk kare sütunu (0'dan)", L"Kare sayısı",
                L"Saniyedeki kare", L"Oynatma"};
            MagAnimClip* c = &ex.anim.clips[ex_selected_clip];
            int values[] = {ex.anim.width,           ex.anim.height, c->row, c->column, c->defined ? c->count : 1,
                            c->defined ? c->fps : 8, c->loop ? 1 : 0};
            for (int i = 0; i < 7; ++i) {
                ShowWindow(ex_labels[i], SW_SHOW);
                ShowWindow(ex_fields[i], SW_SHOW);
                SetWindowTextW(ex_labels[i], labels[i]);
                EdNumber(ex_fields[i], values[i]);
            }
            ShowWindow(ex_fields[6], SW_HIDE);
            ShowWindow(ex_loop, SW_SHOW);
            SendMessageW(ex_loop, BM_SETCHECK, c->loop ? BST_CHECKED : BST_UNCHECKED, 0);
            HWND controls[] = {ex_clip,
                               ex_direction,
                               ex_frame,
                               ex_image,
                               ex_event,
                               ex_events,
                               GetDlgItem(ex_window, EX_EVENT_ADD),
                               GetDlgItem(ex_window, EX_EVENT_DEL),
                               ex_tool,
                               ex_all};
            for (int i = 0; i < 10; ++i) ShowWindow(controls[i], SW_SHOW);
            SendMessageW(ex_clip, CB_SETCURSEL, (WPARAM)ex_selected_clip, 0);
            SendMessageW(ex_direction, CB_SETCURSEL, (WPARAM)ex_selected_direction, 0);
            SendMessageW(ex_frame, CB_RESETCONTENT, 0, 0);
            int frames = c->defined ? c->count : 1;
            if (ex_selected_frame >= frames) ex_selected_frame = 0;
            for (int i = 0; i < frames; ++i) {
                wchar_t frame[40];
                swprintf_s(frame, 40, L"Kare %d", i + 1);
                SendMessageW(ex_frame, CB_ADDSTRING, 0, (LPARAM)frame);
            }
            SendMessageW(ex_frame, CB_SETCURSEL, (WPARAM)ex_selected_frame, 0);
            SendMessageW(ex_image, CB_RESETCONTENT, 0, 0);
            int row = 0;
            for (int i = 0; i < ed.project.count; ++i)
                if (ed.project.entries[i].type == MAG_CONTENT_IMAGE) {
                    wchar_t name[128];
                    EdAssetLabel(i, name, 128);
                    ex_image_rows[row] = i;
                    SendMessageW(ex_image, CB_ADDSTRING, 0, (LPARAM)name);
                    if (EdFindAsset(ex.sheet) == i) SendMessageW(ex_image, CB_SETCURSEL, (WPARAM)row, 0);
                    ++row;
                }
            SendMessageW(ex_events, LB_RESETCONTENT, 0, 0);
            for (int i = 0; i < ex.anim.event_count; ++i) {
                wchar_t event[128];
                swprintf_s(event, 128, L"%ls / Kare %d / Olay %d", ex_clip_names[ex.anim.events[i].clip],
                           ex.anim.events[i].frame + 1, ex.anim.events[i].id);
                SendMessageW(ex_events, LB_ADDSTRING, 0, (LPARAM)event);
            }
        } else {
            ShowWindow(GetDlgItem(ex_window, EX_UICOLOR), SW_SHOW);
            const wchar_t* labels[] = {L"Başlık",    L"Açıklama",  L"Düğme yazısı",     L"Genişlik",
                                       L"Yükseklik", L"Ölçek (%)", L"Vurgu rengi (RGB)"};
            for (int i = 0; i < 7; ++i) {
                ShowWindow(ex_labels[i], SW_SHOW);
                ShowWindow(ex_fields[i], SW_SHOW);
                SetWindowTextW(ex_labels[i], labels[i]);
            }
            ExSet(ex_fields[0], ex.ui.title);
            ExSet(ex_fields[1], ex.ui.message);
            ExSet(ex_fields[2], ex.ui.button);
            EdNumber(ex_fields[3], ex.ui.width);
            EdNumber(ex_fields[4], ex.ui.height);
            EdNumber(ex_fields[5], ex.ui.scale);
            wchar_t hex[16];
            swprintf_s(hex, 16, L"%06X", ex.ui.accent);
            SetWindowTextW(ex_fields[6], hex);
            ShowWindow(ex_template, SW_SHOW);
            ShowWindow(ex_anchor, SW_SHOW);
            SendMessageW(ex_template, CB_SETCURSEL, (WPARAM)ex.ui.kind, 0);
            SendMessageW(ex_anchor, CB_SETCURSEL, (WPARAM)ex.ui.anchor, 0);
        }
    }
    ex_refreshing = false;
    ExLayout();
    ExCaption();
    InvalidateRect(ex_preview, NULL, FALSE);
}
static bool ExApply(void) {
    if (ex_notes_mode || !ex.active) return true;
    if (!ex_pending) return true;
    bool ok = false;
    if (ex.kind == EX_ANIMATION) {
        int v[7];
        for (int i = 0; i < 6; ++i)
            if (!EdInteger(ex_fields[i], 10, 2048, &v[i])) return EdFail("Kare alanlarına geçerli sayı girin.");
        v[6] = SendMessageW(ex_loop, BM_GETCHECK, 0, 0) == BST_CHECKED;
        int row = (int)SendMessageW(ex_image, CB_GETCURSEL, 0, 0);
        if (row < 0) return EdFail("Bir görsel seçin.");
        char sheet[80];
        snprintf(sheet, sizeof(sheet), "@%s", ed.project.entries[ex_image_rows[row]].id);
        ok = ExClip(ex_selected_clip, v[2], v[3], v[4], v[5], v[6] != 0, v[0], v[1], sheet);
    } else if (ex.kind == EX_UI) {
        ExUI u = ex.ui;
        int color;
        char text[EX_BYTES];
        if (!ExText(ex_fields[0], u.title, sizeof(u.title)) || !ExText(ex_fields[1], u.message, sizeof(u.message)) ||
            !ExText(ex_fields[2], u.button, sizeof(u.button)) || !EdInteger(ex_fields[3], 10, 1000, &u.width) ||
            !EdInteger(ex_fields[4], 10, 1000, &u.height) || !EdInteger(ex_fields[5], 10, 200, &u.scale) ||
            !EdInteger(ex_fields[6], 16, 0xFFFFFF, &color))
            return EdFail("Panel alanlarını kontrol edin.");
        u.accent = (u32)color;
        u.kind = (int)SendMessageW(ex_template, CB_GETCURSEL, 0, 0);
        u.anchor = (int)SendMessageW(ex_anchor, CB_GETCURSEL, 0, 0);
        ok = ExUIGenerate(&u, text, sizeof(text)) && ExCommit(text);
    } else if (ex.kind == EX_SCREEN && !ex_scr_raw)
        ok = ExScreenApplyFields();
    else {
        char text[EX_BYTES];
        ok = ExText(ex_code, text, sizeof(text)) && ExCommit(text);
        if (!ok && ex.diagnostic.line > 0) {
            LRESULT at = SendMessageW(ex_code, EM_LINEINDEX, (WPARAM)(ex.diagnostic.line - 1), 0);
            if (at >= 0) {
                SendMessageW(ex_code, EM_SETSEL, (WPARAM)at, at);
                SendMessageW(ex_code, EM_SCROLLCARET, 0, 0);
            }
        }
    }
    if (ok) {
        ex_pending = false;
        ExDecode();
        ExCaption();
        if (ex.kind == EX_FONT) ex_font_stale = true;
        if (ex.kind == EX_SCREEN && !ex_scr_raw) ExScreenInfo();
        if (ex.kind == EX_TPL) ExTplFill();
        InvalidateRect(ex_preview, NULL, FALSE);
    }
    EdStatus();
    return ok;
}
static bool ExWorkspaceClose(bool ask) {
    if (!ex_visible) return true;
    if (ask && (ex_pending || ExDirty() || (ex_notes_mode && GetWindowTextLengthW(ex_note_text)))) {
        int answer = MessageBoxW(
            ed_window, ex_notes_mode ? L"Yazılan not henüz eklenmedi. Bırakılsın mı?" : L"İçerik değişiklikleri kaydedilsin mi?",
            L"MAG Engine", ex_notes_mode ? MB_OKCANCEL : MB_YESNOCANCEL);
        if (answer == IDCANCEL) return false;
        if (!ex_notes_mode && answer == IDNO) ExDeleteDraft();
        if (!ex_notes_mode && answer == IDYES && (!ExApply() || !ExSave())) {
            EdStatus();
            return false;
        }
    }
    ex.active = false;
    ex_visible = ex_notes_mode = ex_book_mode = ex_scene_mode = ex_pending = ex_anim_play = false;
    ShowWindow(ex_window, SW_HIDE);
    ExSceneVisible(true);
    SetWindowTextW(ed_play_button, L"Oynat");
    return true;
}
// Icerik acilinca onceki oturumdan kalan taslak varsa sorar (25.1b): kurtar (kaydedilmemis olur) ya da at.
static void ExOfferDraft(void) {
    if (ed_unattended || !ExDraftExists()) return;
    wchar_t text[400];
    swprintf_s(
        text, 400,
        L"%hs için kaydedilmemiş bir taslak bulundu (editör kaydetmeden kapanmış).\r\n\r\nKurtarılsın mı? Hayır: taslak silinir.",
        ed.project.entries[ex.asset].file);
    if (MessageBoxW(ed_window, text, L"Taslak kurtarma", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        ExDeleteDraft();
        return;
    }
    bool stale = false;
    if (!ExRecoverDraft(&stale)) {
        EdStatus();
        return;
    }
    if (stale)
        MessageBoxW(ed_window, L"Dosya taslaktan sonra dışarıdan değişmiş. Taslak açıldı; kaydetmeden önce karşılaştır.",
                    L"Taslak kurtarma", MB_OK | MB_ICONWARNING);
}
static void ExWorkspaceOpen(int asset) {
    if (!ExOpen(asset)) {
        EdStatus();
        return;
    }
    if (ex.kind == EX_CODE && ed.role != 5 && ed.project.entries[asset].type == MAG_CONTENT_SCRIPT) {
        ex.active = false;
        EdFail("Bu içeriği Yazılımcı alanında düzenleyebilirsiniz.");
        EdStatus();
        return;
    }
    ed.asset = asset;
    ex_selected_clip = ex_selected_frame = ex_selected_direction = 0;
    ex_scene_mode = ex_book_mode = ex_scr_raw = false;
    ex_scr_sel = -1;
    ex_dlg_node = 0;
    ex_dlg_choice = -1;
    ex_dlg_ox = ex_dlg_oy = 0;
    ex_visible = true;
    ex_notes_mode = false;
    ExOfferDraft();
    ExSceneVisible(false);
    ShowWindow(ex_window, SW_SHOW);
    ExShowFields();
}
static void ExNotesRefresh(void) {
    if (!ExNotesLoad()) {
        EdStatus();
        return;
    }
    SendMessageW(ex_note_list, LB_RESETCONTENT, 0, 0);
    int row = 0;
    for (int i = 0; i < ex_note_count; ++i)
        if (!strcmp(ex_notes[i].asset, ex_note_asset)) {
            ExNote* n = &ex_notes[i];
            wchar_t name[96], body[1024], line[1400];
            EdWide(n->name, name, 96);
            EdWide(n->body, body, 1024);
            swprintf_s(line, 1400, L"#%d %ls (%ls)%ls — %ls", n->sequence, name, ed_roles[n->role],
                       n->parent ? L" [durum/yanıt]" : L"", body);
            ex_note_rows[row++] = i;
            SendMessageW(ex_note_list, LB_ADDSTRING, 0, (LPARAM)line);
        }
    if (!row) {
        ex_note_rows[0] = -1;
        SendMessageW(ex_note_list, LB_ADDSTRING, 0, (LPARAM)L"Bu içerik için henüz not yok. Aşağıdan ilk notu ekleyin.");
    }
    ExCaption();
}
static void ExWorkspaceNotes(void) {
    if (!ExWorkspaceClose(true)) return;
    if (ed.asset < 0) return;
    if (!ExIdentity()) {
        EdStatus();
        return;
    }
    strcpy_s(ex_note_asset, 64, ed.project.entries[ed.asset].id);
    ex_visible = ex_notes_mode = true;
    ex.active = false;
    ExSceneVisible(false);
    ShowWindow(ex_window, SW_SHOW);
    SetWindowTextW(ex_note_text, L"");
    ExShowFields();
    ExNotesRefresh();
}
static bool ExToolbar(int id) {
    if (!ex_visible) return false;
    if (ex_book_mode) {
        EdFail(id == ED_SAVE ? "Kitapta Kaydet düğmesini kullanın." : "Kitap alanı: kayıt seçip düzenleyin.");
        EdStatus();
        return true;
    }
    if (ex.kind == EX_DIALOGUE && id == ED_PLAY) {
        EdFail("Diyaloğu oynatmak için nesneye bağlayın (Nesneye bağla) ve sahnede Oynat'a basın.");
        EdStatus();
        return true;
    }
    if (ex_notes_mode) {
        EdFail("Notu kaydetmek için Not ekle düğmesini kullanın.");
        EdStatus();
        return true;
    }
    if (id == ED_SAVE) {
        if (ExApply()) ExSave();
    } else if (id == ED_UNDO || id == ED_REDO) {
        if (ex_pending) {
            if (MessageBoxW(ed_window, L"Uygulanmamış alan girişleri bırakılsın mı?", L"MAG", MB_OKCANCEL) != IDOK) return true;
        }
        EdUndoAction(id == ED_REDO);
    } else if (id == ED_PLAY && ex.kind == EX_ANIMATION) {
        if (ExApply()) {
            ex_anim_play = !ex_anim_play;
            ex_clock = GetTickCount64();
            ex_elapsed = 0;
            SetWindowTextW(ed_play_button, ex_anim_play ? L"Durdur" : L"Oynat");
        }
    } else if (id == ED_PLAY) {
        EdFail("Bu alanda önizleme otomatik; kod için Derle / doğrula kullanın.");
    }
    ExCaption();
    return true;
}
static void ExTick(void) {
    if (!ex_visible || !ex_anim_play || ex_notes_mode || ex.kind != EX_ANIMATION) return;
    ULONGLONG now = GetTickCount64();
    double elapsed = (double)(now - ex_clock) / 1000.0;
    ex_clock = now;
    if (GetForegroundWindow() != ed_window) return;
    MagAnimClip* c = &ex.anim.clips[ex_selected_clip];
    if (!c->defined) return;
    ex_elapsed += elapsed > 0.1 ? 0.1 : elapsed;
    if (ex_selected_frame >= c->count) ex_selected_frame = 0;
    while (ex_elapsed >= MagClipFrameTime(c, ex_selected_frame)) {
        ex_elapsed -= MagClipFrameTime(c, ex_selected_frame);
        if (ex_selected_frame + 1 < c->count)
            ++ex_selected_frame;
        else if (c->loop)
            ex_selected_frame = 0;
        else {
            ex_anim_play = false;
            SetWindowTextW(ed_play_button, L"Oynat");
            break;
        }
    }
    SendMessageW(ex_frame, CB_SETCURSEL, (WPARAM)ex_selected_frame, 0);
    InvalidateRect(ex_preview, NULL, FALSE);
}
