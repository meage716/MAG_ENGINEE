// Seslendirme ve sureli secim modeli (Eksikler 18). Satirin sesi diyalog dosyasinda voice|dugum|@sound.x; akilli cevapta
// voice|dugum|@sound.x|cevap. Baska dilin sesi o dilin dosyasinda: dialogue.x/dugum/voice<TAB>@sound.y. Kaydedilen dosyanin
// adi satirin kimligiyse (nermin_n1.ogg, Ingilizcesi nermin_n1_en.ogg) birakildiginda kendisi baglanir; seslendirme listesi
// (lang/seslendirme_listesi.tsv) bu adlari, konusani ve metni oyuncuya verilecek tabloda toplar.
static bool EdVoiceId(int node, int reply, char* out, size_t cap) { // dil dosyasindaki kimlik
    if (ed_story_asset < 0 || node < 0 || node >= ed_story.nodes || reply >= ed_story.choices) return false;
    snprintf(out, cap, "%s/%s/voice", ed.project.entries[ed_story_asset].id, reply >= 0 ? ed_story.choice[reply].key : ed_story.node[node].key);
    return true;
}
static bool EdStorySetVoice(int node, int reply, const char* ref) { // "" kaldirir; reply -1: satirin kendisi
    if (node < 0 || node >= ed_story.nodes || reply >= ed_story.choices) return false;
    char* voice = reply >= 0 ? ed_story.choice[reply].voice : ed_story.node[node].voice;
    strncpy_s(voice, sizeof(ed_story.node[0].voice), ref, _TRUNCATE);
    return EdStoryStore();
}
static bool EdStorySetTime(int node, int tenths, const char* late) { // 0 suresiz; late: sure dolunca secilen secenek
    if (node < 0 || node >= ed_story.nodes || tenths < 0 || (tenths && (tenths < 10 || tenths > 6000))) return EdFail("Süre 1-600 saniye olmalı.");
    ed_story.node[node].tenths = tenths;
    strcpy_s(ed_story.node[node].late, sizeof(ed_story.node[node].late), tenths ? late : "");
    return EdStoryStore();
}
// Dosya adi ve anahtar ayni bicimde karsilastirilir: kucuk harf, rakam, tek alt cizgi.
static void EdVoicePlain(const char* text, char* out, size_t cap) {
    size_t n = 0;
    for (; *text && n + 1 < cap; ++text) {
        const char c = *text >= 'A' && *text <= 'Z' ? (char)(*text + 32) : *text;
        const bool word = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (!word && (!n || out[n - 1] == '_')) continue;
        out[n++] = word ? c : '_';
    }
    while (n && out[n - 1] == '_') --n;
    out[n] = 0;
}
static void EdVoiceFile(const char* dialogue, const char* key, char* out, size_t cap) { // kaydedilecek dosyanin adi
    char name[128];
    snprintf(name, sizeof(name), "%s_%s", strchr(dialogue, '.') ? strchr(dialogue, '.') + 1 : dialogue, key);
    EdVoicePlain(name, out, cap);
}
typedef struct {
    int asset, node, reply; // diyalog, dugum, akilli cevap (-1: satirin kendisi)
    char lang[16];          // bos: oyunun kendi dili
} EdVoiceLine;
// Dosya adindan satir: <diyalog>_<anahtar>[_<dil>]. Diyalog acilir (EdStoryOpen).
static bool EdVoiceFind(const char* file, EdVoiceLine* out) {
    char plain[128], name[128];
    static char codes[32][16];
    EdVoicePlain(file, plain, sizeof(plain));
    const int langs = EdLanguages(codes, 32), keep = ed_story_asset;
    for (int a = 0; a < ed.project.count; ++a) {
        if (ed.project.entries[a].type != MAG_CONTENT_DIALOGUE) continue;
        EdVoiceFile(ed.project.entries[a].id, "", name, sizeof(name));
        const size_t n = strlen(name);
        if (strncmp(plain, name, n) || plain[n] != '_' || !EdStoryOpen(a)) continue;
        for (int k = 0; k < ed_story.nodes + ed_story.choices; ++k) {
            const int reply = k - ed_story.nodes;
            if (reply >= 0 && !ed_story.choice[reply].alt[0]) continue; // oyuncunun secenegi seslendirilmez
            if (reply < 0 && !ed_story.node[k].text[0]) continue;
            EdVoiceFile(ed.project.entries[a].id, reply >= 0 ? ed_story.choice[reply].key : ed_story.node[k].key, name, sizeof(name));
            const size_t whole = strlen(name);
            if (strncmp(plain, name, whole) || (plain[whole] && plain[whole] != '_')) continue;
            int lang = -1;
            for (int l = 0; plain[whole] && l < langs; ++l) {
                char code[16];
                EdVoicePlain(codes[l], code, sizeof(code)); // pt-br -> pt_br
                if (!strcmp(plain + whole + 1, code)) lang = l;
            }
            if (plain[whole] && lang < 0) continue;
            out->asset = a, out->reply = reply, out->node = reply >= 0 ? EdDlgNodeAt(&ed_story, ed_story.choice[reply].alt) : k;
            strcpy_s(out->lang, sizeof(out->lang), lang >= 0 ? codes[lang] : "");
            return out->node >= 0;
        }
    }
    if (keep >= 0) EdStoryOpen(keep);
    return false;
}
static void EdVoiceNow(const EdVoiceLine* at, char* out, size_t cap) { // satirin simdiki sesi (acik diyalog)
    char id[160];
    out[0] = 0;
    if (!at->lang[0]) strcpy_s(out, cap, at->reply >= 0 ? ed_story.choice[at->reply].voice : ed_story.node[at->node].voice);
    else if (EdVoiceId(at->node, at->reply, id, sizeof(id)) && !EdTranslation(at->lang, id, out, cap)) out[0] = 0;
}
// Ses dosyasini satira baglar. Satirin sesi zaten bu addaysa kayit yenilenir (dosyanin ustune), degilse yeni ses olur.
static bool EdVoiceTake(const wchar_t* path, const char* file, const EdVoiceLine* at) {
    char name[64], now[96], ref[96], id[160];
    const wchar_t* ext = wcsrchr(path, L'.');
    EdVoicePlain(file, name, 37);
    if (!name[0] || !(name[0] >= 'a' && name[0] <= 'z')) snprintf(name, sizeof(name), "ses_%.32s", file[0] ? name : "yeni");
    snprintf(ref, sizeof(ref), "@sound.%s", name);
    EdVoiceNow(at, now, sizeof(now));
    const int had = !strcmp(now, ref) ? EdFindAsset(ref) : -1;
    if (had >= 0 && ext) { // yeni kayit: ayni ses
        const char* old = strrchr(ed.project.entries[had].file, '.');
        wchar_t target[1024];
        if (old && !_stricmp(old + 1, _wcsicmp(ext, L".ogg") ? "wav" : "ogg")) {
            if (!MagEditorAssetPath(ed.project.entries[had].file, target, 1024) || !EdJournalTouch(target) || !CopyFileW(path, target, FALSE)) return EdFail("Ses dosyasının üstüne yazılamadı.");
            MagFreeSounds();
            if (MagLoadSound(ref) < 0) return EdFail("Ses çözülemedi (PCM WAV 16 bit ya da OGG Vorbis).");
            return true;
        }
    }
    const size_t n = strlen(name);
    for (int k = 2; EdFindAsset(ref) >= 0 && k < 1000; ++k) snprintf(name + n, sizeof(name) - n, "_%d", k), snprintf(ref, sizeof(ref), "@sound.%s", name);
    if (EdImportSound(path, name) < 0) return false;
    if (!at->lang[0]) return EdStoryOpen(at->asset) && EdStorySetVoice(at->node, at->reply, ref);
    return EdStoryOpen(at->asset) && EdVoiceId(at->node, at->reply, id, sizeof(id)) && EdSetTranslation(at->lang, id, ref);
}
// Seslendirme listesi: her konusulan satir icin dosya adi, konusan, metin ve simdiki ses. Donus: satir sayisi ya da -1.
static int EdExportVoices(int* missing) {
    const int keep = ed_story_asset;
    size_t cap = 1 << 20, at = 0;
    char* out = malloc(cap);
    int lines = 0;
    *missing = 0;
    bool ok = out && AseAppend(out, cap, &at, "dosya\tkarakter\tmetin\tses\n");
    for (int a = 0; a < ed.project.count && ok; ++a) {
        if (ed.project.entries[a].type != MAG_CONTENT_DIALOGUE || !EdStoryOpen(a)) continue;
        for (int i = 0; i < ed_story.nodes && ok; ++i) {
            const EdDlgNode* k = &ed_story.node[i];
            if (!k->text[0]) continue;
            static MnCharacter who;
            const int person = EdFindAsset(k->who[0] ? k->who : ed_story.speaker);
            const bool named = person >= 0 && EdCharacterLoad(person, &who) && who.name[0];
            for (int j = -1; j < ed_story.choices && ok; ++j) { // satirin kendisi, sonra akilli cevaplari
                if (j >= 0 && strcmp(ed_story.choice[j].alt, k->key)) continue;
                const char *text = j >= 0 ? ed_story.choice[j].text : k->text, *voice = j >= 0 ? ed_story.choice[j].voice : k->voice;
                char file[128];
                EdVoiceFile(ed.project.entries[a].id, j >= 0 ? ed_story.choice[j].key : k->key, file, sizeof(file));
                if (cap - at < 8192) {
                    char* more = realloc(out, cap *= 2);
                    if (!more) ok = EdFail("Bellek yetmedi.");
                    else out = more;
                }
                ok = ok && AseAppend(out, cap, &at, "%s.ogg\t%s\t%s\t%s\n", file, named ? who.name : "", text, voice);
                ++lines, *missing += !voice[0];
            }
        }
    }
    wchar_t path[1024];
    ok = ok && MagEditorAssetPath("lang/seslendirme_listesi.tsv", path, 1024) && EdEnsureFolder(path) && EdWriteText(path, out);
    free(out);
    if (keep >= 0) EdStoryOpen(keep);
    if (!ok) EdFail("Seslendirme listesi yazılamadı.");
    return ok ? lines : -1;
}
