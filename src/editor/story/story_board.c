// Hikaye panosu ekrani (28.2): Senarist'in ilk bolumu "Bölümler". Solda bolumler alt alta, her bolumde sahne kartlari (surukle:
// siraya koy ya da baska bolume tasi; cift tik: konusmayi ac; sag tik: oynat, ac, durum, cogalt, sil), sagda secili sahnenin ya
// da bolumun formu: bagli oda/konusma/sinematik/gorev (yoksa oradan kurulur), not ve oyunun bu sahne baslarken hali.
// Alt panelin "Rapor" sekmesi de burada: canli onizlemenin gectigi dugumler, kararlar, degisen degerler. Model: editor_board.c,
// editor_report.c; oynatma preview.c ShPvPlayScene.
static struct {
    char scene[16], chapter[16]; // secili (kimlikle: geri alinca da dogru kalir)
    f32 scroll, content, px, py, offset_x, offset_y;
    int drag, drop_chapter, drop_before; // surukleme: sahne sirasi (-1 yok)
    bool moving, want_drop;
    char menu_scene[16], menu_chapter[16];
    int act[24], acts;
    uint64_t area_id;
    char area[ED_BOARD_NOTE], area_key[16]; // not alani ve ait oldugu kayit ("" yok)
    int goto_asset; // baska rolde acilacak icerik (shell.c), -1 yok
    f32 report_scroll, report_content;
    unsigned report_serial;
} brd = {.drag = -1, .goto_asset = -1};
enum { BD_PLAY_ROOM, BD_PLAY_TALK, BD_PLAY_CINEMA, BD_OPEN_ROOM, BD_OPEN_TALK, BD_OPEN_CINEMA, BD_ADD, BD_COPY, BD_DELETE, BD_STATUS,
       BD_CH_ADD, BD_CH_UP, BD_CH_DOWN, BD_CH_DELETE, BD_CH_SCENE, BD_SEP };
static const u32 bd_ref_icons[ED_BREFS] = {SHI_HOME, SHI_CHAT, SHI_VIDEO, SHI_FLAG};
static const char* bd_status_names[4] = {"Durum yok", "Taslak", "Gözden geçir", "Tamam"};

