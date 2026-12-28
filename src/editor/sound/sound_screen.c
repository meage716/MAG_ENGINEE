// Ses rolu ekrani (Asama 25.7e). Solda ses kutuphanesi (her satirda dinle, ad, sure, kucuk dalga bicimi); ustte iceri al
// ve durdur; sagda secili sesin buyuk dalga bicimi ve kullanildigi yerler, oda sesi (muzik, ortam, gerilim katmanlari,
// adim zemini), projenin adim sesi tablosu ve karistirici (varsayilan duzeyler; onizlemede hemen). Dinleme kabugun
// istegiyle (Windows calici, SH_REQ_PLAY_SOUND; bos ad durdurur). Model: editor_sound.c. 25.7f: secili seste tempo (muzik),
// cesitleme ve cesit sesler (efekt); odada konumlu sesler kucuk haritada surukle-birak.
static struct {
    int room, selected_shown;
    bool want_import;
    char want_play[96]; // calinacak ses (@sound.x); "-" durdur
    char playing[96];
    f32 list_scroll, form_scroll, form_content;
    char new_floor[32];
    char status[200];
    int drag; // suruklenen konumlu ses (sira + 1)
    f32 drag_x, drag_y;
    int menu_sound; // 27.5c: sag tik menusunun sesi
    ShZoom map_zoom; // konumlu ses haritasi: tekerlek yakinlastirir, orta tus kaydirir
    ShRect map_rect; // son karede haritanin yeri (form kaydirmasi ustunde tekerlegi almaz)
} so = {.room = -1, .menu_sound = -1};

