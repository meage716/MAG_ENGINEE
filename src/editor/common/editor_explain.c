// Sorunlarin Turkcesi (Eksikler 13): proje denetiminin, motorun hata kanalinin ve botlarin Ingilizce iletileri ekranda "ne oldu,
// ne yapmali" diye okunur. Kaynak metin degismez (testler, project_check ve ed_problems[].text ona bakar); ceviri yalniz
// gosterirken yapilir. Kalip: '*' herhangi bir metin (yakalanir), {1} {2} ... yakalananlar. Basindaki "dosya:satir " ve "ODA: "
// gibi modul adi eslesmeye girmez, cevirinin basinda kalir. Kalip yoksa ileti oldugu gibi gosterilir.
typedef struct {
    const char* find;
    const char* say;
} EdExplain;
static const EdExplain ed_explain[] = {
    // Kapilar, anahtarlar, odalar
    {"door to @* needs @*, but no event gives it*", "@{1} kapısı @{2} istiyor ama bu eşyayı veren hiçbir olay yok: kapı hiç açılmaz. Eşyayı bir olayda ver ya da kilidi kaldır."},
    {"door to @*: event * never calls Go - the door never opens", "@{1} kapısının olayı ({2}) odayı değiştirmiyor: kapı hiç açılmaz. Olayda Go çağır ya da olayı kaldır."},
    {"softlock: key @* for the door to @* is only in @* (*), which is reachable only through that locked door",
     "Kilitlenme: @{2} kapısının anahtarı (@{1}) yalnız @{3} odasında, oraya da ancak bu kilitli kapıdan geçiliyor ({4}). Anahtarı kapının bu yanına koy."},
    {"room @* is not reachable from the start room @* through doors*", "@{1} odasına başlangıç odasından (@{2}) kapılarla gidilemiyor (kodla gidiliyorsa sorun değil)."},
    {"DOOR LINK OR ENTRY INVALID - USING ROOM SPAWN", "Gidilen odada bu odaya dönen kapı yok ya da kapının önü kapalı: oyuncu odanın başlangıcında doğdu. Karşı odaya buraya açılan bir kapı koy ya da kapının önünü aç."},
    {"door does not fit*", "Kapı duvara sığmıyor: yeri duvarın içinde olmalı ve odada duvar açık olmalı."},
    {"room uses talk but the narrative failed to load*", "Odada konuşma var ama anlatı yüklenemedi: Senarist ekranındaki hatayı düzelt."},
    {"default 30x40 player spawn outside room", "Oyuncunun başlangıç yeri odanın dışında. Seviye ekranında oyuncuyu odanın içine taşı."},
    {"default player spawn blocked by prop", "Oyuncunun başlangıç yerinde engelleyen bir nesne var. Birini kaydır."},
    {"ROOM TOO SMALL FOR WALLS", "Oda duvar kalınlığı için çok küçük. Odayı büyüt ya da duvarı incelt."},
    {"spawn *: *", "{1} adlı yaratık odaya konamıyor: {2}"},
    {"tiles: cannot read tilemap file", "Odanın karo haritası dosyası okunamadı."},
    {"floor '*' is not in the project.mag footstep table", "'{1}' zemininin adım sesi yok. Ses ekranında adım seslerine ekle."},
    {"lock @item.x*", "Kapının kilidi bir eşya olmalı."},
    // Bolgeler, kosullu nesneler, aynalar, boss (Eksikler 16)
    {"region * is not in project.mag", "Oda '{1}' bölgesinde ama öyle bir bölge yok. Oda panelinden bölgeyi seç ya da Veritabanı → Bölgeler'den ekle."},
    {"region name (project.mag region line)", "Odanın bölgesi projede yok. Oda panelinden bölgeyi yeniden seç."},
    {"*: REGION.* is not a project.mag region", "{1}: '{2}' diye bir bölge yok. Koşulda var olan birini seç."},
    {"region *: event * is not defined", "'{1}' bölgesi '{2}' adlı olayı çağırıyor ama kodda yok. Olayı yaz ya da Bölgeler'de kaldır."},
    {"arena *: event * is not defined", "'{1}' dövüşü bitince '{2}' adlı olay çalışacaktı ama kodda yok."},
    {"move *: event * is not defined", "'{1}' saldırısı '{2}' adlı olayı çağırıyor ama kodda yok."},
    {"phase *: event * is not defined", "{1}. evre '{2}' adlı olayı çağırıyor ama kodda yok."},
    {"move *: the animation has no clip * (the attack clip is used)", "'{1}' saldırısının klibi ('{2}') animasyonda yok: olağan vuruş klibi oynar."},
    {"phase *: the animation has no clip * (it stands still)", "{1}. evrenin geçiş klibi ('{2}') animasyonda yok: geçişte durur."},
    {"when name CONDITION [enter]*", "Koşullu nesne satırı bozuk: ad bu odadan olmalı ve koşul okunabilmeli. Nesneyi seçip “Şu olunca odada” satırından yeniden kur."},
    {"mirror needs an area of this room*", "Ayna bir alana bağlı olmalı: alan silinmiş ya da adı değişmiş."},
    {"at most 8 mirrors in a room", "Bir odada en çok 8 ayna ya da su olabilir."},
    {"arena creature *", "Boss dövüşü satırı bozuk: yaratık bu odada olmalı; alanı, müziği ve olayı var olanlardan seç."},
    {"at most 12 moves", "Bir düşmanın en çok 12 saldırısı olabilir."},
    {"phases 66 33 *", "Evre eşikleri azalan can yüzdeleri olmalı (örneğin 66 33), en çok 3."},
    {"phase 1..4 *", "Evre satırı okunamadı. Şablon panelinde evreyi yeniden ayarla."},
    {"move name [shape *", "Saldırı satırı okunamadı. Şablon panelinde saldırıyı yeniden ayarla."},
    {"OTHER SIDE: THIS ROOM HAS NO OTHER SIDE*", "Bu odanın öteki yüzü yok. Oda panelinde Öteki yüz → Yarat."},
    {"tiles tilemaps/name.mag [mirror]", "Odanın karo haritası satırı okunamadı."},
    {"TILES * layer name *", "Karo haritasında bir katmanın satırı okunamadı ({1}): ad, tür ya da koşul bozuk."},
    // Basvurular
    {"missing reference -> * (* expected)", "{1} yok: silinmiş ya da adı değişmiş. Doğru içeriği yeniden seç."},
    {"wrong reference type -> * (* expected)", "{1} yanlış türde bir içerik ({2} bekleniyor)."},
    {"physical file reference - prefer @id for rename safety", "Dosya adıyla başvurulmuş; ad değişince kopar. İçeriğin kendisini (@ad) seç."},
    {"constant * is an engine name - rename the content id", "Bu içeriğin adı motorun kullandığı bir adla çakışıyor ({1}). Adını değiştir."},
    {"*: GAME.* is not a project.mag flag or value", "{1}: '{2}' diye bir bayrak ya da değer yok. Koşulda var olan birini seç."},
    {"*: * is not a project.mag stat or ability", "{1}: '{2}' diye bir stat ya da yetenek yok."},
    {"GAME * is read in code but never set*", "'{1}' değeri okunuyor ama hiçbir yerde değiştirilmiyor: hep başlangıç değerinde kalır."},
    {"*: palette *, but @* has no palette picture*", "{1}: {2}. palet istenmiş ama @{3} görselinin palet resmi yok."},
    {"*: palette *, but @* has only *", "{1}: {2}. palet istenmiş ama @{3} görselinde yalnız {4} palet var."},
    {"* @*: event * is not defined", "{1}: '{3}' adlı olay kodda yok."},
    {"* *: event * is not defined", "{1} {2}: '{3}' adlı olay kodda yok. Olayı yaz ya da bağlantıyı kaldır."},
    {"cinema: event * is not defined", "Sinematik '{1}' adlı olayı çağırıyor ama kodda yok."},
    {"cinema line *: * is not in *", "Sinematiğin {1}. satırı: '{2}' adlı nesne @{3} odasında yok."},
    {"cinema line *: * is not a project.mag *", "Sinematiğin {1}. satırı: '{2}' projede yok."},
    {"cinema camera at * ms: * is not in *", "Sinematik kamerası {1} ms'de '{2}' nesnesini izliyor ama o nesne @{3} odasında yok."},
    // Dosyalar
    {"missing or invalid PNG*", "Görsel dosyası yok ya da bozuk (PNG olmalı, en çok 8192×8192)."},
    {"missing, oversized or invalid text file", "Dosya yok, çok büyük ya da bozuk."},
    {"palette picture:*", "Palet resmi: her sütun bir renk (en çok 256), ilk satır çizimin renkleri, sonraki her satır bir palet."},
    {"font license not recorded*", "Yazı tipinin lisansı yazılmamış; oyunu paketlemeden önce gerekir."},
    {"font * cannot draw '*' (*) in * '*'*", "{1} yazı tipinde '{2}' harfi yok ({4}, '{5}'). Bu harfi olan bir yazı tipi seç."},
    {"rig/motion content was removed*", "Eski iskelet içeriği artık kullanılmıyor; bu satır silinebilir."},
    {"registered content exceeds a runtime cache capacity*", "İçerik sayısı motorun önbelleğini aşıyor; hepsi aynı anda sığmayabilir."},
    {"maximum 64 mini games", "En çok 64 mini oyun olabilir."},
    {"allocation failed", "Bellek yetmedi."},
    // Hikaye
    {"node '*' is never reached from entry '*'", "'{1}' kartına girişten ('{2}') hiç gidilmiyor: oyuncu bu satırı görmez. Bir seçeneği ona bağla ya da sil."},
    {"nodes without text loop forever from '*'*", "'{1}' kartından sonra yazısız kartlar birbirine dönüyor: konuşma ilerlemez. Araya yazı ya da çıkış koy."},
    {"choice '*' can never be *: * never becomes * * (nothing sets it)", "'{1}' seçeneği hiç seçilemez: {3t} hiçbir zaman {4o}{5} olmuyor (onu veren ya da değiştiren yer yok)."},
    {"* '*' can never be chosen: * never becomes * * (nothing sets it)", "'{2}' seçeneği hiç seçilemez: {3t} hiçbir zaman {4o}{5} olmuyor (onu veren ya da değiştiren yer yok)."},
    {"* '*' can never be said: * never becomes * * (nothing sets it)", "'{2}' akıllı cevabı hiç söylenmez: {3t} hiçbir zaman {4o}{5} olmuyor (onu veren ya da değiştiren yer yok)."},
    {"reward can be given twice: choice '*' is repeatable*", "Ödül iki kez alınabilir: '{1}' seçeneği tekrar seçilebiliyor. Seçeneği 'bir kez' yap ya da koşul koy."},
    {"quest @* is advanced but never started", "@{1} görevi ilerletiliyor ama hiç başlatılmıyor."},
    {"quest @* never completes: it is started but nothing advances it*", "@{1} görevi başlıyor ama hiçbir şey ilerletmiyor: bitmez."},
    {"*: missing translation for *", "{1} dosyasında {2} metninin çevirisi eksik."},
    {"*: voice of *: * is not a project sound", "{1}: {2} satırının sesi projede yok ({3})."},
    {"pad_*: '*' is not an action, key or project ability", "Oyun kolunun {1} düğmesine bağlanan {2} projede yok (ne eylem, ne tuş, ne yetenek)."},
    {"*: unknown id * (not in the project*", "{1}: {2} projede yok (eski çeviri satırı)."},
    {"after requires a void() event in the associated script", "'Sonra çalışacak olay' konuşmanın bağlı olduğu betikte yok."},
    {"Unknown node or duplicate choice key", "Seçenek var olmayan bir karta bağlı ya da aynı adda iki seçenek var."},
    {"Duplicate quest slot", "İki görev aynı numarayı kullanıyor (id satırı)."},
    // Ekranlar
    {"button '*' does nothing: give it an action", "'{1}' düğmesi bir şey yapmıyor: ona bir eylem ver."},
    {"no button opens page *", "{1} sayfasını açan düğme yok."},
    {"the screen stops the game but nothing closes it*", "Ekran oyunu durduruyor ama kapatan bir düğme yok: 'Kapat' eylemi ver ya da 'Esc kapatır'ı aç."},
    {"screen element '*' text overflows (*: * > * px)*", "'{1}' yazısı kutusuna sığmıyor ({2}: {3} piksel, kutu {4}). Kutuyu genişlet ya da yazıyı kısalt."},
    {"screen element '*': language * has no data/lang/*", "'{1}': {2} dili seçilebiliyor ama çeviri dosyası yok."},
    {"'*' is changed here but the component no longer has that element", "'{1}' burada değiştirilmiş ama bileşende artık öyle bir öğe yok."},
    {"component: *", "Bileşen okunamadı: {1}"},
    {"unknown ui content *", "Ekran bulunamadı: {1}"},
    {"SCREEN: at most 8 screens open", "Üst üste en çok 8 ekran açılabilir: bir düğme aynı ekranı kapatmadan yenisini açıyor olabilir."},
    // Oyun sirasinda (hata kanali)
    {"SCREEN: unknown ui content *", "Kod var olmayan bir ekranı açmak istedi: {1}"},
    {"SCREEN: * * is not a * content*", "Ayarlardaki {1} ekranı bulunamadı: {2}"},
    {"DRAW LIST FULL*", "Bir adımda çok fazla çizim komutu verildi (en çok 512)."},
    {"INVALID PROP ID", "Kod var olmayan bir nesneyi kullandı (silinmiş ya da başka odada)."},
    {"CAPACITY * * OUTSIDE *", "Kapasite sınırı aşıldı: {1} {2} (sınır {3})."},
    {"REPLAY DIVERGED AT STEP *", "Yeniden oynatma {1}. adımda ayrıştı; önceki duruma dönüldü."},
    {"LANGUAGE: lang/*.tsv not found", "{1} dilinin çeviri dosyası yok."},
    {"LANGUAGE: cannot change while a dialogue is open", "Konuşma açıkken dil değişmez."},
    {"*Instruction budget exceeded*", "Kodda bitmeyen döngü: bir adımda çok fazla işlem yapıldı."},
    {"*Arithmetic overflow or division by zero*", "Kodda sıfıra bölme ya da sınırı aşan sayı."},
    // Botlar
    {"player cannot move in any direction for 10 s at *", "Oyuncu 10 saniye boyunca hiçbir yöne gidemedi: {1}. Dar bir yere sıkışmış ya da bir şey yürümeyi kapatmış."},
    {"no clickable area for 60 s*", "60 saniye boyunca ekranda tıklanacak hiçbir şey yok: çıkmaz ekran."},
    {"dialogue did not close for 60 s", "Konuşma 60 saniye boyunca kapanmadı: seçenekler kilitli ya da konuşma kendine dönüyor olabilir."},
    {"mini game did not end for 60 s", "Mini oyun 60 saniye boyunca bitmedi."},
    {"screen did not close for 60 s: *", "{1} ekranı 60 saniye boyunca kapanmadı: kapatma düğmesi var mı?"},
    {"screen did not close for 60 s", "Açılan ekran 60 saniye boyunca kapanmadı: kapatma düğmesi var mı?"},
    {"changed after save and load: *", "Kaydedip yükleyince oyun aynı kalmadı: {1}."},
    {"saving failed: *", "Oyun kaydedilemedi: {1}"},
    {"loading failed: *", "Kayıt yüklenemedi: {1}"},
};
static const EdExplain ed_explain_more[] = {
#include "editor_explain_more.inc" // Eksikler 17: oyun dili, veri dosyalari, ses, kayit
};
static bool EdExplainMatch(const char* pattern, const char* s, char out[6][160], int at) {
    for (; *pattern; ++pattern, ++s) {
        if (*pattern == '*') {
            const char* rest = pattern + 1;
            for (const char* end = s;; ++end) { // en kisa yakalama; son '*' geri kalan her sey
                if (!*rest) end = s + strlen(s);
                if ((!*rest || *end == *rest) && EdExplainMatch(rest, end, out, at + 1)) {
                    if (at < 6) {
                        size_t n = (size_t)(end - s);
                        if (n > 159) n = 159;
                        memcpy(out[at], s, n);
                        out[at][n] = 0;
                    }
                    return true;
                }
                if (!*end) return false;
            }
        }
        if (*pattern != *s) return false;
    }
    return !*s;
}
// {3t}: motorun hedef yazisi ("item @item.x", "flag kapi_acik") Turkce; {4o}: karsilastirma sozcukle (">=" -> "en az ").
static void EdExplainWord(char kind, const char* v, char* out, size_t cap) {
    static const struct {
        const char *from, *form;
    } targets[] = {{"item ", "%s eşyası"}, {"flag ", "%s bayrağı"}, {"value ", "%s değeri"}, {"quest status ", "%s görevinin durumu"}, {"quest step ", "%s görevinin adımı"}, {"count ", "%s sayacı"}};
    static const char* const ops[][2] = {{">=", "en az "}, {"<=", "en çok "}, {"!=", "şundan başka: "}, {"==", ""}, {">", "şundan çok: "}, {"<", "şundan az: "}};
    snprintf(out, cap, "%s", v);
    if (kind == 't')
        for (int i = 0; i < 6; ++i)
            if (!strncmp(v, targets[i].from, strlen(targets[i].from))) {
                snprintf(out, cap, targets[i].form, v + strlen(targets[i].from));
                return;
            }
    if (kind == 'o')
        for (int i = 0; i < 6; ++i)
            if (!strcmp(v, ops[i][0])) {
                snprintf(out, cap, "%s", ops[i][1]);
                return;
            }
}
static bool EdExplainOne(const char* message, char* out, size_t cap) {
    char part[6][160];
    const size_t first = sizeof(ed_explain) / sizeof(ed_explain[0]), all = first + sizeof(ed_explain_more) / sizeof(ed_explain_more[0]);
    for (size_t i = 0; i < all; ++i) {
        const EdExplain* e = i < first ? &ed_explain[i] : &ed_explain_more[i - first];
        memset(part, 0, sizeof(part));
        if (!EdExplainMatch(e->find, message, part, 0)) continue;
        size_t at = 0;
        for (const char* p = e->say; *p && at + 1 < cap; ++p) {
            if (p[0] == '{' && p[1] >= '1' && p[1] <= '6' && p[2] == '}') {
                for (const char* v = part[p[1] - '1']; *v && at + 1 < cap; ++v) out[at++] = *v;
                p += 2;
            } else if (p[0] == '{' && p[1] >= '1' && p[1] <= '6' && (p[2] == 't' || p[2] == 'o') && p[3] == '}') {
                char word[200];
                EdExplainWord(p[2], part[p[1] - '1'], word, sizeof(word));
                for (const char* v = word; *v && at + 1 < cap; ++v) out[at++] = *v;
                p += 3;
            } else
                out[at++] = *p;
        }
        out[at] = 0;
        return true;
    }
    return false;
}
// Iletinin ekranda okunan hali. Donus: cevrildi.
static bool EdExplainSay(const char* message, char* out, size_t cap) {
    const char* body = message;
    strncpy_s(out, cap, message, _TRUNCATE);
    // "rooms/a.mag:4 ..." ya da "ODA: ..." onekini atla (dosya yeri varsa once onsuz: genel kalip yeri de yutmasin).
    const char* space = strchr(message, ' ');
    const char* colon = strchr(message, ':');
    const bool placed = space && colon && colon < space && colon[1] >= '0' && colon[1] <= '9';
    // Oyun dilinin hatasi: "... near 'sozcuk'" (language.c MlBad): ileti ayri, yeri sonda.
    const char* near_word = strstr(message, " near '");
    if (near_word && !placed) {
        char head[300], said[500];
        snprintf(head, sizeof(head), "%.*s", (int)(near_word - message), message);
        const char* word = near_word + 7;
        const size_t n = strlen(word);
        if (!EdExplainOne(head, said, sizeof(said))) return false;
        if (n > 1 && word[n - 1] == '\'') snprintf(out, cap, "%s ('%.*s' yakınında)", said, (int)(n - 1), word);
        else strncpy_s(out, cap, said, _TRUNCATE);
        return true;
    }
    if (!placed && EdExplainOne(message, out, cap)) return true;
    if (space && colon && colon < space && colon[1] >= '0' && colon[1] <= '9') body = space + 1;
    else if (colon && colon[1] == ' ') {
        body = colon + 2;
        for (const char* p = message; p < colon; ++p)
            if (*p != ' ' && (*p < 'A' || *p > 'Z')) body = message;
    }
    if (body == message) return false;
    char said[500];
    if (!EdExplainOne(body, said, sizeof(said))) return placed && EdExplainOne(message, out, cap);
    if (body == space + 1) snprintf(out, cap, "%s (%.*s)", said, (int)(space - message), message); // yer sonda
    else strncpy_s(out, cap, said, _TRUNCATE);
    return true;
}
// Sorun listesinde kalibi olmayan ileti: satirin bicimini anlatan metinse ("floor name", "wall_color RRGGBB ...") oyle soylenir.
static bool EdExplainForm(const char* message, char* out, size_t cap) {
    const char* body = message;
    const char* space = strchr(message, ' ');
    const char* colon = strchr(message, ':');
    const bool placed = space && colon && colon < space && colon[1] >= '0' && colon[1] <= '9';
    if (placed) body = space + 1;
    if (!placed || !(strchr(body, '[') || strchr(body, '|') || strchr(body, '@') || strstr(body, "..") || strstr(body, "RRGGBB"))) return false;
    snprintf(out, cap, "Bu satırın biçimi şöyle olmalı: %s (%.*s)", body, (int)(space - message), message);
    return true;
}
// Icerigin kullanicinin yazdigi adi: esyanin, karakterin, gorevin adi, odanin ve ara sahnenin basligi. Yoksa false.
static bool EdShownName(int asset, char* out, size_t cap) {
    if (asset < 0 || asset >= ed.project.count) return false;
    const int type = ed.project.entries[asset].type;
    const char* key = type == MAG_CONTENT_ITEM ? "name " : type == MAG_CONTENT_CHARACTER ? "name|" : type == MAG_CONTENT_QUEST ? "title|"
                      : type == MAG_CONTENT_ROOM || type == MAG_CONTENT_CINEMA ? "title "
                                                                               : NULL;
    static char text[ED_TEXT_BYTES];
    wchar_t path[1024];
    if (!key || !MagEditorAssetPath(ed.project.entries[asset].file, path, 1024) || !EdRead(path, text, sizeof(text))) return false;
    const size_t n = strlen(key);
    for (const char* line = text; line && *line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL)
        if (!strncmp(line, key, n)) {
            char name[128];
            snprintf(name, sizeof(name), "%.*s", (int)strcspn(line + n, "\r\n"), line + n);
            MagTextCut(out, cap, name);
            return out[0] != 0;
        }
    return false;
}
// Listelerde ve kartlarda icerigin yazilan adi ("Kapı zili", "Bahçe"); dosyalar yalniz degisince okunur. Bilinmeyen kimlik ve
// basligi baska bir odayla ayni olan oda oldugu gibi doner.
static struct {
    char name[MAG_CONTENT_LIMIT][64];
    uint64_t seen[MAG_CONTENT_LIMIT], stamp[MAG_CONTENT_LIMIT]; // surum + 1; dosyanin boyu ve zamani
    bool same[MAG_CONTENT_LIMIT];
    uint64_t rooms; // odalarin basliklari hangi surumde karsilastirildi (+ 1)
} ed_shown;
static void EdShownRead(int a) {
    if (ed_shown.seen[a] == (uint64_t)ed_revision + 1) return;
    ed_shown.seen[a] = (uint64_t)ed_revision + 1;
    wchar_t path[1024];
    WIN32_FILE_ATTRIBUTE_DATA info;
    uint64_t stamp = 0;
    if (MagEditorAssetPath(ed.project.entries[a].file, path, 1024) && GetFileAttributesExW(path, GetFileExInfoStandard, &info)) {
        stamp = UINT64_C(14695981039346656037);
        MagTraceHash(&stamp, path, wcslen(path) * sizeof(wchar_t));
        MagTraceHash(&stamp, &info.nFileSizeLow, sizeof(info.nFileSizeLow));
        MagTraceHash(&stamp, &info.ftLastWriteTime, sizeof(info.ftLastWriteTime));
    }
    if (stamp && stamp == ed_shown.stamp[a]) return;
    ed_shown.stamp[a] = stamp;
    if (!EdShownName(a, ed_shown.name[a], sizeof(ed_shown.name[a]))) ed_shown.name[a][0] = 0;
}
static const char* EdItemShown(const char* ref) {
    static wchar_t manifest[MAX_PATH];
    if (wcsncmp(manifest, ed_manifest_path, MAX_PATH - 1)) memset(&ed_shown, 0, sizeof(ed_shown)), wcsncpy_s(manifest, MAX_PATH, ed_manifest_path, _TRUNCATE);
    char full[96];
    snprintf(full, sizeof(full), "%s%s", ref[0] == '@' ? "" : "@", ref);
    const int a = EdFindAsset(full);
    if (a < 0 || a >= MAG_CONTENT_LIMIT) return ref;
    EdShownRead(a);
    if (ed.project.entries[a].type == MAG_CONTENT_ROOM) {
        if (ed_shown.rooms != (uint64_t)ed_revision + 1) {
            ed_shown.rooms = (uint64_t)ed_revision + 1;
            memset(ed_shown.same, 0, sizeof(ed_shown.same));
            for (int i = 0; i < ed.project.count; ++i) {
                if (ed.project.entries[i].type != MAG_CONTENT_ROOM) continue;
                EdShownRead(i);
                for (int k = 0; k < i && ed_shown.name[i][0]; ++k)
                    if (ed.project.entries[k].type == MAG_CONTENT_ROOM && !strcmp(ed_shown.name[k], ed_shown.name[i])) ed_shown.same[i] = ed_shown.same[k] = true;
            }
        }
        if (ed_shown.same[a]) return ref;
    }
    return ed_shown.name[a][0] ? ed_shown.name[a] : ref;
}
// Sorunun ekrandaki yazisi: ic adlar yerine kullanicinin yazdiklari. @item.kapi_zili -> “Kapı zili”; diyalogda 'c2' secenegi
// -> “Zili buldum!” secenegi, 'n3' karti -> “Hoş geldiniz.” karti.
static void EdExplainNames(const char* file, char* say, size_t cap) {
    static char text[ED_TEXT_BYTES], out[900];
    size_t at = 0;
    bool read = false;
    for (const char* p = say; *p && at + 1 < sizeof(out);) {
        char shown[72] = "";
        size_t skip = 0;
        if (*p == '@') {
            char ref[96];
            const size_t n = strspn(p + 1, "abcdefghijklmnopqrstuvwxyz0123456789_.") + 1;
            size_t m = n;
            while (m > 1 && p[m - 1] == '.') --m; // cumlenin noktasi
            if (m < sizeof(ref)) {
                snprintf(ref, sizeof(ref), "%.*s", (int)m, p);
                const char* said = EdItemShown(ref);
                if (said != ref) strcpy_s(shown, sizeof(shown), said), skip = m;
            }
        } else if (*p == '\'' && file[0] && (strstr(say, "seçeneği") || strstr(say, "kartına") || strstr(say, "cevabı"))) {
            const char* end = strchr(p + 1, '\'');
            const size_t n = end ? (size_t)(end - p - 1) : 0;
            wchar_t path[1024];
            if (!read && n && n < 48) read = MagEditorAssetPath(file, path, 1024) && EdRead(path, text, sizeof(text));
            for (const char* line = read && n && n < 48 ? text : NULL; line && *line && !skip; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL) {
                // node|anahtar|sonraki|metin   choice|kart|anahtar|metin|...   alt|kart|anahtar|kez|kosul|metin
                const int kind = !strncmp(line, "node|", 5) ? 0 : !strncmp(line, "choice|", 7) ? 1 : !strncmp(line, "alt|", 4) ? 2 : -1;
                const char* field[6] = {line};
                int fields = 1;
                for (const char* c = line; kind >= 0 && *c && *c != '\n' && fields < 6; ++c)
                    if (*c == '|') field[fields++] = c + 1;
                const int key = kind ? 2 : 1, words = kind == 2 ? 5 : 3;
                if (kind < 0 || fields <= words || strncmp(field[key], p + 1, n) || field[key][n] != '|') continue;
                const char* value = field[words];
                char raw[256];
                snprintf(raw, sizeof(raw), "%.*s", (int)strcspn(value, "|\r\n"), value);
                for (char* b = raw; *b == '{' && strchr(b, '}'); b = raw) memmove(raw, strchr(raw, '}') + 1, strlen(strchr(raw, '}'))); // {mutlu}
                MagTextCut(shown, sizeof(shown), raw);
                if (shown[0]) skip = n + 2;
            }
        }
        if (skip) {
            const int n = snprintf(out + at, sizeof(out) - at, "“%s”", shown);
            if (n < 0 || at + (size_t)n >= sizeof(out)) return;
            at += (size_t)n, p += skip;
        } else
            out[at++] = *p++;
    }
    out[at] = 0;
    if (at < cap) strcpy_s(say, cap, out);
}
static const char* EdExplained(const char* message) { // kisa omurlu (cizim)
    static char out[4][520];
    static int at;
    at = (at + 1) & 3;
    (void)EdExplainSay(message, out[at], sizeof(out[at]));
    return out[at];
}