static bool BdNoteWrite(const char* key, const char* text) {
    int s = EdBoardFind(key), c = s < 0 ? EdBoardChapterFind(key) : -1;
    if (s >= 0) return !strcmp(ed_board.scene[s].note, text) || EdBoardSceneSet(s, NULL, text, -1);
    if (c >= 0) return !strcmp(ed_board.chapter[c].note, text) || EdBoardChapterSet(c, NULL, text);
    return true;
}
static void BdPending(uint64_t id, const char* text) { // not alani cizilmeden odak gitti (kaydirildi, bolum degisti)
    if (id && id == brd.area_id && brd.area_key[0]) StDone(BdNoteWrite(brd.area_key, text), "Not yazıldı.");
}
static void BdSelect(int scene, int chapter) {
    brd.scene[0] = brd.chapter[0] = 0;
    if (scene >= 0 && scene < ed_board.scenes) strcpy_s(brd.scene, sizeof(brd.scene), ed_board.scene[scene].id);
    else if (chapter >= 0 && chapter < ed_board.chapters) strcpy_s(brd.chapter, sizeof(brd.chapter), ed_board.chapter[chapter].id);
    stb.form_scroll = 0;
}
static void BdPlay(int scene, int how) {
    const bool ok = ShPvPlayScene(scene, how);
    if (ok) sh_pv.focus = true;
    StDone(ok, how == 2 ? "Önizleme sahnenin konuşmasını oynatıyor." : how == 3 ? "Önizleme sahnenin sinematiğini oynatıyor." : "Önizleme sahnenin odasında, bu sahnenin başlangıç haliyle.");
}
static int BdFirstPlay(int scene) { // karttaki oynat dugmesi: konusma, yoksa sinematik, yoksa oda
    return EdBoardAsset(scene, ED_BREF_TALK) >= 0 ? 2 : EdBoardAsset(scene, ED_BREF_CINEMA) >= 0 ? 3 : EdBoardAsset(scene, ED_BREF_ROOM) >= 0 ? 1 : 0;
}
static void BdOpen(int scene, int ref, int* selected) {
    int a = EdBoardAsset(scene, ref);
    if (a < 0) {
        StSetStatus("Bu sahneye henüz bağlı değil: sağdaki formda ekle.");
        return;
    }
    if (ref == ED_BREF_TALK) st.want_asset = a;
    else if (ref == ED_BREF_QUEST) *selected = a;
    else brd.goto_asset = a;
}
static void BdAddScene(int chapter, int after) {
    int made = EdBoardSceneAdd(chapter, after, NULL);
    StDone(made >= 0, "Sahne eklendi: başlığını sağda yaz, odasını ve konuşmasını bağla.");
    if (made >= 0) BdSelect(made, -1);
}
static void BdDeleteScene(int scene) {
    int chapter = ed_board.scene[scene].chapter, next = scene + 1 < ed_board.scenes && ed_board.scene[scene + 1].chapter == chapter ? scene : scene - 1;
    if (!EdBoardSceneDelete(scene)) {
        StSetStatus(ed.error);
        return;
    }
    if (next >= 0 && next < ed_board.scenes && ed_board.scene[next].chapter == chapter) BdSelect(next, -1);
    else BdSelect(-1, chapter);
    StSetStatus("Sahne panodan silindi; odası ve konuşması projede duruyor (Ctrl+Z geri getirir).");
}
static void BdDo(int act, int scene, int chapter, int* selected) {
    switch (act) {
    case BD_PLAY_ROOM: BdPlay(scene, 1); break;
    case BD_PLAY_TALK: BdPlay(scene, 2); break;
    case BD_PLAY_CINEMA: BdPlay(scene, 3); break;
    case BD_OPEN_ROOM: BdOpen(scene, ED_BREF_ROOM, selected); break;
    case BD_OPEN_TALK: BdOpen(scene, ED_BREF_TALK, selected); break;
    case BD_OPEN_CINEMA: BdOpen(scene, ED_BREF_CINEMA, selected); break;
    case BD_ADD: BdAddScene(ed_board.scene[scene].chapter, scene); break;
    case BD_COPY: {
        int made = EdBoardSceneCopy(scene);
        StDone(made >= 0, "Sahne çoğaltıldı.");
        if (made >= 0) BdSelect(made, -1);
    } break;
    case BD_DELETE: BdDeleteScene(scene); break;
    case BD_STATUS: {
        static const char* items[4];
        for (int i = 0; i < 4; ++i) items[i] = bd_status_names[i];
        ShFieldMenuOpen(ShId("bd.cstatus", 0), brd.px, brd.py, items, 4);
    } break;
    case BD_CH_ADD: {
        int made = EdBoardChapterAdd(NULL);
        StDone(made >= 0, "Bölüm eklendi.");
        if (made >= 0) BdSelect(-1, made), brd.scroll = 1e9f;
    } break;
    case BD_CH_UP:
    case BD_CH_DOWN: {
        int to = EdBoardChapterMove(chapter, act == BD_CH_UP ? -1 : 1);
        if (to >= 0) StSetStatus("Bölüm taşındı.");
    } break;
    case BD_CH_DELETE:
        StDone(EdBoardChapterDelete(chapter), "Bölüm ve sahne kartları silindi; içerikler projede duruyor (Ctrl+Z geri getirir).");
        BdSelect(-1, chapter < ed_board.chapters ? chapter : ed_board.chapters - 1);
        break;
    case BD_CH_SCENE: BdAddScene(chapter, -1); break;
    default: break;
    }
}
static void BdMenu(int scene, int chapter) {
    static const char* names[] = {"▶ Odadan oynat", "▶ Konuşmadan oynat", "▶ Sinematikten oynat", "Odayı aç", "Konuşmayı aç\tÇift tık", "Sinematiği aç",
                                        "Sonrasına sahne ekle", "Çoğalt\tCtrl+D", "Sil\tDelete", "Durum ▸", "+ Bölüm", "Yukarı taşı", "Aşağı taşı",
                                        "Bölümü sil", "+ Sahne", "-"};
    static const char* off[] = {"!▶ Odadan oynat", "!▶ Konuşmadan oynat", "!▶ Sinematikten oynat", "!Odayı aç", "!Konuşmayı aç\tÇift tık", "!Sinematiği aç"};
    static const char* items[24];
    int scene_menu[] = {BD_PLAY_ROOM, BD_PLAY_TALK, BD_PLAY_CINEMA, BD_SEP, BD_OPEN_ROOM, BD_OPEN_TALK, BD_OPEN_CINEMA, BD_SEP, BD_STATUS, BD_ADD, BD_COPY, BD_DELETE};
    int chapter_menu[] = {BD_CH_SCENE, BD_CH_ADD, BD_SEP, BD_CH_UP, BD_CH_DOWN, BD_SEP, BD_CH_DELETE};
    const int* list = scene >= 0 ? scene_menu : chapter_menu;
    brd.acts = scene >= 0 ? (int)(sizeof(scene_menu) / sizeof(int)) : (int)(sizeof(chapter_menu) / sizeof(int));
    brd.menu_scene[0] = brd.menu_chapter[0] = 0;
    if (scene >= 0) strcpy_s(brd.menu_scene, sizeof(brd.menu_scene), ed_board.scene[scene].id);
    else if (chapter >= 0) strcpy_s(brd.menu_chapter, sizeof(brd.menu_chapter), ed_board.chapter[chapter].id);
    for (int i = 0; i < brd.acts; ++i) {
        brd.act[i] = list[i];
        const int ref = list[i] % 3 == 0 ? ED_BREF_ROOM : list[i] % 3 == 1 ? ED_BREF_TALK : ED_BREF_CINEMA;
        items[i] = list[i] <= BD_OPEN_CINEMA && EdBoardAsset(scene, ref) < 0 ? off[list[i]] : names[list[i]];
    }
    ShFieldMenuOpen(ShId("bd.cmenu", 0), shu.in.mx, shu.in.my, items, brd.acts);
}
// Kartin bir satiri: simge + bagli icerigin adi (silinmisse kirmizi).
static void BdRefLine(ShRect r, int scene, int ref) {
    const ShTheme* t = &shu.theme;
    const EdBoardScene* s = &ed_board.scene[scene];
    const bool lost = EdBoardAsset(scene, ref) < 0;
    char text[96];
    EdStoryShortTitle(s->ref[ref][0] ? s->ref[ref] + 1 : "", text, sizeof(text));
    ShIcon((ShRect){r.x, r.y, r.h, r.h}, bd_ref_icons[ref], 11, lost ? t->danger : t->dim);
    ShTextFit(SH_FONT_BODY, (ShRect){r.x + r.h + ShDp(2), r.y, r.w - r.h - ShDp(2), r.h}, 12, lost ? t->danger : t->text, text, SH_ALIGN_LEFT);
}
static void BdCard(ShRect c, int scene, bool on, bool ghost) {
    const ShTheme* t = &shu.theme;
    const EdBoardScene* s = &ed_board.scene[scene];
    char problem[160];
    const bool bad = EdBoardProblems(scene, problem, sizeof(problem)) > 0;
    ShFillRound(c, 6, on ? t->accent_soft : ShHover(c) && !ghost ? t->hover : t->panel_alt);
    if (on) ShOutline(c, t->accent);
    if (s->status > 0) ShFill((ShRect){c.x, c.y + ShDp(5), ShDp(3), c.h - ShDp(10)}, ed_story_status_colors[s->status]);
    ShRect in = {c.x + ShDp(11), c.y + ShDp(7), c.w - ShDp(19), c.h - ShDp(12)};
    ShTextFit(SH_FONT_BOLD, (ShRect){in.x, in.y, in.w - (bad ? ShDp(20) : 0), ShDp(20)}, 13, t->text, s->title, SH_ALIGN_LEFT);
    if (bad) {
        ShRect w = {in.x + in.w - ShDp(18), in.y, ShDp(18), ShDp(20)};
        ShIcon(w, SHI_WARNING, 12, t->danger);
        ShHint(w, problem);
    }
    f32 y = in.y + ShDp(23), h = ShDp(18);
    int shown = 0;
    for (int r = 0; r < ED_BREFS && shown < 3; ++r)
        if (s->ref[r][0]) BdRefLine((ShRect){in.x, y + (f32)shown++ * h, in.w - ShDp(26), h}, scene, r);
    if (!shown) ShTextFit(SH_FONT_BODY, (ShRect){in.x, y, in.w, h}, 12, t->dim, s->note[0] ? s->note : "Oda ya da konuşma bağla", SH_ALIGN_LEFT);
}
// Duzen: bolum basligi, altinda kart izgarasi. Cizim sirasinda surukleme hedefi ve tiklar bulunur.
static void BdCanvas(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    const f32 gap = ShDp(8), card_h = ShDp(94), head = ShDp(30), min_w = ShDp(190);
    int cols = (int)((r.w + gap) / (min_w + gap));
    if (cols < 1) cols = 1;
    const f32 card_w = floorf((r.w - gap * (f32)(cols - 1)) / (f32)cols);
    if (ShHover(r) && shu.in.wheel) brd.scroll -= shu.in.wheel * ShDp(70);
    if (brd.drag >= 0 && brd.moving && ShHover(r)) { // kenara suruklenince kayar
        if (shu.in.my < r.y + ShDp(24)) brd.scroll -= ShDp(9);
        if (shu.in.my > r.y + r.h - ShDp(24)) brd.scroll += ShDp(9);
    }
    if (brd.scroll > brd.content - r.h) brd.scroll = brd.content - r.h;
    if (brd.scroll < 0) brd.scroll = 0;
    f32 y = r.y - brd.scroll;
    brd.drop_chapter = -1, brd.drop_before = -1;
    ShRect mark = {0};
    int press = -1, menu_scene = -1, menu_chapter = -1, act = -1, act_scene = -1, act_chapter = -1;
    const bool canvas_hover = ShHover(r);
    for (int c = 0, i = 0; c < ed_board.chapters; ++c) {
        const EdBoardChapter* h = &ed_board.chapter[c];
        ShRect bar = {r.x, y, r.w, head};
        const int size = EdBoardChapterSize(c);
        int done = 0;
        for (int k = i; k < i + size; ++k) done += ed_board.scene[k].status == 3;
        if (bar.y >= r.y - 1 && bar.y + bar.h <= r.y + r.h + 1) {
            const bool on = !strcmp(brd.chapter, h->id);
            f32 bw = ShButtonIconWidth("Sahne");
            ShRect add = {bar.x + bar.w - bw, bar.y + ShDp(2), bw, head - ShDp(5)}, name = {bar.x, bar.y, bar.w - bw - ShDp(6), head};
            ShFieldSeen(ShId("bd.chapter", c), name);
            ShFieldSeen(ShId("bd.addscene", c), add);
            if (ShClick(ShId("bd.chapter", c), name)) BdSelect(-1, c);
            if (on || ShHover(name)) ShFillRound(name, 4, on ? t->accent_soft : t->hover);
            char count[64];
            if (size) snprintf(count, sizeof(count), "%d sahne · %d tamam", size, done);
            else strcpy_s(count, sizeof(count), "sahne yok");
            f32 cw = fminf(ShTextWidth(SH_FONT_BODY, count, 12) + ShDp(8), name.w * 0.45f);
            ShTextFit(SH_FONT_BOLD, (ShRect){name.x + ShDp(6), name.y, name.w - cw - ShDp(12), head}, 14, t->text, h->title, SH_ALIGN_LEFT);
            ShTextFit(SH_FONT_BODY, (ShRect){name.x + name.w - cw, name.y, cw, head}, 12, t->dim, count, SH_ALIGN_LEFT);
            if (ShButtonIcon(ShId("bd.addscene", c), add, SHI_ADD, "Sahne", SH_BUTTON_QUIET, false)) act = BD_CH_SCENE, act_chapter = c;
            if (shu.in.rpressed && canvas_hover && ShHover(name)) menu_chapter = c;
        }
        const f32 top = y;
        y += head + ShDp(4);
        for (int k = 0; k < size; ++k) {
            const int s = i + k;
            ShRect card = {r.x + (f32)(k % cols) * (card_w + gap), y + (f32)(k / cols) * (card_h + gap), card_w, card_h};
            if (brd.drag >= 0 && brd.moving && canvas_hover && shu.in.my >= card.y - gap && shu.in.my < card.y + card_h && shu.in.mx >= card.x - gap && shu.in.mx < card.x + card_w) {
                const bool after = shu.in.mx > card.x + card_w * 0.5f; // kartin sag yarisi: sonrasina
                brd.drop_chapter = c, brd.drop_before = after ? k + 1 < size ? s + 1 : -1 : s;
                mark = (ShRect){after ? card.x + card_w + gap * 0.5f - ShDp(1) : card.x - gap * 0.5f - ShDp(1), card.y, ShDp(3), card_h};
            }
            if (card.y < r.y - 1 || card.y + card.h > r.y + r.h + 1) continue;
            const bool on = !strcmp(brd.scene, ed_board.scene[s].id);
            BdCard(card, s, on, false);
            ShFieldSeen(ShId("bd.card", s), card);
            const int how = BdFirstPlay(s);
            ShRect play = {card.x + card.w - ShDp(30), card.y + card.h - ShDp(30), ShDp(24), ShDp(24)};
            if (how) {
                ShFieldSeen(ShId("bd.play", s), play);
                if (ShClick(ShId("bd.play", s), play)) act = how == 1 ? BD_PLAY_ROOM : how == 2 ? BD_PLAY_TALK : BD_PLAY_CINEMA, act_scene = s;
                ShIcon(play, SHI_PLAY, 13, ShHover(play) ? t->accent : t->dim);
                ShHint(play, how == 2 ? "Konuşmasını oynat (oyun bu sahnenin başlangıç halinde)" : how == 3 ? "Sinematiğini oynat" : "Odasında oynat");
            }
            if (canvas_hover && ShHover(card)) {
                if (shu.in.pressed && !(how && ShHover(play))) press = s;
                if (shu.in.rpressed) menu_scene = s;
                if (shu.in.double_click && !(how && ShHover(play))) {
                    act_scene = s;
                    act = EdBoardAsset(s, ED_BREF_TALK) >= 0 ? BD_OPEN_TALK : EdBoardAsset(s, ED_BREF_CINEMA) >= 0 ? BD_OPEN_CINEMA : BD_OPEN_ROOM;
                }
            }
        }
        y += size ? (f32)((size + cols - 1) / cols) * (card_h + gap) : ShDp(4);
        y += ShDp(10);
        if (brd.drag >= 0 && brd.moving && canvas_hover && brd.drop_chapter < 0 && shu.in.my >= top && shu.in.my < y) { // bolumun basligi ya da bosu: sonuna
            brd.drop_chapter = c;
            mark = (ShRect){r.x, y - ShDp(8), r.w, ShDp(3)};
        }
        i += size;
    }
    { // yeni bolum
        ShRect add = {r.x, y, fminf(ShDp(160), r.w), ShDp(30)};
        if (add.y >= r.y - 1 && add.y + add.h <= r.y + r.h + 1) {
            ShFieldSeen(ShId("bd.addchapter", 0), add);
            if (ShButtonIcon(ShId("bd.addchapter", 0), add, SHI_ADD, "Bölüm", SH_BUTTON_NORMAL, false)) act = BD_CH_ADD;
        }
        y += ShDp(40);
    }
    brd.content = y + brd.scroll - r.y;
    // Surukleme: 5 dp'den sonra baslar; birakinca siraya girer, Esc vazgecer.
    if (press >= 0) {
        brd.drag = press, brd.moving = false, brd.px = shu.in.mx, brd.py = shu.in.my;
        BdSelect(press, -1);
        shu.focus = 0;
    }
    if (brd.drag >= 0) {
        if (brd.drag >= ed_board.scenes || shu.in.escape) brd.drag = -1;
        else if (shu.in.down && !brd.moving && fabsf(shu.in.mx - brd.px) + fabsf(shu.in.my - brd.py) > ShDp(5)) brd.moving = true;
        if (brd.drag >= 0 && brd.moving) {
            if (brd.drop_chapter >= 0) ShFillClip(mark, r, t->accent);
            ShRect g = {shu.in.mx + ShDp(8), shu.in.my + ShDp(8), ShDp(180), ShDp(28)};
            ShFillRound(g, 5, t->accent_soft);
            ShTextFit(SH_FONT_BOLD, ShInset(g, 5), 12, t->text, ed_board.scene[brd.drag].title, SH_ALIGN_LEFT);
        }
        if (!shu.in.down) {
            if (brd.drag >= 0 && brd.moving && brd.drop_chapter >= 0 && brd.drop_before != brd.drag) {
                int to = EdBoardSceneMove(brd.drag, brd.drop_chapter, brd.drop_before);
                StDone(to >= 0, "Sahne taşındı.");
                if (to >= 0) BdSelect(to, -1);
            }
            brd.drag = -1, brd.moving = false;
            return;
        }
    }
    // Klavye: secili sahnede.
    const int now = brd.scene[0] ? EdBoardFind(brd.scene) : -1;
    if (canvas_hover && shu.focus == 0 && now >= 0 && act < 0 && !sh_pv.focus) {
        if (shu.in.del) act = BD_DELETE, act_scene = now;
        if (shu.in.duplicate) act = BD_COPY, act_scene = now;
        const int step = (shu.in.right ? 1 : 0) - (shu.in.left ? 1 : 0) + ((shu.in.down_key ? 1 : 0) - (shu.in.up ? 1 : 0)) * cols;
        if (step && now + step >= 0 && now + step < ed_board.scenes) BdSelect(now + step, -1);
    }
    if (menu_scene >= 0 || menu_chapter >= 0) {
        brd.px = shu.in.mx, brd.py = shu.in.my;
        BdSelect(menu_scene, menu_chapter);
        BdMenu(menu_scene, menu_chapter);
    }
    if (act >= 0) {
        if (act_scene >= 0) BdSelect(act_scene, -1);
        BdDo(act, act_scene, act_chapter, selected);
    }
}
static void BdNote(AnRows* L, const char* key, const char* note, const char* placeholder) {
    ShRect box = AnNext(L);
    box.h = ShDp(26) * 5;
    AnGrow(L, box.h - ShDp(26));
    if (box.y + box.h <= L->area.y || box.y >= L->area.y + L->area.h || box.y < L->area.y - 0.5f || box.y + box.h > L->area.y + L->area.h + 0.5f) return;
    const uint64_t id = ShId("bd.note", atoi(key + 1) * 2 + (key[0] == 's'));
    ShAreaLeave(id, box);
    ShFieldSeen(ShId("bd.note", 0), box);
    if (shu.focus != id && sha.id != id) strcpy_s(brd.area, sizeof(brd.area), note);
    else brd.area_id = id, strcpy_s(brd.area_key, sizeof(brd.area_key), key); // yazilan notun sahibi: baska karta gecince oraya yazilir
    if (ShTextArea(id, box, brd.area, sizeof(brd.area), 13, SH_AREA_MULTILINE, placeholder) == SH_AREA_COMMIT && strcmp(brd.area, note))
        StDone(BdNoteWrite(key, brd.area), "Not yazıldı.");
}
// Baslangic satiri: ad secici, deger (bayrak: acik/kapali), sil. Donus: satir degisti (form bu karede yeniden okunmali).
static bool BdStartRow(AnRows* L, int scene, int k) {
    const EdBoardStart w = ed_board.scene[scene].start[k];
    ShRect r = AnNext(L);
    if (!AnShown(L, r)) return false;
    const f32 x_w = r.h, num_w = floorf(r.w * 0.36f);
    ShRect name = {r.x, r.y, r.w - num_w - x_w - ShDp(8), r.h}, value = {name.x + name.w + ShDp(4), r.y, num_w, r.h}, del = {r.x + r.w - x_w, r.y, x_w, r.h};
    static char names[ED_NAME_LIST][72], labels[ED_NAME_LIST][72];
    static const char* items[ED_NAME_LIST];
    int n = 0, picked = -1;
    if (w.kind == ED_BST_FLAG)
        for (int i = 0; i < ed.project.flag_count && n < ED_NAME_LIST; ++i, ++n) strcpy_s(names[n], 72, ed.project.flags[i]), strcpy_s(labels[n], 72, names[n]);
    else if (w.kind == ED_BST_VALUE)
        for (int i = 0; i < ed.project.value_count && n < ED_NAME_LIST; ++i, ++n) strcpy_s(names[n], 72, ed.project.values[i]), strcpy_s(labels[n], 72, names[n]);
    else
        for (int a = 0; a < ed.project.count && n < ED_NAME_LIST; ++a)
            if (ed.project.entries[a].type == (w.kind == ED_BST_ITEM ? MAG_CONTENT_ITEM : MAG_CONTENT_QUEST)) {
                strcpy_s(names[n], 72, ed.project.entries[a].id);
                EdStoryShortTitle(names[n], labels[n], 72);
                ++n;
            }
    char shown[96], label[72];
    bool known = false;
    for (int i = 0; i < n; ++i) items[i] = labels[i], known |= !strcmp(names[i], w.name);
    if (w.kind == ED_BST_ITEM || w.kind == ED_BST_QUEST) EdStoryShortTitle(w.name, label, sizeof(label));
    else strcpy_s(label, sizeof(label), w.name);
    snprintf(shown, sizeof(shown), "%s%s", known ? "" : "⚠ ", label);
    bool changed = false;
    if (ShFieldChoice(ShId("bd.sname", k), name, NULL, shown, items, n, &picked) && picked >= 0 && picked < n)
        StDone(EdBoardStartSet(scene, k, names[picked], w.n), "Başlangıç değeri yazıldı."), changed = true;
    if (w.kind == ED_BST_FLAG) {
        bool on = w.n != 0;
        if (ShFieldToggle(ShId("bd.sflag", k), value, on ? "açık" : "kapalı", &on)) StDone(EdBoardStartSet(scene, k, NULL, on), "Başlangıç değeri yazıldı."), changed = true;
    } else {
        int v = w.n;
        const char* what = w.kind == ED_BST_QUEST ? v < 0 ? "bitti" : "adım" : w.kind == ED_BST_ITEM ? "adet" : "=";
        if (ShFieldNumber(ShId("bd.sval", k * 4), value, what, &v, w.kind == ED_BST_QUEST ? -1 : w.kind == ED_BST_ITEM ? 0 : -1000000, w.kind == ED_BST_QUEST ? 32 : w.kind == ED_BST_ITEM ? 999 : 1000000, 1))
            StDone(EdBoardStartSet(scene, k, NULL, v), "Başlangıç değeri yazıldı."), changed = true;
    }
    ShFieldSeen(ShId("bd.sdel", k), del);
    if (LoSmallButton(ShId("bd.sdel", k), del, "×")) StDone(EdBoardStartDelete(scene, k), "Satır silindi."), changed = true;
    return changed;
}
static bool BdButtons(AnRows* L, const char* key, const char* const* labels, int count, int* hit) { // yan yana dugmeler (dar: iki satir)
    const f32 g = ShDp(4), full = L->area.w;
    f32 widest = ShDp(40);
    for (int i = 0; i < count; ++i)
        if (labels[i]) widest = fmaxf(widest, ShTextWidth(SH_FONT_BODY, labels[i], 12) + ShDp(28));
    int cols = count;
    while (cols > 1 && (full - g * (f32)(cols - 1)) / (f32)cols < widest) cols = (cols + 1) / 2;
    ShRect r = {0};
    bool shown = false;
    for (int i = 0; i < count; ++i) {
        if (!(i % cols)) r = AnNext(L), shown = AnShown(L, r);
        if (!shown || !labels[i]) continue;
        const f32 w = floorf((r.w - g * (f32)(cols - 1)) / (f32)cols);
        ShRect b = {r.x + (f32)(i % cols) * (w + g), r.y, w, r.h};
        ShFieldSeen(ShId(key, i), b);
        if (LoRowButton(ShId(key, i), b, labels[i], false)) return *hit = i, true;
    }
    return false;
}
static void BdSceneForm(AnRows* L, int scene, int* selected) {
    EdBoardScene s = ed_board.scene[scene];
    int picked = -1, hit = -1;
    AnHead(L, "SAHNE");
    if (AnTxt(L, "bd.title", 0, "Başlık", s.title, sizeof(s.title))) StDone(EdBoardSceneSet(scene, s.title, NULL, -1), "Başlık yazıldı.");
    if (AnPick(L, "bd.status", 0, "Durum", bd_status_names[s.status], bd_status_names, 4, &picked) && picked >= 0) StDone(EdBoardSceneSet(scene, NULL, NULL, picked), "Durum yazıldı.");
    const char* play[3] = {s.ref[ED_BREF_ROOM][0] ? "▶ Odadan" : NULL, s.ref[ED_BREF_TALK][0] ? "▶ Konuşmadan" : NULL, s.ref[ED_BREF_CINEMA][0] ? "▶ Sinematikten" : NULL};
    if ((play[0] || play[1] || play[2]) && BdButtons(L, "bd.from", play, 3, &hit)) {
        BdPlay(scene, hit + 1);
        return;
    }
    AnHead(L, "İÇİNDE NE VAR");
    static char refs[MAG_CONTENT_LIMIT][72];
    static const char* items[MAG_CONTENT_LIMIT + 2];
    static const char* const made_text[ED_BREFS] = {"Oda kuruldu ve bağlandı.", "Konuşma kuruldu ve bağlandı.", "Sinematik kuruldu ve bağlandı.", "Görev kuruldu ve bağlandı."};
    static const char* const open_text[ED_BREFS] = {"Seviyede aç", "Konuşmayı aç", "Sinematikte aç", "Görevi aç"};
    for (int r = 0; r < ED_BREFS; ++r) {
        int n = 0;
        items[n++] = "(yok)", items[n++] = "+ Yeni kur ve bağla";
        const int first = n;
        for (int a = 0; a < ed.project.count && n < MAG_CONTENT_LIMIT; ++a)
            if (ed.project.entries[a].type == ed_board_types[r]) {
                EdStoryShortTitle(ed.project.entries[a].id, refs[n - first], sizeof(refs[0]));
                items[n] = refs[n - first];
                ++n;
            }
        const bool lost = s.ref[r][0] && EdBoardAsset(scene, r) < 0;
        char shown[96] = "(yok)", title[80];
        if (s.ref[r][0]) EdStoryShortTitle(s.ref[r] + 1, title, sizeof(title)), snprintf(shown, sizeof(shown), "%s%s", lost ? "⚠ silinmiş: " : "", title);
        ShRect row = AnNext(L);
        if (!AnShown(L, row)) continue;
        const bool open = s.ref[r][0] && !lost;
        ShRect go = {row.x + row.w - row.h, row.y, row.h, row.h}, pick = {row.x, row.y, row.w - (open ? row.h + ShDp(4) : 0), row.h};
        if (ShFieldChoice(ShId("bd.ref", r), pick, ed_board_ref_names[r], shown, items, n, &picked) && picked >= 0 && picked < n) {
            if (picked == 1) StDone(EdBoardCreate(scene, r) >= 0, made_text[r]);
            else {
                int a = -1;
                if (picked)
                    for (int k = first, at = 0; at < ed.project.count && a < 0; ++at)
                        if (ed.project.entries[at].type == ed_board_types[r] && k++ == picked) a = at;
                StDone(EdBoardLink(scene, r, a), picked ? "Bağlandı." : "Bağ kaldırıldı (içerik projede duruyor).");
            }
            return;
        }
        if (open) {
            ShFieldSeen(ShId("bd.open", r), go);
            if (ShClick(ShId("bd.open", r), go)) {
                BdOpen(scene, r, selected);
                return;
            }
            if (ShHover(go)) ShFillRound(go, 4, shu.theme.hover);
            ShIcon(go, r == ED_BREF_TALK || r == ED_BREF_QUEST ? SHI_EDIT : SHI_NEW_WINDOW, 13, shu.theme.text);
            ShHint(go, open_text[r]);
        }
    }
    AnHead(L, "NOT");
    BdNote(L, s.id, s.note, "Bu sahnede ne oluyor? Oyuncu ne öğreniyor?");
    AnHead(L, "OYUN BU SAHNEDE NASIL BAŞLASIN");
    if (!s.starts && !s.at) AnInfo(L, "Boş: yeni oyundaki gibi. Sahneyi oynatınca kullanılır.");
    for (int k = 0; k < s.starts; ++k)
        if (BdStartRow(L, scene, k)) return;
    if (s.at) {
        ShRect row = AnNext(L);
        const f32 w = floorf((row.w - row.h - ShDp(8)) * 0.5f);
        if (AnShown(L, row)) {
            int x = s.x, y = s.y;
            ShRect del = {row.x + row.w - row.h, row.y, row.h, row.h};
            bool moved = ShFieldNumber(ShId("bd.atx", 0), (ShRect){row.x, row.y, w, row.h}, "Oyuncu X", &x, 0, 100000, 8);
            moved |= ShFieldNumber(ShId("bd.aty", 0), (ShRect){row.x + w + ShDp(4), row.y, w, row.h}, "Y", &y, 0, 100000, 8);
            if (moved) {
                ed_board.scene[scene].x = x, ed_board.scene[scene].y = y;
                StDone(EdBoardStore(), "Oyuncunun yeri yazıldı.");
                return;
            }
            ShFieldSeen(ShId("bd.atdel", 0), del);
            if (LoSmallButton(ShId("bd.atdel", 0), del, "×")) {
                ed_board.scene[scene].at = false;
                StDone(EdBoardStore(), "Oyuncu odanın kendi başlangıcında başlar.");
                return;
            }
        }
    }
    static const char* const add[4] = {"+ Bayrak", "+ Değer", "+ Eşya", "+ Görev"};
    if (BdButtons(L, "bd.sadd", add, 4, &hit)) {
        StDone(EdBoardStartAdd(scene, hit), "Satır eklendi.");
        return;
    }
    if (AnBtn(L, "bd.capture", 0, "Çalışan önizlemenin halini al", false)) {
        StDone(EdBoardCapture(scene, sh_pv.running ? ShPvRoomFile(Here()) : NULL), "Oyunun şu anki hali bu sahnenin başlangıcı oldu.");
        return;
    }
    AnHint(L, "Önizlemede sahnenin başına kadar oyna, sonra bas: bayraklar, değerler, eşyalar, görevler ve oyuncunun yeri yazılır.");
    if (scene > 0 && AnBtn(L, "bd.prev", 0, "Önceki sahnenin başlangıcını kopyala", false)) {
        StDone(EdBoardStartsFrom(scene, scene - 1), "Önceki sahnenin başlangıcı kopyalandı.");
        return;
    }
    if ((s.starts || s.at) && AnBtn(L, "bd.sclear", 0, "Başlangıcı temizle", false)) {
        StDone(EdBoardStartDelete(scene, -1), "Sahne yeni oyundaki gibi başlar.");
        return;
    }
    AnHead(L, "KART");
    static const char* const card[2] = {"Çoğalt", "Sil"};
    if (BdButtons(L, "bd.cardact", card, 2, &hit)) {
        BdDo(hit ? BD_DELETE : BD_COPY, scene, -1, selected);
        return;
    }
    char key[80];
    snprintf(key, sizeof(key), "board:%s", s.id);
    AnNotes(L, key);
}
static void BdChapterForm(AnRows* L, int chapter, int* selected) {
    EdBoardChapter c = ed_board.chapter[chapter];
    int hit = -1, by[4] = {0};
    AnHead(L, "BÖLÜM");
    if (AnTxt(L, "bd.ctitle", 0, "Başlık", c.title, sizeof(c.title))) StDone(EdBoardChapterSet(chapter, c.title, NULL), "Başlık yazıldı.");
    for (int i = 0; i < ed_board.scenes; ++i)
        if (ed_board.scene[i].chapter == chapter) ++by[ed_board.scene[i].status];
    char info[160];
    snprintf(info, sizeof(info), "%d sahne: %d taslak, %d gözden geçir, %d tamam", by[0] + by[1] + by[2] + by[3], by[0] + by[1], by[2], by[3]);
    AnInfo(L, info);
    AnHead(L, "NOT");
    BdNote(L, c.id, c.note, "Bölümün özeti: ne değişiyor, oyuncu nereden nereye geliyor?");
    if (AnBtn(L, "bd.cadd", 0, "+ Sahne", false)) {
        BdDo(BD_CH_SCENE, -1, chapter, selected);
        return;
    }
    const char* move[3] = {chapter > 0 ? "Yukarı taşı" : NULL, chapter + 1 < ed_board.chapters ? "Aşağı taşı" : NULL, "Bölümü sil"};
    if (BdButtons(L, "bd.cact", move, 3, &hit)) BdDo(hit == 0 ? BD_CH_UP : hit == 1 ? BD_CH_DOWN : BD_CH_DELETE, -1, chapter, selected);
}
static void StBoardBook(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    EdBoardLoad();
    int picked = -1;
    const int menu_scene = brd.menu_scene[0] ? EdBoardFind(brd.menu_scene) : -1, menu_chapter = brd.menu_chapter[0] ? EdBoardChapterFind(brd.menu_chapter) : -1;
    if (ShFieldMenuPicked(ShId("bd.cmenu", 0), &picked) && picked >= 0 && picked < brd.acts && (menu_scene >= 0 || menu_chapter >= 0))
        BdDo(brd.act[picked], menu_scene, menu_chapter, selected);
    if (ShFieldMenuPicked(ShId("bd.cstatus", 0), &picked) && picked >= 0 && picked < 4 && menu_scene >= 0)
        StDone(EdBoardSceneSet(menu_scene, NULL, NULL, picked), "Durum yazıldı.");
    if (!ed_board.chapters) {
        ShRect box = {r.x + fmaxf(0, r.w * 0.5f - ShDp(260)), r.y + r.h * 0.22f, fminf(ShDp(520), r.w), ShDp(196)};
        ShFillRound(box, 10, t->panel_alt);
        ShTextIn(SH_FONT_BOLD, (ShRect){box.x, box.y + ShDp(14), box.w, ShDp(26)}, 16, t->text, "Hikâyeni bölümlere ayır", SH_ALIGN_CENTER);
        ShTextWrap(SH_FONT_BODY, (ShRect){box.x + ShDp(24), box.y + ShDp(46), box.w - ShDp(48), ShDp(60)}, 13, t->dim,
                   "Her sahne kartı odasını, konuşmasını ve sinematiğini bir arada tutar. Oyunu istediğin sahneden, o sahnedeki eşya ve bayraklarla başlatabilirsin.", 3);
        ShRect a = {box.x + ShDp(24), box.y + box.h - ShDp(74), box.w - ShDp(48), ShDp(28)}, b = {a.x, a.y + ShDp(34), a.w, a.h};
        ShFieldSeen(ShId("bd.first", 0), a);
        ShFieldSeen(ShId("bd.first", 1), b);
        if (ShButton(ShId("bd.first", 0), a, "+ İlk bölüm", SH_BUTTON_PRIMARY)) {
            BdDo(BD_CH_ADD, -1, -1, selected);
            if (ed_board.chapters) BdAddScene(0, -1);
        }
        if (ShButton(ShId("bd.first", 1), b, "Projedeki odalardan ve konuşmalardan kur", SH_BUTTON_NORMAL)) {
            StDone(EdBoardFromProject(), "Pano kuruldu: kartları sürükleyerek sırala.");
            if (ed_board.scenes) BdSelect(0, -1);
        }
        return;
    }
    int scene = brd.scene[0] ? EdBoardFind(brd.scene) : -1, chapter = brd.chapter[0] ? EdBoardChapterFind(brd.chapter) : -1;
    if (scene < 0 && chapter < 0) { // ilk acilis, geri al: ilk sahne ya da bolum
        BdSelect(ed_board.scenes ? 0 : -1, 0);
        scene = ed_board.scenes ? 0 : -1, chapter = 0;
    }
    f32 side = fminf(fmaxf(r.w * 0.38f, ShDp(230)), ShDp(460));
    side = ShInnerSplit(14, r, side, ShDp(8), true);
    BdCanvas((ShRect){r.x, r.y, r.w - side - ShDp(8), r.h}, selected);
    scene = brd.scene[0] ? EdBoardFind(brd.scene) : -1, chapter = brd.chapter[0] ? EdBoardChapterFind(brd.chapter) : -1;
    AnRows L = StBookForm((ShRect){r.x + r.w - side, r.y, side, r.h});
    if (scene >= 0) BdSceneForm(&L, scene, selected);
    else if (chapter >= 0) BdChapterForm(&L, chapter, selected);
    StBookFormEnd(&L);
}

