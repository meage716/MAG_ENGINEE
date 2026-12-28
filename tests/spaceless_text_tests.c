// Bosluksuz yazilan diller (Eksikler 19): Japonca ve Cince satirlar harf arasindan bolunur, kapanis isaretleri ve kucuk kana
// satir basina, acilis isaretleri satir sonuna gelmez; boslukla yazilan dillerin duzeni degismez; konusma, ekran yazisi ve
// belge ayni kurali kullanir; harf tablosu binlerce farkli harfle tasmaz. Bilgisayarda Japonca yazi tipi varsa kare de cizilir.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagLanguageError(),MagFontError());return 1;}}while(0)
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 1280 * 4};
static MnLayout layout;
static u32 Letter(const char* text, int i) {
    size_t used;
    return MagUTF8(text + layout.glyph[i].byte, layout.glyph[i].len, &used);
}
static bool Rules(const char* text, int font, int width) { // satir genisligi ve yasakli bas/son
    if (!MnLayoutTextPx(text, NULL, font, width, 0, &layout)) return false;
    for (int i = 0; i < layout.count; ++i) {
        const u32 c = Letter(text, i);
        if (layout.glyph[i].hidden) continue;
        if (layout.glyph[i].x + MagFontAdvance(font, 0, c) > width + 1) return fprintf(stderr, "tasti: %d\n", i), false;
        const bool first = layout.glyph[i].col == 0 && layout.glyph[i].line > 0, last = i + 1 < layout.count && layout.glyph[i + 1].line > layout.glyph[i].line;
        if (first && (c == 0x3002 || c == 0x3001 || c == 0x300D || c == 0x3063 || c == 0x30FC || c == 0x30C3)) return fprintf(stderr, "satir basi U+%04X\n", c), false;
        if (last && c == 0x300C) return fprintf(stderr, "satir sonu acilis\n"), false;
    }
    return true;
}
int main(void) {
    int checks = 0;
    const char* ja = "霧の街で、彼女は「鍵を失くした」と言った。ちょっと待って、エレベーターの音がする。誰もいないはずの屋敷に、足音が響いている。";
    // 1) Kural: harf arasi evet; 。 onune ve 「 arkasina hayir; Latin harfleri arasindan hayir.
    CHECK(MagCanBreak(0x9727, 0x306E) && !MagCanBreak(0x8A00, 0x3002) && !MagCanBreak(0x300C, 0x9375) && !MagCanBreak('a', 'b') && !MagCanBreak(0x2026, 0x2026));
    CHECK(MagCanBreak('A', 0x9727) && !MagCanBreak(0x9727, '.') && !MagCanBreak(0x9727, ' ') && !MagCanBreak(0, 0x9727));
    // 2) Her genislikte kurallar tutar ve hicbir harf kaybolmaz.
    for (int width = 72; width <= 720; width += 12) {
        CHECK(Rules(ja, 0, width));
        int shown = 0;
        for (int i = 0; i < layout.count; ++i) shown += !layout.glyph[i].hidden;
        CHECK(shown == layout.count);
        for (int i = 1; i < layout.count; ++i) CHECK(layout.glyph[i].line >= layout.glyph[i - 1].line);
        // satirlar dolu: sonuncu haric her satirda en cok 3 harflik bosluk (yasaklar yuzunden geri alinan harfler)
        for (int l = 0; l + 1 < layout.lines; ++l) {
            int most = 0;
            for (int i = 0; i < layout.count; ++i)
                if (layout.glyph[i].line == l) most = max(most, layout.glyph[i].col + 1);
            CHECK(most * 12 >= width / 12 * 12 - 36);
        }
    }
    // 3) Karisik yazi: Latin sozcuk bolunmez, bosluk satir basinda gorunmez. Turkce duzen eskisi gibi yalniz bosluktan.
    CHECK(Rules("彼女の名前はKateです。 Blackthornという家に住む。", 0, 120));
    for (int i = 1; i < layout.count; ++i) {
        const char* text = "彼女の名前はKateです。 Blackthornという家に住む。";
        if (Letter(text, i - 1) == 'K' && Letter(text, i) == 'a') CHECK(layout.glyph[i].line == layout.glyph[i - 1].line);
    }
    {
        const char* tr = "Kapının arkasında bir ses var, dikkatli ol.";
        CHECK(MnLayoutTextPx(tr, NULL, 0, 120, 0, &layout));
        for (int i = 1; i < layout.count; ++i)
            if (layout.glyph[i].line > layout.glyph[i - 1].line) CHECK(Letter(tr, i - 1) == ' ' || Letter(tr, i) == ' ');
    }
    // 4) Ekran yazisi ve belge (MagWrapText): ayni kurallar, bosluk eklenmez.
    {
        static char rows[32][MAG_WRAP_ROW];
        char joined[600] = "";
        const int n = MagWrapText(0, ja, 240, rows, 32);
        CHECK(n >= 3);
        for (int i = 0; i < n; ++i) {
            size_t used;
            const u32 c = MagUTF8(rows[i], strlen(rows[i]), &used);
            CHECK(c != 0x3002 && c != 0x3001 && c != 0x300D && TextMeasure(0, rows[i]) <= 240);
            strcat_s(joined, sizeof(joined), rows[i]);
        }
        CHECK(!strcmp(joined, ja));
        CHECK(MagWrapText(0, "bir iki uc", 1000, rows, 32) == 1 && !strcmp(rows[0], "bir iki uc"));
        CHECK(MagWrapText(0, "鍵 と 扉", 1000, rows, 32) == 1 && !strcmp(rows[0], "鍵 と 扉"));
        CHECK(MagWrapText(0, "Kate鍵", 1000, rows, 32) == 1 && !strcmp(rows[0], "Kate鍵"));
    }
    // 5) Oyunda: Japonca ceviriyle konusma; bilgisayarda yazi tipi varsa onunla cizilir (projeye kopyalanir, indirilmez).
    wchar_t base[1024], folder[1100], manifest[1200], path[1200];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(folder, 1100, L"%lsmag-spaceless-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
    swprintf_s(folder, 1100, L"%lsmag-spaceless-%lu\\oyun", base, GetCurrentProcessId());
    CHECK(EdNewProject(folder, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", folder);
    CHECK(EdOpenProject(manifest) && EdNewContent(MAG_CONTENT_CHARACTER, "kate") >= 0);
    CHECK(EdRegisterContent(MAG_CONTENT_DIALOGUE, "dialogue.sis", "story/sis.mag",
                            "MAG_DIALOGUE 1\nid|0\nspeaker|@character.kate\nentry|n1\nnode|n1|end|Sisli sokakta anahtarını kaybettiğini söyledi.\n", NULL) >= 0);
    CHECK(EdNewLanguage("ja") >= 0 && MagEditorAssetPath("lang/ja.tsv", path, 1200));
    {
        static char table[2048];
        snprintf(table, sizeof(table), "character.kate/name\tケイト\ndialogue.sis/n1\t%s\n", ja);
        CHECK(EdWriteText(path, table));
    }
    CHECK(EdSetSettingKey("language", "ja"));
    const wchar_t* system_font = L"C:\\Windows\\Fonts\\msgothic.ttc";
    bool drawn = GetFileAttributesW(system_font) != INVALID_FILE_ATTRIBUTES;
    if (drawn) {
        const int font = EdImportFontFile(system_font, 24);
        if (font >= 0) {
            char ref[80];
            snprintf(ref, sizeof(ref), "@%s", ed.project.entries[font].id);
            CHECK(EdSetDefaultFont(ref));
        } else {
            fprintf(stderr, "yazi tipi alinamadi: %s\n", ed.error);
            drawn = false;
        }
    }
    CHECK(EdPlay(1280, 720) && Engine_Start(1280, 720) && Talk(0));
    for (int i = 0; i < 400; ++i) CHECK(Engine_Step(NULL));
    CHECK(Engine_Draw(&buffer));
    {
        MagPresentSource s;
        CHECK(MagPresentCurrent(&s) && !strncmp(s.text, ja, 12) && !strcmp(MnCharacterName(s.who), "ケイト"));
        CHECK(Rules(s.text, s.font, s.width) && (!drawn || layout.lines >= 2));
        for (int i = 0; i < 1280 * 720; ++i) pixels[i] |= 0xFF000000u;
        CHECK(AseSavePng(L"build\\japonca-konusma.png", pixels, 1280, 720));
    }
    // 6) Harf tablosu: 6000 farkli harf cizilir, tablo tasmaz; bastaki harf yine ayni cikar.
    if (drawn) {
        MagPresentSource s;
        CHECK(MagPresentCurrent(&s) && s.font > 0);
        MagFont* f = &mag_fonts[s.font];
        const MagFontGlyph* g = MagFontGlyphOf(f, 0x9727, 24);
        const int w = g->w, h = g->h;
        u8* keep = malloc((size_t)w * h);
        CHECK(keep && w > 0 && h > 0);
        memcpy(keep, g->alpha, (size_t)w * h);
        const uint64_t t0 = GetTickCount64();
        for (u32 c = 0x4E00; c < 0x4E00 + 6000; ++c) (void)MagFontGlyphOf(f, c, 24);
        fprintf(stderr, "6000 harf %llu ms, tabloda %d\n", GetTickCount64() - t0, f->cached);
        CHECK(f->cached > 0 && f->cached < MAG_FONT_CACHE);
        g = MagFontGlyphOf(f, 0x9727, 24);
        CHECK(g->w == w && g->h == h && !memcmp(keep, g->alpha, (size_t)w * h));
        free(keep);
    }
    EdStop();
    printf("PASS: %d checks; Japanese and Chinese wrap between letters with line start/end rules in talk, screens and documents; spaced languages unchanged; glyph table holds thousands of letters%s\n", checks,
           drawn ? "; drawn with a system font" : "");
    return 0;
}