static void SoSetStatus(const char* text) { strncpy_s(so.status, sizeof(so.status), text ? EdExplained(text) : "", _TRUNCATE); }
static void SoDone(bool ok, const char* text) { SoSetStatus(ok ? text : ed.error); }
// Dalga bicimi: parcalar ortadan simetrik cubuk.
static void SoWave(ShRect r, const EdSoundShape* s, u32 color) {
    if (!s || r.w < 4 || r.h < 4) return;
    int bars = (int)r.w < s->n ? (int)r.w : s->n;
    f32 bw = r.w / (f32)bars, mid = r.y + r.h * 0.5f;
    for (int k = 0; k < bars; ++k) {
        f32 p = s->peaks[(size_t)k * (size_t)s->n / (size_t)bars], h = fmaxf(1.0f, p * r.h);
        ShFill((ShRect){r.x + (f32)k * bw, mid - h * 0.5f, fmaxf(1.0f, bw - 1), h}, color);
    }
}
// Odanin kucuk haritasi: oda, oyuncunun baslangici, konumlu seslerin duyulma alani; nokta surukle -> yeni yer (birakinca).
static bool SoEmitterMap(ShRect m, const EdEmitter* em, int n) {
    const ShTheme* t = &shu.theme;
    ShFillRound(m, 4, StMix(t->panel, 0x000000, 0.25f));
    ShFieldSeen(ShId("so.map", 0), m);
    if (ed.doc.width < 1 || ed.doc.height < 1) return false;
    so.map_rect = m;
    f32 k;
    ShRect room = ShZoomView(&so.map_zoom, m, (f32)ed.doc.width, (f32)ed.doc.height, 4, &k);
    ShFillClip(room, m, StMix(ed.doc.background & 0xFFFFFF, t->panel, 0.5f));
    ShOutlineClip(room, m, t->border);
    ShFillClip((ShRect){room.x + (f32)ed.doc.x * k - 3, room.y + (f32)ed.doc.y * k - 3, 6, 6}, m, t->dim); // oyuncunun baslangici
    for (int i = 0; i < n; ++i) {
        f32 x = room.x + (f32)em[i].x * k, y = room.y + (f32)em[i].y * k, r = (f32)em[i].radius * k;
        if (so.drag == i + 1) x = so.drag_x, y = so.drag_y;
        for (int a = 0; a < 64; ++a) { // duyulma alani: haritaya kirpilan noktali halka
            f32 px = x + cosf((f32)a * 0.0981748f) * r, py = y + sinf((f32)a * 0.0981748f) * r;
            if (px > m.x + 1 && py > m.y + 1 && px < m.x + m.w - 3 && py < m.y + m.h - 3) ShFill((ShRect){px, py, 2, 2}, StMix(t->accent, t->panel, 0.4f));
        }
    }
    for (int i = 0; i < n; ++i) {
        f32 x = room.x + (f32)em[i].x * k, y = room.y + (f32)em[i].y * k, d = ShDp(10);
        if (so.drag == i + 1) x = so.drag_x, y = so.drag_y;
        ShRect dot = {x - d * 0.5f, y - d * 0.5f, d, d};
        ShFieldSeen(ShId("so.dot", i), dot);
        if (dot.x >= m.x && dot.y >= m.y && dot.x + d <= m.x + m.w && dot.y + d <= m.y + m.h) ShFillRound(dot, d * 0.5f, so.drag == i + 1 ? t->text : t->accent);
        if (!so.drag && !ShZoomOnBadge(&so.map_zoom, m) && ShHover(m) && shu.in.pressed && ShHover((ShRect){dot.x - 4, dot.y - 4, dot.w + 8, dot.h + 8})) so.drag = i + 1, so.drag_x = x, so.drag_y = y;
    }
    if (so.drag > 0 && so.drag <= n) {
        ShRect lim = ShClipRect(room, m);
        so.drag_x = fminf(fmaxf(shu.in.mx, lim.x), lim.x + lim.w);
        so.drag_y = fminf(fmaxf(shu.in.my, lim.y), lim.y + lim.h);
        if (!shu.in.down) {
            const EdEmitter* e = &em[so.drag - 1];
            int x = (int)((so.drag_x - room.x) / k + 0.5f), y = (int)((so.drag_y - room.y) / k + 0.5f);
            so.drag = 0;
            SoDone(EdLvSetEmitter(e->row, e->ref, x, y, e->radius), "Konumlu ses taşındı.");
            return true;
        }
    } else so.drag = 0;
    ShZoomBadge(&so.map_zoom, m, "so.zoomfit");
    return false;
}
static void SoPlay(int asset) {
    if (asset < 0) {
        strcpy_s(so.want_play, sizeof(so.want_play), "-");
        so.playing[0] = 0;
        return;
    }
    snprintf(so.want_play, sizeof(so.want_play), "@%s", ed.project.entries[asset].id);
    strcpy_s(so.playing, sizeof(so.playing), so.want_play);
}
static int SoSounds(int* list, const char** names, char ids[][64], int cap) {
    int n = 0;
    for (int a = 0; a < ed.project.count && n < cap; ++a)
        if (ed.project.entries[a].type == MAG_CONTENT_SOUND) {
            const char* dot = strchr(ed.project.entries[a].id, '.');
            strcpy_s(ids[n], 64, dot ? dot + 1 : ed.project.entries[a].id);
            list[n++] = a;
            for (int k = n - 1; k > 0 && strcmp(ids[k], ids[k - 1]) < 0; --k) { // ada gore sirali
                char swap[64];
                strcpy_s(swap, 64, ids[k]), strcpy_s(ids[k], 64, ids[k - 1]), strcpy_s(ids[k - 1], 64, swap);
                int b = list[k];
                list[k] = list[k - 1], list[k - 1] = b;
            }
        }
    if (names)
        for (int i = 0; i < n; ++i) names[i] = ids[i];
    return n;
}
// Sol: kutuphane.
static void SoLibrary(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    static int list[256];
    static char ids[256][64];
    int n = SoSounds(list, NULL, ids, 256);
    ShFillRound(r, 6, t->panel_alt);
    if (ShHover(r) && shu.in.wheel) so.list_scroll -= shu.in.wheel * ShDp(60);
    f32 rh = ShDp(46), total = (f32)n * (rh + ShDp(4));
    if (so.list_scroll > total - r.h + ShDp(8)) so.list_scroll = total - r.h + ShDp(8);
    if (so.list_scroll < 0) so.list_scroll = 0;
    if (!n) {
        ShTextWrap(SH_FONT_BODY, ShInset(r, 12), 13, t->dim, "Ses yok: üstteki düğmeyle WAV ya da OGG içeri al, ya da dosyayı buraya bırak.", 3);
        return;
    }
    for (int i = 0; i < n; ++i) {
        ShRect row = {r.x + ShDp(6), r.y + ShDp(6) + (f32)i * (rh + ShDp(4)) - so.list_scroll, r.w - ShDp(12), rh};
        if (row.y < r.y || row.y + row.h > r.y + r.h) continue;
        int a = list[i];
        bool on = a == *selected;
        ShFillRound(row, 5, on ? StMix(t->accent, t->panel, 0.7f) : (ShHover(row) ? t->hover : t->panel));
        ShRect play = {row.x + ShDp(6), row.y + ShDp(9), ShDp(28), ShDp(28)};
        char ref[72];
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[a].id);
        bool playing = !strcmp(so.playing, ref);
        ShFieldSeen(ShId("so.play", i), play);
        if (LoSmallButton(ShId("so.play", i), play, playing ? "■" : "▶")) SoPlay(playing ? -1 : a), *selected = a;
        const EdSoundShape* s = EdSoundPeaks(a, 96);
        char info[96];
        snprintf(info, sizeof(info), "%s", ids[i]);
        ShPvLine((ShRect){row.x + ShDp(42), row.y + ShDp(2), row.w * 0.45f, ShDp(22)}, 13, t->text, info);
        if (s) snprintf(info, sizeof(info), "%.1f sn · %s%s", (double)s->seconds, s->channels == 2 ? "stereo" : "mono", s->stream ? " · akış" : "");
        ShPvLine((ShRect){row.x + ShDp(42), row.y + ShDp(22), row.w * 0.45f, ShDp(20)}, 11, t->dim, s ? info : "okunamadı");
        ShRect wave = {row.x + row.w * 0.5f, row.y + ShDp(6), row.w * 0.5f - ShDp(8), row.h - ShDp(12)};
        SoWave(wave, s, on ? t->accent : StMix(t->accent, t->panel, 0.4f));
        ShFieldSeen(ShId("so.row", i), row);
        if (ShClick(ShId("so.row", i), (ShRect){row.x + ShDp(38), row.y, row.w - ShDp(38), row.h})) *selected = a;
        if (ShHover(row) && shu.in.rpressed) { // 27.5c sag tik: sesle yapilabilenler
            static const char* items[9] = {"▶ Dinle", "Odanın müziği yap", "Odanın ortam sesi yap", "Konumlu ses olarak ekle (oda ortası)", "-",
                                           "Yeniden adlandır\tF2", "Çoğalt\tCtrl+D", "Sil\tDelete", "■ Bütün sesleri durdur"};
            *selected = a;
            so.menu_sound = a;
            ShFieldMenuOpen(ShId("so.cmenu", 0), shu.in.mx, shu.in.my, items, 9);
            shu.in.rpressed = false;
        }
    }
    int picked = -1;
    if (ShFieldMenuPicked(ShId("so.cmenu", 0), &picked) && so.menu_sound >= 0 && so.menu_sound < ed.project.count) {
        int a = so.menu_sound;
        char ref[72];
        snprintf(ref, sizeof(ref), "@%s", ed.project.entries[a].id);
        bool room = so.room >= 0 && EdLvRoom(so.room);
        if (picked == 0) SoPlay(a);
        else if ((picked >= 1 && picked <= 3) && !room) SoDone(EdFail("Önce sağda bir oda seç."), "");
        else if (picked == 1 || picked == 2) SoDone(EdLvSetRoomText(picked == 1 ? "music" : "ambience", ref) && EdLvSave(), picked == 1 ? "Odanın müziği oldu." : "Odanın ortam sesi oldu.");
        else if (picked == 3) SoDone(EdLvSetEmitter(-1, ref, ed.doc.width / 2, ed.doc.height / 2, 800), "Konumlu ses eklendi: haritada sürükle.");
        else if (picked == 5) ShAskRename(a);
        else if (picked == 6) ShAskDuplicate(a);
        else if (picked == 7) ShAskDelete(a);
        else if (picked == 8) SoPlay(-1);
    }
    if (ShHover(r) && !shu.focus && *selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_SOUND) {
        if (shu.in.del) ShAskDelete(*selected), shu.in.del = false;
        if (shu.in.f2) ShAskRename(*selected), shu.in.f2 = false;
        if (shu.in.duplicate) ShAskDuplicate(*selected), shu.in.duplicate = false;
    }
}
// Sag: secili ses, oda sesi, adim sesleri, karistirici.
static void SoForm(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    ShFillRound(r, 6, t->panel_alt);
    ShRect area = ShInset(r, 8);
    if (ShHover(area) && !ShHover(so.map_rect) && shu.in.wheel) so.form_scroll -= shu.in.wheel * ShDp(60);
    so.map_rect = (ShRect){0}; // harita bu karede cizilirse yeniden yazilir
    if (so.form_scroll > so.form_content - area.h) so.form_scroll = so.form_content - area.h;
    if (so.form_scroll < 0) so.form_scroll = 0;
    AnRows L = {area, area.y, ShDp(26), so.form_scroll};
    static int list[256];
    static char ids[256][64];
    static const char* names[257];
    static char refs[257][72];
    int n = SoSounds(list, names + 1, ids, 256), picked = -1;
    names[0] = "(yok)", refs[0][0] = 0;
    for (int i = 0; i < n; ++i) snprintf(refs[i + 1], 72, "@%s", ed.project.entries[list[i]].id);
    // Secili ses.
    if (*selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_SOUND) {
        char head[96];
        snprintf(head, sizeof(head), "SES · %s", ed.project.entries[*selected].id);
        AnHead(&L, head);
        const EdSoundShape* s = EdSoundPeaks(*selected, 400);
        ShRect wave = AnNext(&L);
        wave.h = ShDp(80);
        AnGrow(&L, wave.h - ShDp(26));
        if (AnShown(&L, wave)) {
            ShFillRound(wave, 4, StMix(t->panel, 0x000000, 0.3f));
            SoWave(ShInset(wave, 4), s, t->accent);
        }
        if (s) {
            char info[128];
            snprintf(info, sizeof(info), "%.2f sn · %s · %d Hz%s", (double)s->seconds, s->channels == 2 ? "stereo" : "mono", s->rate, s->stream ? " · uzun ses akarak çalar" : "");
            AnInfo(&L, info);
        }
        if (AnBtn(&L, "so.listen", 0, "▶ Dinle", false)) SoPlay(*selected);
        if (AnBtn(&L, "so.stop", 0, "■ Durdur", false)) SoPlay(-1);
        static char uses[16][128];
        int u = EdSoundUses(*selected, uses, 16);
        AnHead(&L, "KULLANILDIĞI YERLER");
        for (int i = 0; i < u; ++i) AnInfo(&L, uses[i]);
        if (!u) AnInfo(&L, "Henüz hiçbir yerde: aşağıda bir odaya müzik ya da ortam sesi yap.");
        MagSoundOption o = EdSoundOption(*selected);
        AnHead(&L, "ALTYAZI");
        char caption[MAG_CAPTION_BYTES];
        strcpy_s(caption, sizeof(caption), o.caption);
        if (AnTxt(&L, "so.caption", 0, "Yazısı", caption, sizeof(caption))) {
            SoDone(EdSoundSetCaption(*selected, caption), caption[0] ? "Altyazı yazıldı: oyuncu ayarlardan açınca ses çalarken ekranda çıkar." : "Altyazı silindi.");
            return;
        }
        AnHint(&L, "Duymayan ya da sesi kapalı oynayan oyuncu için. Köşeli parantez koyma, oyun ekler. Örnek: kapı gıcırdar.");
        // 25.7f: muzik olarak tempo; efekt olarak cesitleme ve cesit sesler (project.mag).
        AnHead(&L, "MÜZİK OLARAK: TEMPO");
        int bpm = o.bpm, beats = o.beats ? o.beats : 4;
        if (AnNum(&L, "so.bpm", 0, "Vuruş/dk (0: yok)", &bpm, 0, 300, 5) && bpm != o.bpm) {
            if (bpm > 0 && bpm < 30) bpm = o.bpm ? 0 : 30;
            SoDone(EdSoundSetTempo(*selected, bpm, beats), bpm ? "Tempo yazıldı: yeni parça ve gerilim katmanı ölçü başında girer." : "Tempo silindi.");
            return;
        }
        if (o.bpm && AnNum(&L, "so.beats", 0, "Ölçüde vuruş", &beats, 1, 16, 1) && beats != o.beats) {
            SoDone(EdSoundSetTempo(*selected, o.bpm, beats), "Ölçü yazıldı.");
            return;
        }
        AnHead(&L, "EFEKT OLARAK: ÇEŞİTLEME");
        int pitch = o.pitch, volume = o.volume;
        if (AnNum(&L, "so.pitch", 0, "Perde ± %", &pitch, 0, 50, 2) && pitch != o.pitch) {
            SoDone(EdSoundSetVary(*selected, pitch, volume), "Çeşitleme yazıldı: her çalışta perde biraz değişir.");
            return;
        }
        if (AnNum(&L, "so.vol", 0, "Ses − % (en çok)", &volume, 0, 90, 5) && volume != o.volume) {
            SoDone(EdSoundSetVary(*selected, pitch, volume), "Çeşitleme yazıldı.");
            return;
        }
        for (int i = 0; i < o.alt_count; ++i) {
            char text[120];
            snprintf(text, sizeof(text), "Çeşit: %s", o.alts[i] + 1);
            AnInfo(&L, text);
            if (AnBtn(&L, "so.altdel", i, "Bu çeşidi çıkar", false)) {
                SoDone(EdSoundAlt(*selected, EdFindAsset(o.alts[i]), false), "Çeşit çıkarıldı.");
                return;
            }
        }
        if (o.alt_count < MAG_SOUND_ALT_LIMIT && n > 1 && AnPick(&L, "so.altadd", 0, "+ Çeşit ses", "(seç: her çalışta biri)", names + 1, n, &picked) && picked >= 0 && picked < n) {
            SoDone(EdSoundAlt(*selected, list[picked], true), "Çeşit eklendi: her çalışta seslerden biri çalar.");
            return;
        }
    }
    // Oda sesi.
    AnHead(&L, "ODA SESİ");
    {
        static const char* rooms[MAG_CONTENT_LIMIT];
        static char room_refs[MAG_CONTENT_LIMIT][72];
        static int room_assets[MAG_CONTENT_LIMIT];
        int rc = 0;
        for (int a = 0; a < ed.project.count && rc < MAG_CONTENT_LIMIT; ++a)
            if (ed.project.entries[a].type == MAG_CONTENT_ROOM) snprintf(room_refs[rc], 72, "@%s", ed.project.entries[a].id), rooms[rc] = room_refs[rc], room_assets[rc++] = a;
        if (so.room >= ed.project.count || (so.room >= 0 && ed.project.entries[so.room].type != MAG_CONTENT_ROOM)) so.room = -1; // proje degismis
        if (so.room < 0 && rc) {
            so.room = room_assets[0];
            for (int i = 0; i < rc; ++i)
                if (ed.loaded && !strcmp(ed.file, ed.project.entries[room_assets[i]].file)) so.room = room_assets[i];
        }
        char room_ref[72] = "(yok)";
        if (so.room >= 0) snprintf(room_ref, sizeof(room_ref), "@%s", ed.project.entries[so.room].id);
        if (AnPick(&L, "so.room", 0, "Oda", room_ref, rooms, rc, &picked) && picked >= 0 && picked < rc)
            so.room = room_assets[picked];
    }
    if (so.room >= 0 && EdLvRoom(so.room)) {
        static const char* keys[2] = {"music", "ambience"};
        static const char* labels[2] = {"Müzik", "Ortam sesi"};
        for (int k = 0; k < 2; ++k) {
            char now[96];
            EdLvRoomText(keys[k], now, sizeof(now));
            if (AnPick(&L, k ? "so.amb" : "so.music", 0, labels[k], now[0] ? now : "(yok)", names, n + 1, &picked) && picked >= 0 && picked <= n) {
                bool ok = EdLvSetRoomText(keys[k], picked ? refs[picked] : NULL) && EdLvSave();
                SoDone(ok, k ? "Ortam sesi yazıldı." : "Müzik yazıldı.");
            }
        }
        { // odanin yankisi ve duvar arkasindan bogukluk (Eksikler 18)
            static const char* const places[MAG_ECHOES + 1] = {"(yok)", "Küçük oda", "Taş oda", "Salon", "Taş koridor", "Banyo", "Mağara", "Boru / lağım", "Orman"};
            char now[96], *w[4], *context = NULL;
            int kind = 0, amount = 0, words = 1;
            EdLvRoomText("echo", now, sizeof(now));
            w[0] = "echo";
            for (char* word = strtok_s(now, " ", &context); word && words < 4; word = strtok_s(NULL, " ", &context)) w[words++] = word;
            if (!MagEchoRecord(w, words, &kind, &amount)) kind = amount = 0;
            char line[64];
            if (AnPick(&L, "so.echo", 0, "Yankı", places[amount ? kind + 1 : 0], places, MAG_ECHOES + 1, &picked) && picked >= 0 && picked <= MAG_ECHOES) {
                if (picked) sprintf_s(line, sizeof(line), "%s %d", mag_echo_names[picked - 1], amount ? amount : 60);
                SoDone(EdLvSetRoomText("echo", picked ? line : NULL) && EdLvSave(), picked ? "Yankı yazıldı: efektler ve ortam sesi bu odada yankılanır." : "Yankı kaldırıldı.");
                return;
            }
            AnHint(&L, "Adım, kapı, damla gibi sesler odanın büyüklüğünü duyurur. Müzik, arayüz ve seslendirme yankılanmaz.");
            int level = amount;
            if (amount && AnNum(&L, "so.echoamt", 0, "Yankı %", &level, 1, 100, 5) && level != amount) {
                sprintf_s(line, sizeof(line), "%s %d", mag_echo_names[kind], level);
                SoDone(EdLvSetRoomText("echo", line) && EdLvSave(), "Yankı yazıldı.");
                return;
            }
            char value[32];
            bool walls = EdSettingValue("sound_walls", value, sizeof(value)) && !strcmp(value, "true");
            if (AnTog(&L, "so.walls", 0, "Duvarın arkasındaki ses boğuk (proje)", &walls))
                SoDone(EdSetSettingKey("sound_walls", walls ? "true" : NULL), walls ? "Konumlu sesler duvarın arkasından boğuk gelir." : "Duvar sesi kesmez.");
            AnHint(&L, "Konumlu ses ile oyuncunun arasında geçilmez karo ya da bölme duvarı varsa tizleri kesilir. Kapıdan geçince açılır.");
        }
        // Gerilim katmanlari (muzigin ustune; gerilim esigi gecince acilir).
        int rows[4], levels[4];
        char layer_refs[4][64];
        int lc = EdLvMusicLayers(rows, layer_refs, levels, 4), remove = -1;
        for (int i = 0; i < lc; ++i) {
            if (AnPick(&L, "so.layer", i, "Katman", layer_refs[i], names + 1, n, &picked) && picked >= 0 && picked < n) {
                char line[128];
                sprintf_s(line, sizeof(line), "music_layer %s %d", refs[picked + 1], levels[i]);
                SoDone(EdLvPutRow(rows[i], line) && EdLvSave(), "Katman yazıldı.");
                return;
            }
            int level = levels[i];
            if (AnNum(&L, "so.level", i, "Gerilim eşiği %", &level, 1, 100, 5) && level != levels[i]) {
                char line[128];
                sprintf_s(line, sizeof(line), "music_layer %s %d", layer_refs[i], level);
                SoDone(EdLvPutRow(rows[i], line) && EdLvSave(), "Eşik yazıldı.");
                return;
            }
            if (AnBtn(&L, "so.ldel", i, "Bu katmanı sil", false)) remove = i;
        }
        if (remove >= 0) {
            SoDone(EdLvPutRow(rows[remove], NULL) && EdLvSave(), "Katman silindi.");
            return;
        }
        if (lc < 4 && n && AnBtn(&L, "so.ladd", 0, "+ Gerilim katmanı (kovalamada açılır)", false)) {
            char line[128];
            sprintf_s(line, sizeof(line), "music_layer %s 50", refs[1]);
            SoDone(EdLvPutRow(-1, line) && EdLvSave(), "Katman eklendi: gerilim %50'yi geçince duyulur.");
            return;
        }
        // 25.7f: konumlu sesler (ortam grubunda dongu; oyuncuya yaklastikca duyulur, sol/sag).
        static EdEmitter em[16];
        int ec = EdLvEmitters(em, 16);
        AnInfo(&L, ec ? "Konumlu sesler: haritada noktayı sürükle; halka duyulduğu alan." : "Konumlu ses yok: buzdolabı, saat, damla… odanın bir noktasından duyulur.");
        if (ec) {
            ShRect m = AnNext(&L);
            m.h = ShDp(150);
            AnGrow(&L, m.h - ShDp(26));
            if (AnShown(&L, m) && SoEmitterMap(m, em, ec)) return;
        }
        for (int i = 0; i < ec; ++i) {
            if (AnPick(&L, "so.em", i, "Konumlu ses", em[i].ref, names + 1, n, &picked) && picked >= 0 && picked < n) {
                SoDone(EdLvSetEmitter(em[i].row, refs[picked + 1], em[i].x, em[i].y, em[i].radius), "Konumlu ses yazıldı.");
                return;
            }
            int radius = em[i].radius;
            if (AnNum(&L, "so.emr", i, "Duyulma yarıçapı", &radius, 50, 5000, 50) && radius != em[i].radius) {
                SoDone(EdLvSetEmitter(em[i].row, em[i].ref, em[i].x, em[i].y, radius), "Yarıçap yazıldı.");
                return;
            }
            if (AnBtn(&L, "so.emdel", i, "Bu konumlu sesi sil", false)) {
                SoDone(EdLvSetEmitter(em[i].row, NULL, 0, 0, 0), "Konumlu ses silindi.");
                return;
            }
        }
        if (ec < 16 && n && AnBtn(&L, "so.emadd", 0, "+ Konumlu ses (seçili ses, oda ortası)", false)) {
            bool sound = *selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_SOUND;
            char ref[72];
            if (sound) sprintf_s(ref, sizeof(ref), "@%s", ed.project.entries[*selected].id);
            SoDone(EdLvSetEmitter(-1, sound ? ref : refs[1], ed.doc.width / 2, ed.doc.height / 2, 800), "Konumlu ses eklendi: haritada sürükle.");
            return;
        }
        // Adim zemini.
        static const char* floors[33];
        static char floor_names[33][32];
        int fc = LiFloors(floors, floor_names, 33);
        char floor[32];
        EdLvRoomText("floor", floor, sizeof(floor));
        if (fc > 1 && AnPick(&L, "so.floor", 0, "Adım zemini", floor[0] ? floor : "(yok)", floors, fc, &picked) && picked >= 0 && picked < fc)
            SoDone(EdLvSetRoomText("floor", picked ? floor_names[picked] : NULL) && EdLvSave(), "Zemin yazıldı.");
    }
    // Adim sesleri (proje).
    AnHead(&L, "ADIM SESLERİ (zemin → ses)");
    {
        static const char* floors[33];
        static char floor_names[33][32];
        int fc = LiFloors(floors, floor_names, 33);
        for (int f = 1; f < fc; ++f) {
            char now[80] = "";
            const char* sound = EdFootstepSound(floor_names[f]);
            if (sound[0]) snprintf(now, sizeof(now), "%s%.78s", sound[0] == '@' ? "" : "@", sound);
            if (AnPick(&L, "so.step", f, !strcmp(floor_names[f], "default") ? "Her yer (default)" : floor_names[f], now[0] ? now : "(yok)", names, n + 1, &picked) && picked >= 0 && picked <= n) {
                SoDone(EdSetFootstep(floor_names[f], picked ? refs[picked] : ""), "Adım sesi yazıldı.");
                return;
            }
        }
        if (fc > 1 && EdPlayerFeet(false) > 0) { // zemin var ama yuruyus sessiz: animasyonda isaretli kare yok
            AnInfo(&L, "Oyuncunun yürüyüşünde adım karesi işaretli değil: ses çıkmaz.");
            if (AnBtn(&L, "so.feet", 0, "+ Yürüyüşe iki adım işareti", false)) {
                SoDone(EdPlayerFeet(true) > 0, "Adımlar işaretlendi; yeri Animatör'de kareden değişir.");
                return;
            }
        }
        AnTxt(&L, "so.newfloor", 0, "Yeni zemin adı", so.new_floor, sizeof(so.new_floor));
        if (AnBtn(&L, "so.addfloor", 0, "+ Zemin (seçili sesle)", false)) {
            const char* sound = *selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_SOUND
                                    ? NULL
                                    : (n ? refs[1] : "");
            char ref[72];
            if (!sound) snprintf(ref, sizeof(ref), "@%s", ed.project.entries[*selected].id), sound = ref;
            if (!so.new_floor[0]) strcpy_s(so.new_floor, sizeof(so.new_floor), fc > 1 ? "zemin" : "default");
            bool ok = sound[0] && EdSetFootstep(so.new_floor, sound);
            if (!sound[0]) EdFail("Önce bir ses içeri al.");
            SoDone(ok, "Zemin eklendi.");
            if (ok) so.new_floor[0] = 0;
            return;
        }
    }
    // Karistirici.
    AnHead(&L, "KARIŞTIRICI (varsayılan düzey)");
    for (int b = 0; b < 4; ++b) {
        int v = EdSoundBusDefault(b), before = v;
        if (AnNum(&L, "so.bus", b, ed_sound_bus_names[b], &v, 0, 100, 5) && v != before) {
            bool ok = EdSoundSetBusDefault(b, v);
            if (ok && mag_started) (void)Volume(b, v); // onizlemede hemen
            SoDone(ok, "Ses düzeyi yazıldı.");
        }
    }
    so.form_content = L.y - area.y;
}
static void SoScreen(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    f32 h = ShDp(30), x = r.x;
    ShRect add = {x, r.y, ShDp(230), h};
    ShFieldSeen(ShId("so.import", 0), add);
    if (ShButton(ShId("so.import", 0), add, "+ Ses içeri al (WAV / OGG)", SH_BUTTON_PRIMARY)) so.want_import = true;
    x += add.w + ShDp(6);
    ShRect stop = {x, r.y, ShDp(110), h};
    ShFieldSeen(ShId("so.stopall", 0), stop);
    if (LoRowButton(ShId("so.stopall", 0), stop, "■ Durdur", false)) SoPlay(-1);
    x += stop.w + ShDp(10);
    ShPvLine((ShRect){x, r.y, r.x + r.w - x, h}, 12, so.status[0] ? 0xE5C07B : t->dim,
             so.status[0] ? so.status : "Dosyaları buraya bırakabilirsin · ▶ dinle · sağda oda sesi ve karıştırıcı");
    f32 top = r.y + h + ShDp(8), lw = fmaxf(ShDp(260), r.w * 0.44f);
    lw = ShInnerSplit(7, (ShRect){r.x, top, r.w, r.y + r.h - top}, lw, ShDp(8), false); // kenardan surukle
    SoLibrary((ShRect){r.x, top, lw, r.y + r.h - top}, selected);
    SoForm((ShRect){r.x + lw + ShDp(8), top, r.w - lw - ShDp(8), r.y + r.h - top}, selected);
}
// Birakilan ses dosyalari (kabuk ShDropFile).
static bool SoDropFile(const wchar_t* path) {
    char base[64], name[64];
    const wchar_t* ext = wcsrchr(path, L'.');
    if (!ext || (_wcsicmp(ext, L".wav") && _wcsicmp(ext, L".ogg"))) return false;
    EdImageName(path, base, sizeof(base)); // ayni adlandirma: Turkce harf ve bosluk temiz
    for (int k = 1; k < 1000; ++k) { // kullanilmayan sound.<ad>
        char ref[96];
        if (k == 1) snprintf(name, sizeof(name), "%.40s", base);
        else snprintf(name, sizeof(name), "%.36s_%d", base, k);
        snprintf(ref, sizeof(ref), "@sound.%s", name);
        if (EdFindAsset(ref) < 0) break;
    }
    int a = EdImportSound(path, name);
    SoDone(a >= 0, "Ses içeri alındı.");
    return a >= 0;
}
