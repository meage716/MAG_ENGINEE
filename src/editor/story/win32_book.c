// Senarist: karakter ve lore kitabi, sunum onizlemesi, --check-present, --check-dialogue.
// ---- karakter ve lore kitabi ----
typedef struct {
    int kind, asset;
    char key[72];
} ExBookRow; // 0 karakter, 1 lore, 2 gorev, 3 bayrak, 4 deger
enum { EX_BOOK_ROWS = 2048 };
static ExBookRow ex_book_rows[EX_BOOK_ROWS];
static int ex_book_count;
static EdQuestReward ex_book_rewards[4];
static int ex_book_reward_count;
static void ExBookRefresh(void) {
    SendMessageW(ex_book_list, LB_RESETCONTENT, 0, 0);
    ex_book_count = 0;
    EdLoreLoad();
    for (int a = 0; a < ed.project.count && ex_book_count < EX_BOOK_ROWS; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_CHARACTER) {
            ExBookRow* r = &ex_book_rows[ex_book_count++];
            r->kind = 0;
            r->asset = a;
            snprintf(r->key, sizeof(r->key), "@%s", ed.project.entries[a].id);
        }
    for (int i = 0; i < ed_lore_count && ex_book_count < EX_BOOK_ROWS; ++i)
        if (!strcmp(ed_lore[i].kind, "entry")) {
            ExBookRow* r = &ex_book_rows[ex_book_count++];
            r->kind = 1;
            r->asset = -1;
            strcpy_s(r->key, sizeof(r->key), ed_lore[i].key);
        }
    for (int a = 0; a < ed.project.count && ex_book_count < EX_BOOK_ROWS; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_QUEST) {
            ExBookRow* r = &ex_book_rows[ex_book_count++];
            r->kind = 2;
            r->asset = a;
            strcpy_s(r->key, sizeof(r->key), ed.project.entries[a].id);
        }
    for (int i = 0; i < ed.project.flag_count && ex_book_count < EX_BOOK_ROWS; ++i) {
        ExBookRow* r = &ex_book_rows[ex_book_count++];
        r->kind = 3;
        r->asset = -1;
        strcpy_s(r->key, sizeof(r->key), ed.project.flags[i]);
    }
    for (int i = 0; i < ed.project.value_count && ex_book_count < EX_BOOK_ROWS; ++i) {
        ExBookRow* r = &ex_book_rows[ex_book_count++];
        r->kind = 4;
        r->asset = -1;
        strcpy_s(r->key, sizeof(r->key), ed.project.values[i]);
    }
    static const wchar_t* kinds[5] = {L"Karakter", L"Lore", L"Görev", L"Bayrak", L"Değer"};
    for (int i = 0; i < ex_book_count; ++i) {
        wchar_t t[160];
        swprintf_s(t, 160, L"%ls: %hs", kinds[ex_book_rows[i].kind], ex_book_rows[i].key);
        SendMessageW(ex_book_list, LB_ADDSTRING, 0, (LPARAM)t);
    }
}
static void ExBookPortraits(int asset);
static void ExBookSelect(void) {
    int row = (int)SendMessageW(ex_book_list, LB_GETCURSEL, 0, 0);
    SetWindowTextW(ex_dlg_text, L"");
    SetWindowTextW(ex_fields[0], L"");
    SendMessageW(ex_dlg_effects, LB_RESETCONTENT, 0, 0);
    ex_book_reward_count = 0;
    if (row < 0) return;
    const ExBookRow* r = &ex_book_rows[row];
    for (int i = 0; i < ed_lore_count; ++i)
        if (!strcmp(ed_lore[i].key, r->key) &&
            ((r->kind == 0 && !strcmp(ed_lore[i].kind, "character")) || (r->kind == 1 && !strcmp(ed_lore[i].kind, "entry")))) {
            ExSet(ex_dlg_text, ed_lore[i].text);
            ExSet(ex_fields[0], ed_lore[i].title);
        }
    if (r->kind == 2) {
        wchar_t path[1024];
        static char text[ED_TEXT_BYTES];
        if (MagEditorAssetPath(ed.project.entries[r->asset].file, path, 1024) && EdRead(path, text, sizeof(text)))
            for (char* cursor = text; *cursor;) {
                char* line = cursor;
                while (*cursor && *cursor != '\n') ++cursor;
                if (*cursor) *cursor++ = 0;
                char* c[12];
                int k = EdDlgFields(line, c, 12);
                if (k == 2 && !strcmp(c[0], "title"))
                    ExSet(ex_fields[0], c[1]);
                else if (k == 2 && !strcmp(c[0], "steps"))
                    SendMessageW(ex_book_steps, CB_SETCURSEL, (WPARAM)(atoi(c[1]) - 1), 0);
                else if (k == 4 && !strcmp(c[0], "reward") && ex_book_reward_count < 4) {
                    EdQuestReward* q = &ex_book_rewards[ex_book_reward_count++];
                    strncpy_s(q->op, sizeof(q->op), c[1], _TRUNCATE);
                    strncpy_s(q->target, sizeof(q->target), c[2], _TRUNCATE);
                    strncpy_s(q->amount, sizeof(q->amount), c[3], _TRUNCATE);
                }
            }
        for (int i = 0; i < ex_book_reward_count; ++i) {
            wchar_t t[160];
            swprintf_s(t, 160, L"%hs %hs %hs", ex_book_rewards[i].op, ex_book_rewards[i].target, ex_book_rewards[i].amount);
            SendMessageW(ex_dlg_effects, LB_ADDSTRING, 0, (LPARAM)t);
        }
    }
    if (r->kind == 0) {
        ExBookPortraits(r->asset);
        SetWindowTextW(ex_fields[0], L"");
    }
    SetWindowTextW(ex_labels[0], r->kind == 0 ? L"Duygu adı (Portre ekle; ör. normal, angry)" : L"Başlık (lore kaydı / görev)");
    if (r->kind == 0) {
        SendMessageW(ex_book_font, CB_RESETCONTENT, 0, 0);
        ex_book_font_count = 0;
        strcpy_s(ex_book_fonts[ex_book_font_count++], 72, "");
        SendMessageW(ex_book_font, CB_ADDSTRING, 0, (LPARAM)L"Konuşma fontu: oyunun varsayılanı");
        strcpy_s(ex_book_fonts[ex_book_font_count++], 72, "pixel");
        SendMessageW(ex_book_font, CB_ADDSTRING, 0, (LPARAM)L"pixel (yerleşik 5x7)");
        static MnCharacter who;
        char keep[512];
        strcpy_s(keep, sizeof(keep), ed.error);
        bool loaded = EdCharacterLoad(r->asset, &who);
        strcpy_s(ed.error, sizeof(ed.error), keep);
        int sel = 0;
        if (loaded && !strcmp(who.font, "pixel")) sel = 1;
        for (int a = 0; a < ed.project.count && ex_book_font_count < 34; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_FONT) {
                snprintf(ex_book_fonts[ex_book_font_count], 72, "@%s", ed.project.entries[a].id);
                if (loaded && !strcmp(who.font, ex_book_fonts[ex_book_font_count])) sel = ex_book_font_count;
                wchar_t t[96];
                EdWide(ex_book_fonts[ex_book_font_count], t, 96);
                SendMessageW(ex_book_font, CB_ADDSTRING, 0, (LPARAM)t);
                ++ex_book_font_count;
            }
        SendMessageW(ex_book_font, CB_SETCURSEL, (WPARAM)sel, 0);
    }
}
static void ExBookLayout(int w, int h) {
    int x = 316;
    MoveWindow(ex_book_list, 8, 54, 300, h - 62, TRUE);
    MoveWindow(ex_labels[0], x, 54, w - x - 8, 19, TRUE);
    MoveWindow(ex_fields[0], x, 74, w - x - 8, 25, TRUE);
    MoveWindow(ex_dlg_text, x, 104, w - x - 8, h / 2 - 110, TRUE);
    int y = h / 2;
    MoveWindow(ex_book_steps, x, y, 120, 300, TRUE);
    MoveWindow(ex_dlg_effects, x, y + 30, w - x - 8, 60, TRUE);
    MoveWindow(ex_dlg_effect, x, y + 94, 150, 240, TRUE);
    MoveWindow(ex_dlg_target, x + 154, y + 94, 180, 300, TRUE);
    MoveWindow(ex_dlg_amount, x + 338, y + 94, 60, 200, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_DLG_EFFECT), x + 402, y + 94, 120, 24, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_DLG_REMOVE), x + 526, y + 94, 200, 24, TRUE);
    int ids[7] = {EX_BOOK_SAVE, EX_BOOK_LORE, EX_BOOK_DELETE, EX_BOOK_FLAG, EX_BOOK_VALUE, EX_BOOK_QUEST, EX_BOOK_DIALOGUE};
    for (int i = 0; i < 7; ++i)
        MoveWindow(GetDlgItem(ex_window, ids[i]), x + (i % 4) * 156, y + 130 + (i / 4) * 30, 150, 26, TRUE);
    MoveWindow(ex_book_image, x, y + 196, 300, 300, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_BOOK_PORTRAIT), x + 304, y + 196, 200, 26, TRUE);
    MoveWindow(ex_book_font, x, y + 230, 300, 300, TRUE);
    MoveWindow(GetDlgItem(ex_window, EX_BOOK_FONT), x + 304, y + 230, 200, 26, TRUE);
}
static void ExBookShow(void) {
    HWND c[] = {ex_book_list,
                ex_labels[0],
                ex_fields[0],
                ex_dlg_text,
                ex_book_steps,
                ex_dlg_effects,
                ex_dlg_effect,
                ex_dlg_target,
                ex_dlg_amount,
                GetDlgItem(ex_window, EX_DLG_EFFECT),
                GetDlgItem(ex_window, EX_DLG_REMOVE),
                GetDlgItem(ex_window, EX_BOOK_SAVE),
                GetDlgItem(ex_window, EX_BOOK_LORE),
                GetDlgItem(ex_window, EX_BOOK_DELETE),
                GetDlgItem(ex_window, EX_BOOK_FLAG),
                GetDlgItem(ex_window, EX_BOOK_VALUE),
                GetDlgItem(ex_window, EX_BOOK_QUEST),
                GetDlgItem(ex_window, EX_BOOK_DIALOGUE),
                ex_book_image,
                GetDlgItem(ex_window, EX_BOOK_PORTRAIT),
                ex_book_font,
                GetDlgItem(ex_window, EX_BOOK_FONT)};
    for (size_t i = 0; i < sizeof(c) / sizeof(c[0]); ++i) ShowWindow(c[i], SW_SHOW);
    SetWindowTextW(ex_labels[0], L"Başlık (lore kaydı / görev)");
}
static bool ExBookCommand(int id, int event) {
    if (id == EX_BOOK_LIST && event == LBN_SELCHANGE) {
        ExBookSelect();
        return true;
    }
    if (id == EX_DLG_EFFECT_KIND && event == CBN_SELCHANGE) {
        ExDlgFillTargets();
        return true;
    }
    if (event != BN_CLICKED) return id == EX_DLG_TEXT || id == EX_DLG_AMOUNT || (id >= EX_FIELD && id < EX_FIELD + 9);
    int row = (int)SendMessageW(ex_book_list, LB_GETCURSEL, 0, 0);
    const ExBookRow* r = row >= 0 ? &ex_book_rows[row] : NULL;
    char text[1100], title[130], name[64];
    if (id == EX_DLG_EFFECT) {
        int op = (int)SendMessageW(ex_dlg_effect, CB_GETCURSEL, 0, 0),
            target = (int)SendMessageW(ex_dlg_target, CB_GETCURSEL, 0, 0);
        char amount[24];
        if (!r || r->kind != 2 || op < 0 || op > 3 || target < 0 || ex_book_reward_count == 4 ||
            !ExText(ex_dlg_amount, amount, sizeof(amount)))
            EdFail("Görev ödülü: görev seçin; flag/set/add/give, hedef, miktar (en fazla 4).");
        else {
            EdQuestReward* q = &ex_book_rewards[ex_book_reward_count++];
            strcpy_s(q->op, sizeof(q->op), ed_dlg_effects[op]);
            strcpy_s(q->target, sizeof(q->target), ex_dlg_targets[target]);
            strcpy_s(q->amount, sizeof(q->amount), amount);
            SendMessageW(ex_dlg_effects, LB_RESETCONTENT, 0, 0);
            for (int i = 0; i < ex_book_reward_count; ++i) {
                wchar_t t[160];
                swprintf_s(t, 160, L"%hs %hs %hs", ex_book_rewards[i].op, ex_book_rewards[i].target, ex_book_rewards[i].amount);
                SendMessageW(ex_dlg_effects, LB_ADDSTRING, 0, (LPARAM)t);
            }
            EdFail("Ödül eklendi; Kaydet ile yazılır.");
        }
        EdStatus();
        return true;
    }
    if (id == EX_BOOK_FONT) {
        int pick = (int)SendMessageW(ex_book_font, CB_GETCURSEL, 0, 0);
        if (!r || r->kind != 0 || pick < 0 || pick >= ex_book_font_count)
            EdFail("Önce listeden karakter ve font seçin.");
        else if (EdSetCharacterFont(r->asset, ex_book_fonts[pick]))
            EdFail("Konuşma fontu kaydedildi (karakter dosyasında font| satırı).");
        EdStatus();
        return true;
    }
    if (id == EX_BOOK_PORTRAIT) {
        char mood[64];
        int pick = (int)SendMessageW(ex_book_image, CB_GETCURSEL, 0, 0);
        if (!r || r->kind != 0)
            EdFail("Önce listeden karakter seçin.");
        else if (!ExText(ex_fields[0], mood, sizeof(mood)) || pick < 0 || pick >= ex_book_image_count)
            EdFail("Duygu adı yazın ve görsel seçin.");
        else if (EdSetPortrait(r->asset, mood, ex_book_images[pick])) {
            ExBookPortraits(r->asset);
            EdFail("Portre kaydedildi; konuşmada {mood ad} ile seçilir.");
        }
        EdStatus();
        return true;
    }
    if (id == EX_DLG_REMOVE && r && r->kind == 0) {
        int e = (int)SendMessageW(ex_dlg_effects, LB_GETCURSEL, 0, 0);
        if (e >= 0 && e < 8 && EdSetPortrait(r->asset, ex_book_moods[e], -1))
            ExBookPortraits(r->asset);
        else
            EdFail("Listeden bir portre seçin.");
        EdStatus();
        return true;
    }
    if (id == EX_DLG_REMOVE) {
        int e = (int)SendMessageW(ex_dlg_effects, LB_GETCURSEL, 0, 0);
        if (e >= 0 && e < ex_book_reward_count) {
            memmove(&ex_book_rewards[e], &ex_book_rewards[e + 1], (size_t)(ex_book_reward_count - e - 1) * sizeof(EdQuestReward));
            --ex_book_reward_count;
            SendMessageW(ex_dlg_effects, LB_DELETESTRING, (WPARAM)e, 0);
        }
        return true;
    }
    if (id == EX_BOOK_SAVE) {
        if (!r) {
            EdFail("Listeden bir kayıt seçin.");
            EdStatus();
            return true;
        }
        if (!ExText(ex_dlg_text, text, sizeof(text)) || !ExText(ex_fields[0], title, sizeof(title))) return true;
        bool ok = false;
        if (r->kind == 0)
            ok = EdLoreSet("character", r->key, NULL, text);
        else if (r->kind == 1)
            ok = EdLoreSet("entry", r->key, title, text);
        else if (r->kind == 2)
            ok = EdQuestSave(r->asset, title, (int)SendMessageW(ex_book_steps, CB_GETCURSEL, 0, 0) + 1, ex_book_rewards,
                             ex_book_reward_count);
        else
            EdFail("Adlı değerler yalnız eklenir.");
        if (ok) {
            EdFail("Kaydedildi.");
            ExBookRefresh();
            SendMessageW(ex_book_list, LB_SETCURSEL, (WPARAM)row, 0);
            ExBookSelect();
        }
        EdStatus();
        return true;
    }
    if (id == EX_BOOK_LORE) {
        if (EdPromptText(L"Yeni lore kaydı", L"Anahtar (a-z 0-9 _ - .)", L"", name, 64) && EdLoreSet("entry", name, name, "..."))
            ExBookRefresh();
        EdStatus();
        return true;
    }
    if (id == EX_BOOK_DELETE) {
        if (r && r->kind <= 1 && EdLoreDelete(r->kind == 0 ? "character" : "entry", r->key))
            ExBookRefresh();
        else if (!r || r->kind > 1)
            EdFail("Yalnız lore kayıtları ve biyografiler silinir.");
        EdStatus();
        return true;
    }
    if (id == EX_BOOK_FLAG || id == EX_BOOK_VALUE) {
        if (EdPromptText(id == EX_BOOK_FLAG ? L"Bayrak ekle" : L"Değer ekle", L"Ad (a-z 0-9 _); koşul ve etkiler listeden seçer",
                         L"", name, 64) &&
            EdAddGameName(name, id == EX_BOOK_FLAG)) {
            EdRefresh();
            ExBookRefresh();
        }
        EdStatus();
        return true;
    }
    if (id == EX_BOOK_QUEST) {
        if (EdPromptText(L"Yeni görev", L"Ad (a-z 0-9 _)", L"", name, 64) && EdNewQuest(name, name, 1) >= 0) {
            EdRefresh();
            ExBookRefresh();
        }
        EdStatus();
        return true;
    }
    if (id == EX_BOOK_DIALOGUE) {
        if (!r || r->kind != 0) {
            EdFail("Önce konuşan karakteri listeden seçin.");
            EdStatus();
            return true;
        }
        if (EdPromptText(L"Yeni diyalog", L"Ad (a-z 0-9 _)", L"", name, 64)) {
            int d = EdNewDialogue(name, r->asset);
            EdRefresh();
            if (d >= 0) {
                ExWorkspaceOpen(d);
                return true;
            }
        }
        EdStatus();
        return true;
    }
    return false;
}
static void ExWorkspaceBook(void) {
    if (!ExWorkspaceClose(true)) return;
    if (!ed_manifest_path[0]) {
        EdFail("Önce bir proje aç.");
        EdStatus();
        return;
    }
    ex_visible = ex_book_mode = true;
    ex.active = false;
    ExSceneVisible(false);
    ShowWindow(ex_window, SW_SHOW);
    SendMessageW(ex_dlg_effect, CB_SETCURSEL, 2, 0);
    ExBookRefresh();
    ExShowFields();
    ExDlgFillTargets();
}
// Sunum (Asama 20.3): diyalog metnine etiket ekleme ve oyundaki duzenin onizlemesi; kitapta karakter portreleri.
static char ex_dlg_tags[16][48];
static int ex_dlg_tag_count;
static void ExDlgPresent(void) {
    char text[2100], line[256];
    bool choice = ex_dlg_choice >= 0 && ex_dlg_choice < ex_dlg.choices, node = ex_dlg_node >= 0 && ex_dlg_node < ex_dlg.nodes;
    if (!ExText(ex_dlg_text, text, sizeof(text))) return;
    int lang = (int)SendMessageW(ex_dlg_lang, CB_GETCURSEL, 0, 0);
    if (lang > 0 && lang <= ex_dlg_lang_count && (choice || node)) {
        char id[160], tr[2100];
        snprintf(id, sizeof(id), "%s/%s", ed.project.entries[ex.asset].id,
                 choice ? ex_dlg.choice[ex_dlg_choice].key : ex_dlg.node[ex_dlg_node].key);
        if (!EdTranslation(ex_dlg_langs[lang - 1], id, tr, sizeof(tr))) {
            wchar_t m[200];
            swprintf_s(m, 200, L"[%hs] çeviri yok (lang/%hs.tsv: %hs)", ex_dlg_langs[lang - 1], ex_dlg_langs[lang - 1], id);
            SetWindowTextW(ex_dlg_present, m);
            return;
        }
        int pages = EdPresentPages(choice ? "" : ex_dlg.speaker, tr, 1280, line, sizeof(line));
        char full[2400];
        snprintf(full, sizeof(full), "[%s] %.300s — %s", ex_dlg_langs[lang - 1], tr, pages < 0 ? "işaret hatası" : line);
        wchar_t w[1200];
        EdWide(full, w, 1200);
        SetWindowTextW(ex_dlg_present, w);
        return;
    }
    int pages = EdPresentPages(choice ? "" : ex_dlg.speaker, text, 1280, line, sizeof(line));
    wchar_t w[300];
    EdWide(pages < 0 ? line : line, w, 300);
    if (pages < 0) {
        wchar_t e[320];
        swprintf_s(e, 320, L"İşaret hatası: %ls", w);
        SetWindowTextW(ex_dlg_present, e);
    } else
        SetWindowTextW(ex_dlg_present, w);
}
static void ExDlgFillTags(void) {
    SendMessageW(ex_dlg_tag, CB_RESETCONTENT, 0, 0);
    ex_dlg_tag_count = 0;
    static MnCharacter who;
    int a = EdFindAsset(ex_dlg.speaker);
    if (a >= 0 && ed.project.entries[a].type == MAG_CONTENT_CHARACTER) {
        char keep[512];
        strcpy_s(keep, sizeof(keep), ed.error);
        if (EdCharacterLoad(a, &who))
            for (int i = 0; i < who.portraits && ex_dlg_tag_count < 8; ++i)
                snprintf(ex_dlg_tags[ex_dlg_tag_count++], 48, "{mood %s}", who.portrait[i].mood);
        strcpy_s(ed.error, sizeof(ed.error), keep);
    }
    static const char* fixed[] = {"{shake}|{/shake}", "{wave}|{/wave}", "{color FFD070}|{/color}", "{pause 500}"};
    for (int i = 0; i < 4; ++i) strcpy_s(ex_dlg_tags[ex_dlg_tag_count++], 48, fixed[i]);
    for (int i = 0; i < ex_dlg_tag_count; ++i) {
        wchar_t t[64];
        char shown[48];
        strcpy_s(shown, 48, ex_dlg_tags[i]);
        char* bar = strchr(shown, '|');
        if (bar) *bar = 0;
        EdWide(shown, t, 64);
        if (bar) wcscat_s(t, 64, L" … ");
        SendMessageW(ex_dlg_tag, CB_ADDSTRING, 0, (LPARAM)t);
    }
    SendMessageW(ex_dlg_tag, CB_SETCURSEL, 0, 0);
}
// Secili etiketi imlece ekler; cift etiket ('{shake}|{/shake}') secili metni sarar.
static bool ExDlgInsertTag(int tag) {
    if (tag < 0 || tag >= ex_dlg_tag_count) return EdFail("Etiket seçin.");
    static wchar_t text[2100], out[2300];
    GetWindowTextW(ex_dlg_text, text, 2100);
    DWORD a = 0, b = 0;
    SendMessageW(ex_dlg_text, EM_GETSEL, (WPARAM)&a, (LPARAM)&b);
    size_t n = wcslen(text);
    if (a > n) a = (DWORD)n;
    if (b > n) b = (DWORD)n;
    if (b < a) {
        DWORD t = a;
        a = b;
        b = t;
    }
    char open[48];
    strcpy_s(open, 48, ex_dlg_tags[tag]);
    char* close = strchr(open, '|');
    if (close) *close++ = 0;
    wchar_t wo[48], wc[48];
    EdWide(open, wo, 48);
    EdWide(close ? close : "", wc, 48);
    if (n + wcslen(wo) + wcslen(wc) >= 2048) return EdFail("Metin en fazla 2048 karakter.");
    swprintf_s(out, 2300, L"%.*ls%ls%.*ls%ls%ls", (int)a, text, wo, (int)(b - a), text + a, wc, text + b);
    SetWindowTextW(ex_dlg_text, out);
    DWORD caret = (DWORD)(b + wcslen(wo) + wcslen(wc));
    SendMessageW(ex_dlg_text, EM_SETSEL, caret, caret);
    ExDlgPresent();
    return true;
}
static void ExBookPortraits(int asset) {
    SendMessageW(ex_dlg_effects, LB_RESETCONTENT, 0, 0);
    static MnCharacter who;
    char keep[512];
    strcpy_s(keep, sizeof(keep), ed.error);
    bool ok = EdCharacterLoad(asset, &who);
    strcpy_s(ed.error, sizeof(ed.error), keep);
    if (!ok) return;
    for (int i = 0; i < who.portraits; ++i) {
        wchar_t t[160];
        swprintf_s(t, 160, L"Portre: %hs → %hs", who.portrait[i].mood, who.portrait[i].image);
        SendMessageW(ex_dlg_effects, LB_ADDSTRING, 0, (LPARAM)t);
        strcpy_s(ex_book_moods[i], 24, who.portrait[i].mood);
    }
    SendMessageW(ex_book_image, CB_RESETCONTENT, 0, 0);
    ex_book_image_count = 0;
    for (int a = 0; a < ed.project.count && ex_book_image_count < 128; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_IMAGE) {
            wchar_t t[96];
            swprintf_s(t, 96, L"@%hs", ed.project.entries[a].id);
            SendMessageW(ex_book_image, CB_ADDSTRING, 0, (LPARAM)t);
            ex_book_images[ex_book_image_count++] = a;
        }
    SendMessageW(ex_book_image, CB_SETCURSEL, 0, 0);
}
// --check-present: kitapta portre eklenir, diyalog metnine etiket listeden eklenir, gecersiz duygu reddedilir.
static bool ExPresentProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200], png[1024];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-present-probe-%lu", base, GetCurrentProcessId());
    if (!GetFullPathNameW(L"data\\sprites\\desk.png", 1024, png, NULL) || GetFileAttributesW(png) == INVALID_FILE_ATTRIBUTES)
        return EdFail("present probe: data\\sprites\\desk.png");
    {
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    if (!EdNewProject(folder, false)) return EdFail("present probe: project");
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    wchar_t dir[1200], target[1300];
    swprintf_s(dir, 1200, L"%ls\\data\\portraits", folder);
    swprintf_s(target, 1300, L"%ls\\angry.png", dir);
    bool ok = CreateDirectoryW(dir, NULL) && CopyFileW(png, target, FALSE) && EdOpenProject(manifest) &&
              EdProjectAppend("image image.guard_angry portraits/angry.png") && EdNewContent(MAG_CONTENT_CHARACTER, "guard") >= 0;
    EdRefresh();
    int who = EdFindAsset("@character.guard"), stage = ok ? 0 : 1;
    if (ok) {
        ExWorkspaceBook();
        int row = -1;
        for (int i = 0; i < ex_book_count; ++i)
            if (ex_book_rows[i].kind == 0 && ex_book_rows[i].asset == who) row = i;
        ok = row >= 0;
        if (ok) {
            SendMessageW(ex_book_list, LB_SETCURSEL, (WPARAM)row, 0);
            ExBookSelect();
            SetWindowTextW(ex_fields[0], L"angry");
            int pick = -1;
            for (int i = 0; i < ex_book_image_count; ++i)
                if (ex_book_images[i] == EdFindAsset("@image.guard_angry")) pick = i;
            SendMessageW(ex_book_image, CB_SETCURSEL, (WPARAM)pick, 0);
            SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_BOOK_PORTRAIT, BN_CLICKED), 0);
            static MnCharacter c;
            ok = pick >= 0 && EdCharacterLoad(who, &c) && c.portraits == 1 && !strcmp(c.portrait[0].mood, "angry") &&
                 SendMessageW(ex_dlg_effects, LB_GETCOUNT, 0, 0) == 1;
        }
    }
    if (!ok && !stage) stage = 2;
    int d = ok ? EdNewDialogue("guard", who) : -1;
    EdRefresh();
    if (d >= 0) ExWorkspaceOpen(d);
    ok = ok && d >= 0 && ex.active && ex.kind == EX_DIALOGUE;
    if (!ok && !stage) stage = 3;
    if (ok) {
        ex_dlg_node = 0;
        ex_dlg_choice = -1;
        ExShowFields();
        SetWindowTextW(ex_dlg_text, L"Dur.");
        SendMessageW(ex_dlg_text, EM_SETSEL, 0, 0);
        int mood = -1, shake = -1;
        for (int i = 0; i < ex_dlg_tag_count; ++i) {
            if (!strcmp(ex_dlg_tags[i], "{mood angry}")) mood = i;
            if (!strncmp(ex_dlg_tags[i], "{shake}", 7)) shake = i;
        }
        SendMessageW(ex_dlg_tag, CB_SETCURSEL, (WPARAM)mood, 0);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_TAG, BN_CLICKED), 0);
        SendMessageW(ex_dlg_text, EM_SETSEL, 12, 16);
        SendMessageW(ex_dlg_tag, CB_SETCURSEL, (WPARAM)shake, 0);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_TAG, BN_CLICKED), 0);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_APPLY, BN_CLICKED), 0);
        wchar_t shown[300];
        GetWindowTextW(ex_dlg_present, shown, 300);
        ok = mood >= 0 && shake >= 0 && !strcmp(ex_dlg.node[0].text, "{mood angry}{shake}Dur.{/shake}") &&
             wcsstr(shown, L"1 sayfa") != NULL;
        if (!ok) {
            char m[600], s[300];
            WideCharToMultiByte(CP_UTF8, 0, shown, -1, s, 300, NULL, NULL);
            snprintf(m, sizeof(m), "tags %d/%d node '%s' preview '%s' %s", mood, shake, ex_dlg.node[0].text, s, ed.error);
            EdFail(m);
        }
    }
    if (!ok && !stage) stage = 4;
    if (ok) {
        SetWindowTextW(ex_dlg_text, L"{mood happy}Selam.");
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_TEXT, EN_CHANGE),
                     (LPARAM)ex_dlg_text); /* cok satirli EDIT WM_SETTEXT'te EN_CHANGE gondermez */
        wchar_t shown[300];
        GetWindowTextW(ex_dlg_present, shown, 300);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_APPLY, BN_CLICKED), 0);
        ok = !strcmp(ex_dlg.node[0].text, "{mood angry}{shake}Dur.{/shake}") && wcsstr(shown, L"İşaret") != NULL;
        RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        if (ok) ed.error[0] = 0;
    }
    if (!ok && !stage) stage = 5;
    if (ok) ok = ExSave();
    ex.active = false;
    if (!ok) {
        char m[600];
        snprintf(m, sizeof(m), "present probe stage %d: %s", stage ? stage : 6, ed.error);
        EdFail(m);
    }
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    return ok;
}
// --check-dialogue: gecici projede diyalog grafigi fareyle kurulur, kitapta biyografi yazilir.
static bool ExDialogueProbe(void) {
    wchar_t base[1024], folder[1100], manifest[1200];
    GetTempPathW(1024, base);
    swprintf_s(folder, 1100, L"%lsmag-dialogue-probe-%lu", base, GetCurrentProcessId());
    if (!EdNewProject(folder, false)) return EdFail("dialogue probe: project");
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    bool ok = EdOpenProject(manifest) && EdNewContent(MAG_CONTENT_CHARACTER, "guard") >= 0 && EdAddGameName("trust", false);
    int d = ok ? EdNewDialogue("guard", EdFindAsset("@character.guard")) : -1;
    EdRefresh();
    if (d >= 0) ExWorkspaceOpen(d);
    ok = d >= 0 && ex.active && ex.kind == EX_DIALOGUE;
    if (ok) {
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_NODE, BN_CLICKED), 0);
        ex_dlg_node = 0;
        ex_dlg_choice = -1;
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_CHOICE, BN_CLICKED), 0);
        ok = ex_dlg.nodes == 2 && ex_dlg.choices == 1;
    }
    if (ok) {
        f32 pax, pay, pbx, pby;
        ExDlgPort(0, 0, &pax, &pay);
        ExDlgScreen(1, &pbx, &pby);
        ExDlgMouse(WM_LBUTTONDOWN, (int)pax - 2, (int)pay);
        ExDlgMouse(WM_MOUSEMOVE, (int)pbx + 40, (int)pby + 30);
        ExDlgMouse(WM_LBUTTONUP, (int)pbx + 40, (int)pby + 30);
        ok = !strcmp(ex_dlg.choice[0].next, "n2");
    }
    if (ok) {
        f32 pbx, pby;
        int oldx = ex_dlg.node[1].x, oldy = ex_dlg.node[1].y;
        ExDlgScreen(1, &pbx, &pby);
        ExDlgMouse(WM_LBUTTONDOWN, (int)pbx + 40, (int)pby + 5);
        ExDlgMouse(WM_MOUSEMOVE, (int)pbx + 100, (int)pby + 65);
        ExDlgMouse(WM_LBUTTONUP, (int)pbx + 100, (int)pby + 65);
        ok = ex_dlg.node[1].x == oldx + 60 && ex_dlg.node[1].y == oldy + 60;
    }
    if (ok) {
        ex_dlg_node = 0;
        ex_dlg_choice = 0;
        ExShowFields();
        SendMessageW(ex_dlg_kind, CB_SETCURSEL, 1, 0);
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_KIND, CBN_SELCHANGE), (LPARAM)ex_dlg_kind);
        SendMessageW(ex_dlg_op, CB_SETCURSEL, 2, 0);
        SetWindowTextW(ex_dlg_value, L"3");
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_DLG_RULE, BN_CLICKED), 0);
        ok = ex_dlg.choice[0].rules == 1 && !strcmp(ex_dlg.choice[0].rule[0].id, "trust") &&
             !strcmp(ex_dlg.choice[0].rule[0].op, "ge");
    }
    if (ok) {
        ok = ExSave();
        ExWorkspaceBook();
        ok = ok && ex_book_mode && ex_book_count >= 2;
        SendMessageW(ex_book_list, LB_SETCURSEL, 0, 0);
        ExBookSelect();
        SetWindowTextW(ex_dlg_text, L"Kapının bekçisi.");
        SendMessageW(ex_window, WM_COMMAND, MAKEWPARAM(EX_BOOK_SAVE, BN_CLICKED), 0);
        ok = ok && EdLoreLoad() && ed_lore_count == 1 && !strcmp(ed_lore[0].kind, "character");
        RedrawWindow(ex_window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
    if (!ok && !ed.error[0]) EdFail("dialogue probe: graph/rule/book");
    wchar_t from[1110] = {0};
    wcscpy_s(from, 1100, folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
    return ok;
}