// --- Rapor sekmesi --------------------------------------------------------------------------------------------------------
static const u32 bd_report_icons[ED_REP_KINDS] = {SHI_PLAY, SHI_CHAT, SHI_CHECK, SHI_STAR, SHI_LAYERS, SHI_FLAG, SHI_LIST, SHI_KEY, SHI_CHECKLIST, SHI_HOME};
static void StReportPanel(ShRect r) {
    const ShTheme* t = &shu.theme;
    EdBoardLoad();
    { // ust satir: oyunun baslangici, bastan, kopyala
        const f32 h = ShDp(26), copy_w = ShButtonIconWidth("Kopyala"), again_w = ShButtonIconWidth("Baştan");
        static const char* items[ED_BOARD_SCENES + 1];
        static char labels[ED_BOARD_SCENES][200];
        items[0] = "Yeni oyun";
        const int now = sh_pv.scene[0] ? EdBoardFind(sh_pv.scene) : -1;
        for (int i = 0; i < ed_board.scenes; ++i) {
            snprintf(labels[i], sizeof(labels[i]), "%s · %s", ed_board.chapter[ed_board.scene[i].chapter].title, ed_board.scene[i].title);
            items[i + 1] = labels[i];
        }
        int picked = -1;
        ShRect pick = {r.x, r.y, r.w - copy_w - again_w - ShDp(12), h}, again = {pick.x + pick.w + ShDp(6), r.y, again_w, h}, copy = {again.x + again_w + ShDp(6), r.y, copy_w, h};
        if (ShFieldChoice(ShId("st.repfrom", 0), pick, "Oyunun başı", items[now + 1], items, ed_board.scenes + 1, &picked) && picked >= 0) {
            strcpy_s(sh_pv.scene, sizeof(sh_pv.scene), picked ? ed_board.scene[picked - 1].id : "");
            sh_pv.scene_play = 0;
            StDone(ShPvRestart(), picked ? "Önizleme bu sahnenin başlangıç haliyle yeniden başladı." : "Önizleme yeni oyunla yeniden başladı.");
        }
        ShHint(pick, "Konuşma, seçtiğin sahnenin bayrak, değer ve eşyalarıyla denenir; projeye bir şey yazılmaz.");
        ShFieldSeen(ShId("st.repagain", 0), again);
        ShFieldSeen(ShId("st.repcopy", 0), copy);
        if (ShButtonIcon(ShId("st.repagain", 0), again, SHI_REFRESH, "Baştan", SH_BUTTON_NORMAL, false)) StDone(ShPvRestart(), "Önizleme baştan.");
        if (ShButtonIcon(ShId("st.repcopy", 0), copy, SHI_COPY, "Kopyala", SH_BUTTON_NORMAL, false)) {
            static char text[256 * 1024];
            EdReportText(text, sizeof(text));
            if (sh_clip_set) sh_clip_set(text);
            StSetStatus("Rapor panoya kopyalandı.");
        }
        r.y += h + ShDp(6), r.h -= h + ShDp(6);
    }
    if (!sh_pv.running && ed_report.count <= 1) {
        ShPvLine((ShRect){r.x, r.y, r.w, ShDp(22)}, 12, t->dim, "Önizleme çalışınca geçilen satırlar, kararlar ve değişen değerler burada birikir.");
        return;
    }
    const i64 now = sh_pv.running ? ReplayStep() : 0x7FFFFFFFFFFFLL;
    ShRect list = r, sum = {r.x + r.w, r.y, 0, r.h};
    if (r.w > ShDp(520)) sum.w = floorf(r.w * 0.34f), sum.x = r.x + r.w - sum.w, list.w = r.w - sum.w - ShDp(10);
    const f32 line = ShDp(22);
    brd.report_content = (f32)ed_report.count * line;
    if (brd.report_serial != ed_report.serial) brd.report_serial = ed_report.serial, brd.report_scroll = 1e9f; // yeni satir: sona kayar
    if (ShHover(list) && shu.in.wheel) brd.report_scroll -= shu.in.wheel * line * 3;
    if (brd.report_scroll > brd.report_content - list.h) brd.report_scroll = brd.report_content - list.h;
    if (brd.report_scroll < 0) brd.report_scroll = 0;
    for (int i = 0; i < ed_report.count; ++i) {
        ShRect row = {list.x, list.y + (f32)i * line - brd.report_scroll, list.w, line};
        if (row.y < list.y - 1 || row.y + row.h > list.y + list.h + 1) continue;
        const EdReportRow* e = &ed_report.row[i];
        const bool future = e->step > now, node = e->kind >= ED_REP_NODE && e->kind <= ED_REP_BRANCH; // geri sarildi: henuz olmadi
        ShFieldSeen(ShId("st.report", i), row);
        if (node && ShHover(row)) ShFillRound(row, 4, t->hover);
        char when[24];
        const double s = (double)e->step / 60.0;
        snprintf(when, sizeof(when), "%d:%04.1f", (int)(s / 60.0), s - 60.0 * (int)(s / 60.0));
        ShTextFit(SH_FONT_BODY, (ShRect){row.x + ShDp(4), row.y, ShDp(44), line}, 11, t->dim, when, SH_ALIGN_LEFT);
        ShIcon((ShRect){row.x + ShDp(48), row.y, line, line}, bd_report_icons[e->kind], 11, future ? t->dim : e->kind == ED_REP_CHOICE ? t->accent : t->text);
        ShPvLine((ShRect){row.x + ShDp(74), row.y, row.w - ShDp(78), line}, 12, future || e->kind == ED_REP_START ? t->dim : t->text, e->text);
        if (node && ShClick(ShId("st.report", i), row)) { // satira git
            char ref[80];
            snprintf(ref, sizeof(ref), "@%s", e->asset);
            int a = EdFindAsset(ref);
            if (a >= 0 && EdStoryOpen(a)) {
                st.asset = st.want_asset = a;
                StClearMarks();
                int n = EdDlgNodeAt(&ed_story, e->key);
                StSelect(n);
                if (n >= 0 && st.canvas.w > 40) StCenterOn(n);
            }
        }
    }
    if (sum.w <= 0) return;
    ShFill((ShRect){sum.x - ShDp(6), sum.y, 1, sum.h}, t->border);
    f32 y = sum.y;
    char text[256];
#define BD_SUM(color, ...)                                                                          \
    do {                                                                                            \
        snprintf(text, sizeof(text), __VA_ARGS__);                                                  \
        if (y + line <= sum.y + sum.h + 1) ShPvLine((ShRect){sum.x, y, sum.w, line}, 12, color, text); \
        y += line;                                                                                  \
    } while (0)
    const char* asset = "";
    for (int i = ed_report.count - 1; i > 0 && !asset[0]; --i)
        if (ed_report.row[i].kind == ED_REP_NODE && ed_report.row[i].step <= now) asset = ed_report.row[i].asset;
    if (asset[0]) {
        int total = 0;
        for (int d = 0; d < MN_DIALOGUES; ++d)
            if (mag_narrative_def.dialogues[d].defined && !strcmp(mag_narrative_def.dialogues[d].key, asset)) total = mag_narrative_def.dialogues[d].node_count;
        char title[80];
        EdStoryShortTitle(asset, title, sizeof(title));
        BD_SUM(t->text, "%s: %d / %d düğüm görüldü", title, EdReportNodes(asset, now), total);
    }
    BD_SUM(t->text, "%d karar", EdReportCount(ED_REP_CHOICE, now));
    int changed = 0;
    for (int i = 0; i < ed.project.flag_count; ++i)
        if (ed_report.flag[i] != ed_report.flag0[i] && ++changed) BD_SUM(t->accent, "%s: %s", ed.project.flags[i], ed_report.flag[i] ? "açık" : "kapalı");
    for (int i = 0; i < ed.project.value_count; ++i)
        if (ed_report.value[i] != ed_report.value0[i] && ++changed) BD_SUM(t->accent, "%s: %lld → %lld", ed.project.values[i], (long long)ed_report.value0[i], (long long)ed_report.value[i]);
    for (int i = 0; i < ed_report.items; ++i)
        if (ed_report.item[i] != ed_report.item0[i] && ++changed) BD_SUM(t->accent, "%s: %d → %d", EdReportItem(i), ed_report.item0[i], ed_report.item[i]);
    for (int i = 0; i < MN_QUESTS; ++i)
        if (ed_report.quest[i] != ed_report.quest0[i] && ++changed) {
            char to[32];
            BD_SUM(t->accent, "%.100s: %s", mag_narrative_def.quests[i].title, EdReportQuestText(ed_report.quest[i], to, sizeof(to)));
        }
    if (!changed) BD_SUM(t->dim, "Değişen değer yok");
#undef BD_SUM
}
