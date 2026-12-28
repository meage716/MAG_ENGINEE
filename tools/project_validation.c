#include "narrative_validation.c"
#include "content_graph.c"
#include "narrative_analysis.c"
// Yalniz gelistirme aracinda/testlerde derlenir; oyuna raporlama yuklenmez.
typedef struct {
    int errors, warnings, links;
    uint64_t uses[MAG_CONTENT_LIMIT][MAG_CONTENT_LIMIT / 64]; // sahip -> hedef, hedef basina bir bit (2 MB; bool iken 16 MB)
    MagImage images[MAG_CONTENT_LIMIT]; // Yalniz boyutlar, piksel sahipligi yok.
} MagProjectReport;
static bool MagReportUses(const MagProjectReport* report, int owner, int target) {
    return owner >= 0 && target >= 0 && owner < MAG_CONTENT_LIMIT && target < MAG_CONTENT_LIMIT &&
           (report->uses[owner][target / 64] >> (target % 64) & 1) != 0;
}
static void MagReportUse(MagProjectReport* report, int owner, int target) {
    if (owner >= 0 && target >= 0 && owner < MAG_CONTENT_LIMIT && target < MAG_CONTENT_LIMIT)
        report->uses[owner][target / 64] |= UINT64_C(1) << (target % 64);
}
// Oyunda dovus var mi: yaratik sablonu, yetenek ya da vurus dizisi. Yoksa saldiri/hasar/olum klibi istenmez.
static bool MagProjectFights(const MagAnimSet* set) {
    for (int i = 0; i < mag_project.count; ++i)
        if (mag_project.entries[i].type == MAG_CONTENT_TEMPLATE || mag_project.entries[i].type == MAG_CONTENT_ACTION) return true;
    return mag_project.ability_count > 0 || set->combo_count > 0;
}
static void MagReportIssue(MagProjectReport* report, FILE* output, int index, bool warning, const char* message) {
    if (warning)
        ++report->warnings;
    else
        ++report->errors;
    fprintf(output, "%s [%s] %s\n", warning ? "WARNING" : "ERROR", index < 0 ? "project" : mag_project.entries[index].id,
            message);
}
static int MagReportLink(MagProjectReport* report, FILE* output, int owner, const char* reference, MagContentType expected) {
    int target = -1;
    if (reference[0] == '@')
        target = MagFindContent(reference + 1);
    else {
        for (int i = 0; i < mag_project.count; ++i)
            if (!_stricmp(reference, mag_project.entries[i].file)) {
                target = i;
                break;
            }
        MagReportIssue(report, output, owner, true, "physical file reference - prefer @id for rename safety");
    }
    if (target < 0 || mag_project.entries[target].type != expected) {
        char message[320];
        sprintf_s(message, sizeof(message), "%s -> %s (%s expected)", target < 0 ? "missing reference" : "wrong reference type",
                  reference, mag_content_types[expected]);
        MagReportIssue(report, output, owner, false, message);
        return -1;
    }
    if (owner < 0) return target; // project.mag'in kendi satiri (basarim kosulu)
    if (!MagReportUses(report, owner, target)) {
        MagReportUse(report, owner, target);
        ++report->links;
    }
    fprintf(output, "LINK %s -> %s\n", mag_project.entries[owner].id, mag_project.entries[target].id);
    return target;
}
// Palet numarasi (28.4): cizimin (drawing: gorsel ya da animasyon icerigi) palet resminde bu satir var mi.
// Bag ya da kosul adi projede var mi: GAME, STAT, ABILITY, ITEM. what: "screen element 'x'", "wear @image.x" ...
static bool MagReportCreature(const char* name) { // herhangi bir odada bu adda yaratik var mi (COMPANION.ad)
    static char text[MAG_ROOM_TEXT_BYTES];
    char row[80];
    const size_t n = (size_t)sprintf_s(row, sizeof(row), "spawn %.60s ", name);
    for (int i = 0; i < mag_project.count; ++i) {
        if (mag_project.entries[i].type != MAG_CONTENT_ROOM || !MagReadRoomText(mag_project.entries[i].file, text, sizeof(text)))
            continue;
        for (const char* p = text; p; p = strchr(p, '\n'), p = p ? p + 1 : NULL)
            if (!strncmp(p, row, n)) return true;
    }
    return false;
}
static void MagReportBind(MagProjectReport* report, FILE* output, int owner, const char* what, const char* bind) {
    char message[256], part[72];
    if (!strncmp(bind, "GAME.", 5) && MagGameValueId(bind + 5) < 0) {
        sprintf_s(message, sizeof(message), "%.100s: GAME.%.60s is not a project.mag flag or value", what, bind + 5);
        MagReportIssue(report, output, owner, false, message);
    }
    const bool stat = !strncmp(bind, "STAT.", 5), ability = !strncmp(bind, "ABILITY.", 8);
    strcpy_s(part, sizeof(part), stat ? bind + 5 : ability ? bind + 8 : "");
    if (strchr(part, '.')) *strchr(part, '.') = 0;
    if ((stat && MagStatByName(part) < 0) || (ability && MagAbilityByName(part) < 0)) { // Eksikler 6
        sprintf_s(message, sizeof(message), "%.100s: %.70s is not a project.mag stat or ability", what, bind);
        MagReportIssue(report, output, owner, false, message);
    }
    if (!strncmp(bind, "ITEM.", 5)) {
        char item[80];
        sprintf_s(item, sizeof(item), "@%.70s", bind + 5);
        MagReportLink(report, output, owner, item, MAG_CONTENT_ITEM);
    }
    if (!strncmp(bind, "REGION.", 7)) { // Eksikler 16
        strcpy_s(part, sizeof(part), bind + 7);
        if (strchr(part, '.')) *strchr(part, '.') = 0;
        if (MagRegionByName(part) < 0) {
            sprintf_s(message, sizeof(message), "%.100s: %.70s is not a project.mag region", what, bind);
            MagReportIssue(report, output, owner, false, message);
        }
    }
    if (!strncmp(bind, "AWARD.", 6) && MagAwardByName(bind + 6) < 0) { // Eksikler 19
        sprintf_s(message, sizeof(message), "%.100s: %.70s is not a project.mag award", what, bind);
        MagReportIssue(report, output, owner, false, message);
    }
    if (!strncmp(bind, "COMPANION.", 10) && !MagReportCreature(bind + 10)) { // Eksikler 19
        sprintf_s(message, sizeof(message), "%.100s: %.70s is not a creature of any room", what, bind);
        MagReportIssue(report, output, owner, false, message);
    }
    const bool room = !strncmp(bind, "ROOM.", 5) || !strncmp(bind, "VISITED.", 8), quest = !strncmp(bind, "QUEST.", 6);
    if (room || quest) { // Eksikler 13
        char ref[80] = "@";
        if (quest)
            (void)MagScreenQuestPart(bind + 6, ref + 1, sizeof(ref) - 1);
        else
            sprintf_s(ref, sizeof(ref), "@%.70s", strchr(bind, '.') + 1);
        MagReportLink(report, output, owner, ref, room ? MAG_CONTENT_ROOM : MAG_CONTENT_QUEST);
    }
}
static void MagReportCond(MagProjectReport* report, FILE* output, int owner, const char* what,
                          const char* cond) { // screens.c kosulu
    char bind[72];
    for (const char* p = cond; *p;) {
        while (*p == '!' || *p == '&') ++p;
        const size_t n = strcspn(p, "=!<>&");
        if (n) strncpy_s(bind, sizeof(bind), p, n < 71 ? n : 71), MagReportBind(report, output, owner, what, bind);
        p += n;
        p += strcspn(p, "&"); // islem ve sayi
    }
}
static void MagReportPalette(MagProjectReport* report, FILE* output, int owner, const char* what, int drawing, int palette) {
    if (palette <= 0 || drawing < 0) return;
    if (mag_project.entries[drawing].type == MAG_CONTENT_ANIMATION) {
        static MagAnimSet set;
        static char text[MAG_ANIM_TEXT_BYTES];
        char sheet[256];
        if (!MagReadDataText(mag_project.entries[drawing].file, text, sizeof(text)) || !MagParseAnim(text, &set, sheet))
            return; // kendi hatasi var
        drawing = sheet[0] == '@' ? MagFindContent(sheet + 1) : -1;
        if (drawing < 0) return;
    }
    const char* id = mag_project.entries[drawing].id;
    int target = -1;
    for (int k = 0; k < mag_project.palette_count; ++k)
        if (!strcmp(mag_project.palettes[k].image + 1, id)) target = MagFindContent(mag_project.palettes[k].palette + 1);
    char message[240];
    if (target < 0)
        sprintf_s(message, sizeof(message),
                  "%.40s: palette %d, but @%s has no palette picture (project.mag: palette @%s @image.x)", what, palette, id, id);
    else if (report->images[target].height && palette >= report->images[target].height)
        sprintf_s(message, sizeof(message), "%.40s: palette %d, but @%s has only %d", what, palette,
                  mag_project.entries[target].id, report->images[target].height - 1);
    else
        return;
    MagReportIssue(report, output, owner, true, message);
}
static void MagReportTemplatePalette(MagProjectReport* report, FILE* output, int owner, const char* what, const MagTemplate* t) {
    if (!t->set[PALETTE]) return;
    const int property = t->set[ANIMATION] ? ANIMATION : SPRITE;
    const char* file = t->set[property] ? MagContentFileAt(property == ANIMATION ? MAG_CONTENT_ANIMATION : MAG_CONTENT_IMAGE,
                                                           (int)t->value[property])
                                        : NULL;
    for (int i = 0; file && i < mag_project.count; ++i)
        if (!strcmp(mag_project.entries[i].file, file)) {
            MagReportPalette(report, output, owner, what, i, (int)t->value[PALETTE]);
            return;
        }
}
// Saldirilar ve evreler (Eksikler 16): cagirdigi sablon, muzik ve klipler dusmanin animasyonunda var mi.
static void MagReportMoves(MagProjectReport* report, FILE* output, int owner, const MagTemplate* t) {
    static MagAnimSet set;
    static char text[MAG_ANIM_TEXT_BYTES];
    char sheet[256], message[240];
    const char* file = t->set[ANIMATION] ? MagContentFileAt(MAG_CONTENT_ANIMATION, (int)t->value[ANIMATION]) : NULL;
    const bool drawn = file && MagReadDataText(file, text, sizeof(text)) && MagParseAnim(text, &set, sheet);
    for (int k = 0; k < t->moves.count + (t->moves.cut_count ? t->moves.cut_count + 1 : 0); ++k) {
        const bool phase = k >= t->moves.count;
        const MagMove* m = phase ? NULL : &t->moves.move[k];
        const MagPhaseDef* p = phase ? &t->moves.phase[k - t->moves.count] : NULL;
        if (m && m->summon[0]) MagReportLink(report, output, owner, m->summon, MAG_CONTENT_TEMPLATE);
        if (p && p->music[0] == '@') MagReportLink(report, output, owner, p->music, MAG_CONTENT_SOUND);
        const char* clip = m ? m->clip : p->clip;
        if (!clip[0] || !drawn || MagAnimClipByName(&set, clip) >= 0) continue;
        if (m)
            sprintf_s(message, sizeof(message), "move %.40s: the animation has no clip %.40s (the attack clip is used)", m->name,
                      clip);
        else
            sprintf_s(message, sizeof(message), "phase %d: the animation has no clip %.40s (it stands still)",
                      k - t->moves.count + 1, clip);
        MagReportIssue(report, output, owner, true, message);
    }
}
// Odada adi gecen nesne, alan ya da yaratik var mi (ara sahnenin yurutecegi). Oda okunamazsa var sayilir.
static bool MagReportRoomHas(const char* room, const char* name) {
    static char text[MAG_ROOM_TEXT_BYTES];
    const int asset = room[0] == '@' ? MagFindContent(room + 1) : -1;
    if (asset < 0 || !MagReadRoomText(mag_project.entries[asset].file, text, sizeof(text))) return true;
    for (const char* p = text; *p;) {
        char word[24] = "", own[40] = "";
        if (sscanf_s(p, "%23s %39s", word, (unsigned)sizeof(word), own, (unsigned)sizeof(own)) == 2 && !strcmp(own, name) &&
            (!strcmp(word, "prop") || !strcmp(word, "spawn") || !strcmp(word, "area")))
            return true;
        p = strchr(p, '\n');
        if (!p) break;
        ++p;
    }
    return false;
}
// Alt yazinin konusani, dosyasindan (duygu adlari onun portrelerinden gelir). Ayni kisi art arda okunmaz.
static const MnCharacter* MagReportSpeaker(const char* ref) { // NULL: bastan (dosya degismis olabilir)
    static MnCharacter who;
    static char last[80], text[32768];
    static bool ok;
    if (!ref) return last[0] = 0, NULL;
    if (!strcmp(last, ref)) return ok ? &who : NULL;
    strncpy_s(last, sizeof(last), ref, _TRUNCATE);
    const char* file = ref[0] == '@' ? MagContentPath(ref, MAG_CONTENT_CHARACTER) : NULL;
    char keep[256];
    strcpy_s(keep, sizeof(keep), mag_narrative_error);
    ok = file && MagReadDataText(file, text, sizeof(text)) && MnParseCharacter(text, &who);
    strcpy_s(mag_narrative_error, sizeof(mag_narrative_error), keep);
    return ok ? &who : NULL;
}
// Ara sahne: dosyanin kendisi, katman ve isaretlerin icerikleri, bayrak ve degerler, odadaki nesneler (Eksikler 8). Tanimsiz olay
// content_graph.c'de.
static void MagReportCinema(MagProjectReport* report, FILE* output, int i, const char* text) {
    static MagCinemaDef d;
    char message[220], room[80] = "";
    (void)MagReportSpeaker(NULL);
    memset(&d, 0, sizeof(d));
    d.asset = i;
    strcpy_s(d.id, sizeof(d.id), mag_project.entries[i].id);
    if (!MagCinemaParse(text, &d)) {
        MagReportIssue(report, output, i, false, d.error);
        return;
    }
    const char* note = strstr(text, "#@room "); // editorun yazdigi: sahnenin odasi
    if (note) (void)sscanf_s(note + 7, "%79s", room, (unsigned)sizeof(room));
    if (room[0]) MagReportLink(report, output, i, room, MAG_CONTENT_ROOM);
    for (int k = 0; k < d.layer_count; ++k) {
        const MagCineLayer* l = &d.layers[k];
        if (l->ref[0])
            MagReportLink(report, output, i, l->ref, l->kind == MAG_CL_ANIM ? MAG_CONTENT_ANIMATION : MAG_CONTENT_IMAGE);
        if (l->font[0] && strcmp(l->font, "pixel")) MagReportLink(report, output, i, l->font, MAG_CONTENT_FONT);
    }
    static const int types[MAG_CC_KINDS] = {
        [MAG_CC_SOUND] = MAG_CONTENT_SOUND,   [MAG_CC_MUSIC] = MAG_CONTENT_SOUND,   [MAG_CC_AMBIENCE] = MAG_CONTENT_SOUND,
        [MAG_CC_SAY] = MAG_CONTENT_CHARACTER, [MAG_CC_TALK] = MAG_CONTENT_DIALOGUE, [MAG_CC_GIVE] = MAG_CONTENT_ITEM,
        [MAG_CC_TAKE] = MAG_CONTENT_ITEM,     [MAG_CC_QUEST] = MAG_CONTENT_QUEST,   [MAG_CC_EFFECT] = MAG_CONTENT_ANIMATION,
        [MAG_CC_ROOM] = MAG_CONTENT_ROOM};
    bool moved = false; // cue room sonrasi baska odadayiz: nesneler bilinmez
    for (int k = 0; k < d.cue_count; ++k) {
        const MagCineCue* c = &d.cues[k];
        if (c->ref[0] == '@') MagReportLink(report, output, i, c->ref, types[c->kind]);
        const int value = c->kind == MAG_CC_FLAG || c->kind == MAG_CC_VALUE ? MagGameValueId(c->ref) : 0;
        if (value < 0 || (c->kind == MAG_CC_FLAG && value >= MAG_GAME_VALUE_LIMIT) ||
            (c->kind == MAG_CC_VALUE && value < MAG_GAME_VALUE_LIMIT)) {
            sprintf_s(message, sizeof(message), "cinema line %d: %.60s is not a project.mag %s", c->line, c->ref,
                      c->kind == MAG_CC_FLAG ? "flag" : "value");
            MagReportIssue(report, output, i, false, message);
        }
        const bool actor = c->kind == MAG_CC_MOVE || c->kind == MAG_CC_FACE || c->kind == MAG_CC_ANIM || c->kind == MAG_CC_SHOW ||
                           c->kind == MAG_CC_HIDE;
        if (actor && !moved && room[0] && strcmp(c->ref, "player") && !MagReportRoomHas(room, c->ref)) {
            sprintf_s(message, sizeof(message), "cinema line %d: %.32s is not in %.60s", c->line, c->ref, room);
            MagReportIssue(report, output, i, false, message);
        }
        moved |= c->kind == MAG_CC_ROOM;
        static MnLayout check;
        if (c->kind == MAG_CC_SAY && !MnLayoutText(MagExpand(c->text), MagReportSpeaker(c->ref), 0, 0, &check)) {
            sprintf_s(message, sizeof(message), "cinema line %d: %.120s", c->line, check.error);
            MagReportIssue(report, output, i, false, message);
        }
    }
    for (int k = 0; k < d.key_count && room[0]; ++k)
        if (d.keys[k].on[0] && strcmp(d.keys[k].on, "player") && !MagReportRoomHas(room, d.keys[k].on)) {
            sprintf_s(message, sizeof(message), "cinema camera at %d ms: %.32s is not in %.60s", d.keys[k].t, d.keys[k].on, room);
            MagReportIssue(report, output, i, true, message);
        }
    static const int ends[MAG_CEND_KINDS] = {[MAG_CEND_ROOM] = MAG_CONTENT_ROOM,
                                             [MAG_CEND_SCREEN] = MAG_CONTENT_UI,
                                             [MAG_CEND_CINEMA] = MAG_CONTENT_CINEMA,
                                             [MAG_CEND_TALK] = MAG_CONTENT_DIALOGUE};
    if (d.end_ref[0] == '@') MagReportLink(report, output, i, d.end_ref, ends[d.end]);
}
static bool MagCheckProject(MagProjectReport* report, FILE* output) {
    memset(report, 0, sizeof(*report));
    fprintf(output, "MAG PROJECT CHECK / schema 1\nAssets: %d\n", mag_project.count);
    int text_count = 1, animation_count = 0, image_count = 0;
    for (int k = 0; k < mag_project.award_count; ++k) { // basarimlarin kosullari (Eksikler 19)
        const MagAwardDef* d = &mag_project.awards[k];
        char what[80];
        sprintf_s(what, sizeof(what), "project.mag:%d award %s", d->line, d->name);
        MagReportCond(report, output, -1, what, d->cond);
    }
    // Resimleri tek tek ac ve birak: kontrol araci oyun onbellegini doldurmaz.
    for (int i = 0; i < mag_project.count; ++i) {
        MagContent* asset = &mag_project.entries[i];
        fprintf(output, "ASSET %s %s -> %s\n", mag_content_types[asset->type], asset->id, asset->file);
        if (asset->type == MAG_CONTENT_IMAGE) {
            ++image_count;
            MagImage decoded = {0};
            if (!MagDecodePNG(asset->file, &decoded))
                MagReportIssue(report, output, i, false, "missing or invalid PNG (maximum 8192 x 8192)");
            else {
                report->images[i].width = decoded.width;
                report->images[i].height = decoded.height;
                free(decoded.pixels);
            }
        } else if (asset->type == MAG_CONTENT_SOUND) {
            MagSoundAsset decoded = {0};
            if (!MagReadWave(asset->file, &decoded)) MagReportIssue(report, output, i, false, MagAudioError());
            free(decoded.pcm);
            free(decoded.ogg);
        } else
            ++text_count;
        if (asset->type == MAG_CONTENT_ANIMATION) ++animation_count;
        // Uretilen sabit (item.key -> ITEM_KEY) motor sabitiyle cakismamali: betikte motorunki gecer, C'de derleme hatasi.
        if (asset->type != MAG_CONTENT_SETTINGS && !(asset->type >= MAG_CONTENT_SCRIPT && asset->type <= MAG_CONTENT_SCENARIO)) {
            char constant[72];
            MagConstantName(asset->id, constant, sizeof(constant));
            for (size_t k = 0; k < sizeof(mag_script_constants) / sizeof(mag_script_constants[0]); ++k)
                if (!strcmp(constant, mag_script_constants[k].name)) {
                    char message[160];
                    sprintf_s(message, sizeof(message), "constant %s is an engine name - rename the content id", constant);
                    MagReportIssue(report, output, i, false, message);
                }
        }
    }
    for (int i = 0; i < mag_project.count; ++i) {
        MagContent* asset = &mag_project.entries[i];
        if (asset->type == MAG_CONTENT_IMAGE)
            for (int k = 0; k < mag_project.palette_count; ++k) { // paletler (28.4)
                if (strcmp(mag_project.palettes[k].image + 1, asset->id)) continue;
                int target = MagReportLink(report, output, i, mag_project.palettes[k].palette, MAG_CONTENT_IMAGE);
                if (target >= 0 && report->images[target].width &&
                    (report->images[target].width > MAG_PALETTE_COLORS || report->images[target].height < 2 ||
                     report->images[target].height > 256))
                    MagReportIssue(
                        report, output, i, true,
                        "palette picture: up to 256 columns (colours), first row the image's colours, each row below a palette");
            }
        if (asset->type == MAG_CONTENT_IMAGE)
            for (int k = 0; k < mag_project.relief_count; ++k) { // kabarti (Eksikler 19)
                if (strcmp(mag_project.reliefs[k].image + 1, asset->id)) continue;
                int target = MagReportLink(report, output, i, mag_project.reliefs[k].palette, MAG_CONTENT_IMAGE);
                if (target >= 0 && report->images[target].width && report->images[i].width &&
                    (report->images[target].width != report->images[i].width ||
                     report->images[target].height != report->images[i].height))
                    MagReportIssue(report, output, i, true, "relief picture must have the same size as the image");
            }
        if (asset->type == MAG_CONTENT_IMAGE || asset->type == MAG_CONTENT_SOUND) continue;
        if (asset->type ==
            MAG_CONTENT_FONT) { // Asama 21.1: tanim ve dosya yuklenir; resimden font gorsele baglanir; lisans yazilmamissa uyari
            char ref[80];
            sprintf_s(ref, sizeof(ref), "@%s", asset->id);
            int f = MagFontFind(ref);
            if (f < 0) {
                MagReportIssue(report, output, i, false, MagFontError());
                continue;
            }
            if (mag_fonts[f].image_ref[0]) MagReportLink(report, output, i, mag_fonts[f].image_ref, MAG_CONTENT_IMAGE);
            if (mag_fonts[f].fallback_ref[0] && strcmp(mag_fonts[f].fallback_ref, "pixel"))
                MagReportLink(report, output, i, mag_fonts[f].fallback_ref, MAG_CONTENT_FONT);
            if (!mag_fonts[f].license[0])
                MagReportIssue(report, output, i, true,
                               "font license not recorded (license line in the font file); needed when the game is packaged");
            continue;
        }
        static char text[ML_SOURCE_BYTES]; // betik ve oda 1 MiB olabilir (eskiden 32 KB: buyuk betik "oversized" sayiliyordu)
        size_t capacity = asset->type == MAG_CONTENT_ITEM       ? 4096
                          : asset->type == MAG_CONTENT_SETTINGS ? MAG_SETTINGS_BYTES
                                                                : sizeof(text);
        if (!MagReadDataText(asset->file, text, capacity)) {
            MagReportIssue(report, output, i, false, "missing, oversized or invalid text file");
            continue;
        }
        if (asset->type == MAG_CONTENT_ROOM) {
            char base[128];
            if (MagRoomMirrorOf(text, base, sizeof(base), NULL)) { // oteki yuz: temel oda ve acilmis hali
                char ref[136];
                sprintf_s(ref, sizeof(ref), "@%s", base);
                MagReportLink(report, output, i, ref, MAG_CONTENT_ROOM);
                (void)MagRoomUnfold(text, sizeof(text));
            }
            static MagLayout layout;
            static char rows[ML_SOURCE_BYTES];
            strcpy_s(rows, sizeof(rows), text);
            if (!MagParseLayout(text, &layout)) {
                MagReportIssue(report, output, i, false, MagLayoutError());
                continue;
            }
            if (layout.x + 30 > layout.width || layout.y + 40 > layout.height)
                MagReportIssue(report, output, i, false, "default 30x40 player spawn outside room");
            for (int p = 0; p < layout.count; ++p) {
                MagLayoutProp* prop = &layout.props[p];
                if (Overlap((f32)layout.x, (f32)layout.y + 32, 30, 8, (f32)prop->x, (f32)prop->y, (f32)prop->w, (f32)prop->d))
                    MagReportIssue(report, output, i, false, "default player spawn blocked by prop");
                if (prop->sprite[0]) MagReportLink(report, output, i, prop->sprite, MAG_CONTENT_IMAGE);
            }
            // v2 kayitlari: kapi hedefi, sablon, mini oyun ve muzik baglantilari. Olay adlari calisirken dogrulanir.
            char* cursor = rows;
            static struct {
                char name[32], anim[72];
                int palette;
            } painted[MAG_LAYOUT_LIMIT]; // paletli nesneler: 'set ad palette N' ve 'anim ad @anim.x' herhangi bir sirada
            int painted_count = 0;
            while (*cursor) {
                char* row = cursor;
                while (*cursor && *cursor != '\n') ++cursor;
                if (*cursor) *cursor++ = 0;
                char* hash = strchr(row, '#');
                if (hash) *hash = 0;
                char* w[16];
                int n = 0;
                char* context = NULL;
                for (char* word = strtok_s(row, " \t\r", &context); word && n < 16; word = strtok_s(NULL, " \t\r", &context))
                    w[n++] = word;
                if ((n == 4 && !strcmp(w[0], "set") && !strcmp(w[2], "palette")) || (n >= 3 && !strcmp(w[0], "anim"))) {
                    int at = 0;
                    while (at < painted_count && strcmp(painted[at].name, w[1])) ++at;
                    if (at < MAG_LAYOUT_LIMIT && strlen(w[1]) < 32 && strlen(w[2]) < 72) {
                        if (at == painted_count)
                            memset(&painted[painted_count++], 0, sizeof(painted[0])), strcpy_s(painted[at].name, 32, w[1]);
                        if (w[0][0] == 's')
                            painted[at].palette = atoi(w[3]);
                        else
                            strcpy_s(painted[at].anim, 72, w[2]);
                    }
                }
                if (n >= 4 && !strcmp(w[0], "door")) {
                    MagReportLink(report, output, i, w[3], MAG_CONTENT_ROOM);
                    for (int k = 4; k + 1 < n; k += 2) {
                        char what[96];
                        sprintf_s(what, sizeof(what), "door %.40s", w[3]);
                        if (!strcmp(w[k], "lock")) MagReportLink(report, output, i, w[k + 1], MAG_CONTENT_ITEM);
                        if (!strcmp(w[k], "image")) MagReportLink(report, output, i, w[k + 1], MAG_CONTENT_IMAGE);
                        if (!strcmp(w[k], "when")) MagReportCond(report, output, i, what, w[k + 1]); // Eksikler 16
                    }
                }
                if (n >= 3 && !strcmp(w[0], "when")) { // kosullu nesne
                    char what[96];
                    sprintf_s(what, sizeof(what), "when %.40s", w[1]);
                    MagReportCond(report, output, i, what, w[2]);
                }
                if (n == 2 && !strcmp(w[0], "region") && MagRegionByName(w[1]) < 0) {
                    char message[160];
                    sprintf_s(message, sizeof(message), "region %.40s is not in project.mag", w[1]);
                    MagReportIssue(report, output, i, false, message);
                }
                for (int k = 2; k + 1 < n && !strcmp(w[0], "arena"); k += 2)
                    if (!strcmp(w[k], "music")) MagReportLink(report, output, i, w[k + 1], MAG_CONTENT_SOUND);
                for (int k = 2; k + 1 < n && !strcmp(w[0], "mirror"); ++k)
                    if (!strcmp(w[k], "as")) MagReportLink(report, output, i, w[k + 1], MAG_CONTENT_ANIMATION);
                if (n >= 5 && !strcmp(w[0], "spawn")) {
                    MagReportLink(report, output, i, w[4], MAG_CONTENT_TEMPLATE);
                    // Nesneye ozel farklar (21.5): sablon gecerliyse farklar da cozulmeli (alan adi ve degeri).
                    int ordinal = MagContentOrdinal(w[4], MAG_CONTENT_TEMPLATE);
                    MagTemplate t;
                    if (ordinal >= 0 && n > 5 && MagSpawnResolve(ordinal, NULL, 0, &t) &&
                        !MagSpawnResolve(ordinal, w + 5, n - 5, &t)) {
                        char message[200];
                        sprintf_s(message, sizeof(message), "spawn %.40s: %s", w[1], MagEventError());
                        MagReportIssue(report, output, i, false, message);
                    } else if (ordinal >= 0 && n > 5)
                        MagReportTemplatePalette(report, output, i, w[1], &t);
                }
                if (n >= 3 && !strcmp(w[0], "mini")) MagReportLink(report, output, i, w[2], MAG_CONTENT_MINI);
                if (n >= 2 && (!strcmp(w[0], "music") || !strcmp(w[0], "ambience")) && strcmp(w[1], "none"))
                    MagReportLink(report, output, i, w[1], MAG_CONTENT_SOUND); // 25.7e ortam sesi
                if (!strcmp(w[0], "echo")) {
                    int kind, amount;
                    if (!MagEchoRecord(w, n, &kind, &amount))
                        MagReportIssue(report, output, i, false,
                                       "echo none | room|stone|hall|corridor|bath|cave|pipe|forest [1..100]");
                }
                if (n >= 2 && (!strcmp(w[0], "emitter") || !strcmp(w[0], "music_layer")))
                    MagReportLink(report, output, i, w[1], MAG_CONTENT_SOUND); // 25.7f konumlu ses
                for (int k = 3; k + 1 < n && !strcmp(w[0], "break"); ++k) // kirilabilir nesne (Eksikler 4)
                    if (!strcmp(w[k], "sound") || !strcmp(w[k], "broken") || (!strcmp(w[k], "effect") && w[k + 1][0] == '@'))
                        MagReportLink(report, output, i, w[k + 1],
                                      w[k][0] == 's'   ? MAG_CONTENT_SOUND
                                      : w[k][0] == 'b' ? MAG_CONTENT_IMAGE
                                                       : MAG_CONTENT_ANIMATION);
                if (n == 2 && !strcmp(w[0], "hud") && strcmp(w[1], "none"))
                    MagReportLink(report, output, i, w[1], MAG_CONTENT_UI); // 25.9
                if (n >= 3 && !strcmp(w[0], "look") && !strcmp(w[1], "grade"))
                    MagReportLink(report, output, i, w[2], MAG_CONTENT_IMAGE); // 22.4a LUT
                if (n >= 3 && (!strcmp(w[0], "talk") || !strcmp(w[0], "bark")))
                    MagReportLink(report, output, i, w[2], MAG_CONTENT_DIALOGUE);
                if (n >= 2 && !strcmp(w[0], "mark")) { // haritadaki isaret (Eksikler 9)
                    MagReportLink(report, output, i, w[1], MAG_CONTENT_IMAGE);
                    const char* flag = n == 5 ? w[4] + (w[4][0] == '!') : "";
                    if (n < 4 || n > 5 || (flag[0] && MagGameValueId(flag) < 0))
                        MagReportIssue(report, output, i, false,
                                       "mark @image.x X% Y% [flag|!flag] (map position 0..100 inside the room)");
                }
                if (n >= 3 && !strcmp(w[0], "anim"))
                    MagReportLink(report, output, i, w[2], MAG_CONTENT_ANIMATION); // nesne animasyonu
                if (n >= 2 && !strcmp(w[0], "cinema"))
                    MagReportLink(report, output, i, w[1], MAG_CONTENT_CINEMA); // odaya girince ara sahne
                if ((n == 2 || n == 3) && !strcmp(w[0], "tiles")) { // 25.3a: tilemap dosyasi ve tileset'i
                    char* map = malloc(MAG_TILE_TEXT);
                    static MagTileMap check;
                    char error[200] = "";
                    if (!map || !MagReadDataTextDisk(w[1], map, MAG_TILE_TEXT))
                        MagReportIssue(report, output, i, false, "tiles: cannot read tilemap file");
                    else {
                        char* set = strstr(map, "tileset ");
                        char ref[96] = "";
                        if (set) sscanf_s(set + 8, "%95s", ref, (unsigned)sizeof(ref));
                        if (ref[0]) MagReportLink(report, output, i, ref, MAG_CONTENT_TILESET);
                        if (!MagTilemapParse(map, w[1], &check, error, sizeof(error)))
                            MagReportIssue(report, output, i, false, error);
                        else
                            for (int k = 0; k < check.layer_count; ++k)
                                if (check.layers[k].when[0]) { // kosullu katman (Eksikler 16)
                                    char what[96];
                                    sprintf_s(what, sizeof(what), "tile layer %.40s", check.layers[k].name);
                                    MagReportCond(report, output, i, what, check.layers[k].when);
                                }
                        MagTilesFree(&check);
                    }
                    free(map);
                }
                if (n >= 3 && (!strcmp(w[0], "read") || !strcmp(w[0], "savepoint")))
                    MagReportLink(report, output, i, w[2], MAG_CONTENT_ITEM); // 21.6a: belge ve kayit bedeli
                // Zemin adlari project.mag footstep tablosunda olmali (adim sesi, Asama 19.3).
                for (int k = 0; k + 1 < n; ++k)
                    if ((k == 0 && !strcmp(w[0], "floor")) ||
                        (k >= 6 && !((k - 6) % 2) && !strcmp(w[0], "area") && !strcmp(w[k], "floor"))) {
                        const char* ground = w[k + 1];
                        bool known = false;
                        for (int f = 0; f < mag_project.footstep_count; ++f)
                            if (!strcmp(mag_project.footsteps[f].floor, ground)) known = true;
                        if (!known) {
                            char message[160];
                            sprintf_s(message, sizeof(message), "floor '%.40s' is not in the project.mag footstep table", ground);
                            MagReportIssue(report, output, i, mag_project.footstep_count == 0, message);
                        }
                    }
            }
            for (int k = 0; k < painted_count; ++k) {
                int drawing = painted[k].anim[0] == '@' ? MagFindContent(painted[k].anim + 1) : -1;
                for (int p = 0; p < layout.count && !painted[k].anim[0]; ++p)
                    if (!strcmp(layout.props[p].name, painted[k].name) && layout.props[p].sprite[0] == '@')
                        drawing = MagFindContent(layout.props[p].sprite + 1);
                MagReportPalette(report, output, i, painted[k].name, drawing, painted[k].palette);
            }
        } else if (asset->type == MAG_CONTENT_ITEM) {
            MagItemData data;
            if (!MagParseItem(text, asset->file, &data)) {
                MagReportIssue(report, output, i, false, MagItemError());
                continue;
            }
            if (data.icon[0]) MagReportLink(report, output, i, data.icon, MAG_CONTENT_IMAGE);
            for (int k = 0; k < data.extra.pages; ++k)
                if (data.extra.picture[k][0]) MagReportLink(report, output, i, data.extra.picture[k], MAG_CONTENT_IMAGE);
        } else if (asset->type == MAG_CONTENT_ANIMATION) {
            static MagAnimSet set;
            char image[256];
            if (!MagParseAnim(text, &set, image)) {
                MagReportIssue(report, output, i, false, MagAnimationError());
                continue;
            }
            int target = MagReportLink(report, output, i, image, MAG_CONTENT_IMAGE);
            if (target >= 0 && report->images[target].width) {
                if (!MagCheckAnimImage(&set, &report->images[target]))
                    MagReportIssue(report, output, i, false, MagAnimationError());
                else if (set.warning[0] && MagAnimMoves(&set)) { // yalniz bekleme/ozel klip: nesne ya da efekt
                    if (!MagProjectFights(&set) && !strncmp(set.warning, "ANIMAG missing:", 15)) { // savassiz oyun: yuruyus yeter
                        if (!set.clips[MAG_ANIM_WALK].defined) MagReportIssue(report, output, i, true, "ANIMAG missing: walk");
                    } else
                        MagReportIssue(report, output, i, true, set.warning);
                }
            }
            if (set.fx_sheet[0]) { // vurus efektleri: sayfa var mi, dikdortgenler icinde mi
                int fx = MagReportLink(report, output, i, set.fx_sheet, MAG_CONTENT_IMAGE);
                if (fx >= 0 && report->images[fx].width && !MagCheckAnimFx(&set, &report->images[fx]))
                    MagReportIssue(report, output, i, false, MagAnimationError());
            }
            for (int k = 0; k <= set.cue_count; ++k) { // kare sesleri ve efektleri, vurus izi (Eksikler 5)
                const MagAnimCue* cue = k < set.cue_count ? &set.cues[k] : &set.hit;
                if (cue->sound[0]) MagReportLink(report, output, i, cue->sound, MAG_CONTENT_SOUND);
                if (cue->effect[0]) MagReportLink(report, output, i, cue->effect, MAG_CONTENT_ANIMATION);
            }
            for (int k = 0; k < set.stretch_count; ++k) {
                MagReportLink(report, output, i, set.stretch[k].part, MAG_CONTENT_IMAGE);
                if (set.stretch[k].tip[0]) MagReportLink(report, output, i, set.stretch[k].tip, MAG_CONTENT_IMAGE);
            }
            for (int k = 0; k < set.wear_count; ++k) {
                MagReportLink(report, output, i, set.wear[k].picture, MAG_CONTENT_IMAGE);
                char what[96];
                sprintf_s(what, sizeof(what), "wear %s", set.wear[k].picture);
                MagReportCond(report, output, i, what, set.wear[k].when);
            }
        } else if (asset->type == MAG_CONTENT_RIG || asset->type == MAG_CONTENT_MOTION) { // 27.5e: iskelet kaldirildi
            MagReportIssue(report, output, i, true, "rig/motion content was removed (27.5e): delete this line from project.mag");
        } else if (asset->type == MAG_CONTENT_SETTINGS) {
            MagSettings settings;
            if (!MagParseSettings(text, asset->file, &settings)) {
                MagReportIssue(report, output, i, false, MagSettingsError());
                continue;
            }
            if (settings.parent[0]) MagReportLink(report, output, i, settings.parent, MAG_CONTENT_SETTINGS);
            if (settings.journal[0]) MagReportLink(report, output, i, settings.journal, MAG_CONTENT_DIALOGUE);
            MagSettings resolved = {0};
            const char* chain[8];
            if (!MagLoadSettings(asset->file, &resolved, chain, 0))
                MagReportIssue(report, output, i, false, MagSettingsError());
            else if (resolved.present & (1u << MAG_SET_PLAYER_PALETTE))
                MagReportPalette(report, output, i, "player_palette",
                                 resolved.player_anim[0] == '@' ? MagFindContent(resolved.player_anim + 1) : -1,
                                 (int)resolved.values[MAG_SET_PLAYER_PALETTE]);
            if (settings.ui.alt_when[0]) MagReportCond(report, output, i, "cursor_alt_when", settings.ui.alt_when);
            for (int b = 0; b < MAG_PAD_BUTTONS; ++b)
                if (settings.ui.pad[b][0] && MagPadWord(settings.ui.pad[b]) < 0 && MagAbilityByName(settings.ui.pad[b]) < 0) {
                    char message[160];
                    sprintf_s(message, sizeof(message), "pad_%s: '%s' is not an action, key or project ability", mag_pad_names[b],
                              settings.ui.pad[b]);
                    MagReportIssue(report, output, i, true, message);
                }
        } else if (asset->type == MAG_CONTENT_ACTION) {
            MagActionDef def;
            if (!MagParseAction(asset->file, &def))
                MagReportIssue(report, output, i, false, MagActionError());
            else {
                for (int j = 0; j < mag_project.count; ++j)
                    if (!strcmp(mag_project.entries[j].file, def.animation)) {
                        char ref[66];
                        sprintf_s(ref, sizeof(ref), "@%s", mag_project.entries[j].id);
                        MagReportLink(report, output, i, ref, MAG_CONTENT_ANIMATION);
                    }
                for (int c = 0; c < def.cues; ++c)
                    if (!def.cue[c].kind)
                        for (int j = 0; j < mag_project.count; ++j)
                            if (!strcmp(mag_project.entries[j].file, def.cue[c].sound)) {
                                char ref[66];
                                sprintf_s(ref, sizeof(ref), "@%s", mag_project.entries[j].id);
                                MagReportLink(report, output, i, ref, MAG_CONTENT_SOUND);
                            }
            }
        } else if (asset->type == MAG_CONTENT_TILESET) { // 25.3a: hucre olcusu, ozellikler ve gorsel
            static MagTileset set;
            char error[200] = "";
            if (!MagTilesetParse(text, asset->file, &set, error, sizeof(error)))
                MagReportIssue(report, output, i, false, error);
            else
                MagReportLink(report, output, i, set.image, MAG_CONTENT_IMAGE);
        } else if (asset->type == MAG_CONTENT_TEMPLATE) {
            MagTemplate t = {0};
            if (!MagParseTemplate(asset->file, &t, 0))
                MagReportIssue(report, output, i, false, MagEventError());
            else {
                MagReportTemplatePalette(report, output, i, asset->id, &t);
                MagReportMoves(report, output, i, &t);
            }
            char* base = strstr(text, "extends ");
            if (base) {
                char ref[80] = {0};
                sscanf_s(base + 8, "%79s", ref, (unsigned)sizeof(ref));
                if (ref[0]) MagReportLink(report, output, i, ref, MAG_CONTENT_TEMPLATE);
            }
            char* anim = strstr(text, "animation ");
            if (anim) {
                char ref[80] = {0};
                sscanf_s(anim + 10, "%79s", ref, (unsigned)sizeof(ref));
                if (ref[0] == '@') MagReportLink(report, output, i, ref, MAG_CONTENT_ANIMATION);
            }
        } else if (asset->type == MAG_CONTENT_MINI) {
            int index = 0;
            for (int k = 0; k < i; ++k)
                if (mag_project.entries[k].type == MAG_CONTENT_MINI) ++index;
            if (index >= MAG_MINI_LIMIT || !MagMiniData(index, asset->file))
                MagReportIssue(report, output, i, false, index >= MAG_MINI_LIMIT ? "maximum 64 mini games" : MagEventError());
        } else if (asset->type == MAG_CONTENT_UI) { // Asama 21.3: ekran dosyasi, baglanan gorsel/font/ekran/esya ve GAME adlari
            static MagScreenDef screen;
            static char copy[ML_SOURCE_BYTES];
            memset(&screen, 0, sizeof(screen));
            strcpy_s(screen.id, sizeof(screen.id), asset->id);
            strcpy_s(copy, sizeof(copy), text);
            if (!MagScreenParse(copy, &screen)) {
                MagReportIssue(report, output, i, false, screen.error);
                continue;
            }
            const char* ref = NULL;
            MagContentType type = MAG_CONTENT_IMAGE;
            for (int k = 0; MagScreenRefAt(&screen, k, &ref, &type); ++k) MagReportLink(report, output, i, ref, type);
            char bind[72];
            const MagScreenItem* it = NULL;
            for (int k = 0; MagScreenBindAt(&screen, k, bind, &it); ++k) { // bag, eylem, kosul: adlar projede var mi
                char what[96];
                sprintf_s(what, sizeof(what), "screen element '%s'", it->name);
                MagReportBind(report, output, i, what, bind);
            }
            if (screen.component) { // kullanan ekran acilmazdi: her sey ilk panelin icinde olmali
                char self[80], why[200], message[256];
                sprintf_s(self, sizeof(self), "@%s", asset->id);
                if (!MagScreenComponent(self, why)) {
                    sprintf_s(message, sizeof(message), "component: %s", why);
                    MagReportIssue(report, output, i, false, message);
                }
            }
            if (screen.lost[0]) {
                char message[160];
                sprintf_s(message, sizeof(message), "'%s' is changed here but the component no longer has that element",
                          screen.lost);
                MagReportIssue(report, output, i, true, message);
            }
            {
                MagScreenNavIssue nav[MAG_NAV_MAX];
                const int n = MagScreenNavCheck(&screen, nav, MAG_NAV_MAX);
                for (int k = 0; k < n; ++k) {
                    char message[160];
                    const char* name = nav[k].item >= 0 ? screen.item[nav[k].item].name : "";
                    if (nav[k].kind == MAG_NAV_OVERLAP || nav[k].kind == MAG_NAV_ARROWS)
                        continue; // UI ekraninda Gezinme gosterir
                    if (nav[k].kind == MAG_NAV_IDLE)
                        sprintf_s(message, sizeof(message), "button '%s' does nothing: give it an action", name);
                    else if (nav[k].kind == MAG_NAV_PAGE)
                        sprintf_s(message, sizeof(message), "no button opens page %d (action=page:%d or page:next)", nav[k].other,
                                  nav[k].other);
                    else
                        sprintf_s(message, sizeof(message),
                                  "the screen stops the game but nothing closes it (action=close or back true)");
                    MagReportIssue(report, output, i, true, message);
                }
            }
            for (int k = 0; k < screen.count; ++k) { // LANGUAGE secenekleri: dil dosyasi var mi
                it = &screen.item[k];
                char code[16], file[40], message[200];
                const int n = !strcmp(it->bind, "LANGUAGE") ? MagScreenPartOf(it->values, -1, NULL, 0) : 0;
                if (!strcmp(it->bind, "LANGUAGE") && !n)
                    MagReportIssue(report, output, i, false, "choice bind=LANGUAGE needs values=\"tr|en\" (language codes)");
                for (int c = 0; c < n; ++c) {
                    (void)MagScreenPartOf(it->values, c, code, sizeof(code));
                    sprintf_s(file, sizeof(file), "lang/%s.tsv", code);
                    wchar_t path[1024];
                    if (!strcmp(code, "tr") || !strcmp(code, "en") ||
                        (MagGraphDataPath(file, path, 1024) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES))
                        continue;
                    sprintf_s(message, sizeof(message), "screen element '%s': language %s has no data/lang/%s.tsv", it->name,
                              code, code);
                    MagReportIssue(report, output, i, true, message);
                }
            }
            // Tasma (21.4, uyari): metin kutusuna sigmiyor; kaynak dilde ve her lang/<kod>.tsv dilinde, tasarim cozunurlugunde.
            {
                char keep[16];
                strcpy_s(keep, sizeof(keep), mag_language);
                static char codes[17][16];
                int nc = 1;
                codes[0][0] = 0;
                wchar_t pattern[1024];
                if (MagGraphDataPath("lang", pattern, 1024) && !wcscat_s(pattern, 1024, L"\\*.tsv")) {
                    WIN32_FIND_DATAW f;
                    HANDLE h = FindFirstFileW(pattern, &f);
                    if (h != INVALID_HANDLE_VALUE) {
                        do {
                            char name[64];
                            if (!WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, name, sizeof(name), NULL, NULL)) continue;
                            char* dot = strrchr(name, '.');
                            if (!dot) continue;
                            *dot = 0;
                            if (MagLanguageCode(name) && nc < 17) strcpy_s(codes[nc++], 16, name);
                        } while (FindNextFileW(h, &f));
                        FindClose(h);
                    }
                }
                for (int c = 0; c < nc; ++c) {
                    strcpy_s(mag_language, sizeof(mag_language), codes[c]);
                    char names[32][32];
                    int widths[32], boxes[32];
                    int n = MagScreenOverflow(&screen, (f32)screen.design_w, (f32)screen.design_h, names, widths, boxes, 32);
                    for (int k = 0; k < n; ++k) {
                        char message[200];
                        sprintf_s(message, sizeof(message),
                                  "screen element '%s' text overflows (%s: %d > %d px); widen it or shorten the text", names[k],
                                  codes[c][0] ? codes[c] : "source", widths[k], boxes[k]);
                        MagReportIssue(report, output, i, true, message);
                    }
                }
                strcpy_s(mag_language, sizeof(mag_language), keep);
            }
        } else if (asset->type == MAG_CONTENT_CINEMA) { // Eksikler 8: ara sahne
            MagReportCinema(report, output, i, text);
        } else if (asset->type == MAG_CONTENT_SCENARIO) {
            MnScenario scenario;
            if (!MnParseScenario(text, &scenario)) MagReportIssue(report, output, i, false, MagNarrativeError());
        } else if (asset->type == MAG_CONTENT_SCRIPT) {
            MlProgram* program = malloc(sizeof(*program));
            MlError error = {0};
            MlHost host = MagScriptHostInfo();
            if (!program || !MlCompile(program, text, &host, &error))
                MagReportIssue(report, output, i, false, program ? error.text : "allocation failed");
            free(program);
        }
        if (asset->type >= MAG_CONTENT_CHARACTER && asset->type <= MAG_CONTENT_DIALOGUE) {
            char* cursor = text;
            while (*cursor) {
                char* row = cursor;
                while (*cursor && *cursor != '\n') ++cursor;
                if (*cursor) *cursor++ = 0;
                char* c[10];
                int n = MnFields(row, c);
                if (n == 2) {
                    if (!strcmp(c[0], "extends")) MagReportLink(report, output, i, c[1], MAG_CONTENT_QUEST);
                    if (!strcmp(c[0], "speaker")) MagReportLink(report, output, i, c[1], MAG_CONTENT_CHARACTER);
                    if (!strcmp(c[0], "script")) MagReportLink(report, output, i, c[1], MAG_CONTENT_SCRIPT);
                }
                if (n == 6 && !strcmp(c[0], "overlay"))
                    MagReportLink(report, output, i, c[1], MAG_CONTENT_IMAGE); // portre katmani (28.4)
                if (n == 3 && (!strcmp(c[0], "portrait") || !strcmp(c[0], "mouth") || !strcmp(c[0], "blink")))
                    MagReportLink(report, output, i, c[2], MAG_CONTENT_IMAGE); // canli portre (Eksikler 18)
                if (n == 3 && !strcmp(c[0], "look") && c[2][0] == '@') // karakterin konusma gorunusu (Eksikler 7)
                    MagReportLink(report, output, i, c[2],
                                  !strcmp(c[1], "box") || !strcmp(c[1], "plate") ? MAG_CONTENT_IMAGE : MAG_CONTENT_SOUND);
            }
        }
    }
    MnDefinitions* defs = malloc(sizeof(*defs));
    bool narrative_ok = defs && MnLoadDefinitions(defs);
    if (!narrative_ok)
        MagReportIssue(report, output, 0, false, defs ? MagNarrativeError() : "allocation failed");
    else
        for (int k = 0; k < defs->choices_count + defs->nodes_count;
             ++k) { // secenek etkileri, sonra dugum giris etkileri (25.6a)
            bool node = k >= defs->choices_count;
            MnChoice* choice = node ? NULL : &defs->choices[k];
            MnNode* owner = node ? &defs->nodes[k - defs->choices_count] : NULL;
            MnDialogue* dialogue = &defs->dialogues[node ? owner->dialogue : defs->nodes[choice->node].dialogue];
            int effects = node ? owner->effects : choice->effects;
            MnEffect* list = node ? owner->effect : choice->effect;
            for (int e = 0; e < effects; ++e)
                if (list[e].kind == MN_AFTER) {
                    // Olayin varligini MnLoadDefinitions denetledi; burada yalniz bagli betik var mi.
                    if (MnReference(dialogue->script, MAG_CONTENT_SCRIPT) < 0)
                        MagReportIssue(report, output, MagFindContent(dialogue->key), false,
                                       "after requires a void() event in the associated script");
                }
        }
    if (defs && !report->errors) {
        for (int k = 0; k < defs->choices_count; ++k) {
            MnChoice* c = &defs->choices[k];
            int owner = MagFindContent(defs->dialogues[defs->nodes[c->node].dialogue].key);
            for (int j = 0; j < c->rules; ++j)
                if (c->rule[j].kind == MN_QUEST_STATUS || c->rule[j].kind == MN_QUEST_STEP) {
                    char ref[66];
                    sprintf_s(ref, sizeof(ref), "@%s", defs->quests[c->rule[j].id].key);
                    MagReportLink(report, output, owner, ref, MAG_CONTENT_QUEST);
                }
            for (int j = 0; j < c->effects; ++j)
                if (c->effect[j].kind >= MN_START && c->effect[j].kind <= MN_FAIL) {
                    char ref[66];
                    sprintf_s(ref, sizeof(ref), "@%s", defs->quests[c->effect[j].id].key);
                    MagReportLink(report, output, owner, ref, MAG_CONTENT_QUEST);
                }
        }
        for (int k = 0; k < defs->nodes_count; ++k) { // dugum: giris etkisindeki gorev, konusan, atlama hedefi (25.6a)
            MnNode* n = &defs->nodes[k];
            int owner = MagFindContent(defs->dialogues[n->dialogue].key);
            for (int j = 0; j < n->effects; ++j)
                if (n->effect[j].kind >= MN_START && n->effect[j].kind <= MN_FAIL) {
                    char ref[66];
                    sprintf_s(ref, sizeof(ref), "@%s", defs->quests[n->effect[j].id].key);
                    MagReportLink(report, output, owner, ref, MAG_CONTENT_QUEST);
                }
            if (n->who[0]) MagReportLink(report, output, owner, n->who, MAG_CONTENT_CHARACTER);
            if (n->image[0])
                MagReportLink(report, output, owner, n->image, MAG_CONTENT_IMAGE); // yakindan bakilan resim (Eksikler 7)
            if (n->next[0] == '@') MagReportLink(report, output, owner, n->next, MAG_CONTENT_DIALOGUE);
            if (n->voice[0]) MagReportLink(report, output, owner, n->voice, MAG_CONTENT_SOUND); // seslendirme (Eksikler 18)
        }
        for (int k = 0; k < defs->choices_count; ++k)
            if (defs->choices[k].voice[0])
                MagReportLink(report, output, MagFindContent(defs->dialogues[defs->nodes[defs->choices[k].node].dialogue].key),
                              defs->choices[k].voice, MAG_CONTENT_SOUND);
        for (int k = 0; k < defs->choices_count; ++k)
            if (defs->choices[k].next[0] == '@')
                MagReportLink(report, output, MagFindContent(defs->dialogues[defs->nodes[defs->choices[k].node].dialogue].key),
                              defs->choices[k].next, MAG_CONTENT_DIALOGUE);
        for (int i = 0; i < mag_project.count; ++i)
            if (mag_project.entries[i].type == MAG_CONTENT_SCENARIO) {
                static char source[MN_TEXT_BYTES];
                static MnScenario scenario;
                if (MnRead(i, source, sizeof(source)) && MnParseScenario(source, &scenario))
                    for (int c = 0; c < scenario.count; ++c) {
                        MnCommand* cmd = &scenario.commands[c];
                        char ref[66];
                        if (cmd->op == MN_SC_TALK) {
                            sprintf_s(ref, sizeof(ref), "@%s", defs->dialogues[cmd->id].key);
                            MagReportLink(report, output, i, ref, MAG_CONTENT_DIALOGUE);
                        }
                        if ((cmd->op == MN_SC_EXPECT || cmd->op == MN_SC_ALWAYS) && cmd->rule.kind >= MN_QUEST_STATUS &&
                            cmd->rule.kind <= MN_QUEST_STEP) {
                            sprintf_s(ref, sizeof(ref), "@%s", defs->quests[cmd->rule.id].key);
                            MagReportLink(report, output, i, ref, MAG_CONTENT_QUEST);
                        }
                    }
            }
    }
    // Icerik grafigi (kilit/anahtar, ulasilabilirlik) ve anlati analizi (diyalog, gorev, odul); oyun calistirilmadan.
    MagContentGraph* graph = malloc(sizeof(*graph));
    if (graph) {
        MagBuildContentGraph(graph);
        if (narrative_ok) MagAnalyzeNarrative(graph, defs);
        fprintf(output, "GRAPH rooms %d, doors %d, item sources %d, start @%s\n", graph->room_count, graph->door_count,
                graph->source_count, graph->start >= 0 ? MagGraphRoomId(graph, graph->start) : "-");
        for (int i = 0; i < graph->finding_count; ++i) {
            const MagGraphFinding* f = &graph->findings[i];
            char message[540];
            sprintf_s(message, sizeof(message), "%s:%d %s", f->file, f->line, f->text);
            MagReportIssue(report, output, f->room >= 0 ? graph->room_asset[f->room] : 0, !f->error, message);
        }
        MagGraphFree(graph);
        free(graph);
    }
    MnFreeDefinitions(defs);
    free(defs);
    if (text_count > MAG_DATA_TEXT_LIMIT || animation_count > MAG_ANIM_SET_LIMIT || image_count > MAG_IMAGE_LIMIT) {
        char message[200];
        sprintf_s(
            message, sizeof(message),
            "registered content exceeds a runtime cache capacity: %d texts / %d animations / %d images; not all may fit in one session",
            MAG_DATA_TEXT_LIMIT, MAG_ANIM_SET_LIMIT, MAG_IMAGE_LIMIT);
        MagReportIssue(report, output, 0, true, message);
    }
    fprintf(output, "\nRESULT: %d assets, %d links, %d errors, %d warnings\n", mag_project.count, report->links, report->errors,
            report->warnings);
    fprintf(
        output,
        "Scope: registered content only. EVENT names in room data, door reachability and custom player scales are checked at runtime.\n");
    return report->errors == 0;
}
static int MagProjectImpact(const MagProjectReport* report, int target, bool* affected) {
    memset(affected, 0, MAG_CONTENT_LIMIT * sizeof(bool));
    affected[target] = true;
    bool changed = true;
    int count = 0;
    while (changed) {
        changed = false;
        for (int i = 0; i < mag_project.count; ++i)
            if (!affected[i])
                for (int j = 0; j < mag_project.count; ++j)
                    if (affected[j] && MagReportUses(report, i, j)) {
                        affected[i] = true;
                        changed = true;
                        ++count;
                        break;
                    }
    }
    return count;
}
