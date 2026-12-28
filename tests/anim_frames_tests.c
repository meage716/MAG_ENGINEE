// Animator 2 (28.4), model: kare islemleri (cogalt, bos ekle, sil, tasi, ters cevir, geri donus, kopyala/yapistir) sayfa ile
// kareye bagli kayitlari birlikte tasir; ortak hucre, yer bulma, sayfa buyumesi, geri al; Aseprite'tan yeniden alinca kare
// sirasi ve katman pozlari korunur; katman pozlama tam piksel, kendiliginden poz yok.
#include "../src/editor/editor_runtime.h"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError());return 1;}}while(0)
enum { W = 8, H = 10 };
static wchar_t root[1100];
static char text[EX_BYTES], before[EX_BYTES];
static bool Put(const char* file, const char* body) {
    wchar_t path[1300];
    swprintf_s(path, 1300, L"%ls\\%hs", root, file);
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    size_t n = strlen(body);
    bool ok = fwrite(body, 1, n, f) == n;
    return !fclose(f) && ok;
}
static bool Load(const char* file) {
    wchar_t path[1300];
    swprintf_s(path, 1300, L"%ls\\%hs", root, file);
    return EdRead(path, text, sizeof(text));
}
static bool Has(const char* line) {
    char needle[200];
    snprintf(needle, sizeof(needle), "\n%s\n", line);
    return strstr(text, needle) != NULL;
}
static u32 Tone(int row, int col) { return 0xFF000000u | (u32)(row * 8 + 5) << 16 | (u32)(col * 8 + 5) << 8 | 0x40; }
// Hucrenin rengi: 0 bos; hucre tek renkli degilse 1.
static u32 Cell(const char* sheet, int row, int col) {
    const MagImage* m = MagImageAt(MagLoadImage(sheet));
    if (!m || (col + 1) * W > m->width || (row + 1) * H > m->height) return 2;
    u32 first = m->pixels[row * H * m->width + col * W];
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            if (m->pixels[(row * H + y) * m->width + col * W + x] != first) return 1;
    return first;
}
static u32 Disk(const char* file, int row, int col) { // diskteki PNG
    wchar_t path[1300];
    MagImage m = {0};
    swprintf_s(path, 1300, L"%ls\\%hs", root, file);
    if (!EdLoadPng(path, &m)) return 3;
    u32 c = (col + 1) * W <= m.width && (row + 1) * H <= m.height ? m.pixels[(row * H + 1) * m.width + col * W + 1] : 2;
    free(m.pixels);
    return c;
}
// Klibin kare sirasi: beklenen eski sutunlar (-1 bos).
static bool Order(int anim, const char* clip, const int* want, int n, int base_row, int base_col) {
    static MagAnimSet set;
    static char body[EX_BYTES];
    char sheet[256];
    if (!EdAnimText(anim, body, sizeof(body)) || !MagParseAnim(body, &set, sheet)) return false;
    int c = MagAnimClipByName(&set, clip);
    if (c < 0) return false;
    const MagAnimClip* k = EdCheckClip(&set, c);
    if (k->count != n) return fprintf(stderr, "kare %d\n", k->count), false;
    for (int r = 0; r < MagClipRows(&set, k); ++r)
        for (int i = 0; i < n; ++i) {
            u32 now = Cell(sheet, k->row + r, k->column + i), need = want[i] < 0 ? 0 : Tone(base_row + r, base_col + want[i]);
            if (now != need) return fprintf(stderr, "satir %d kare %d: %08X yerine %08X\n", r, i, need, now), false;
        }
    return true;
}
// Kareler metin olarak: "0 1 1 x 3".
static bool OrderText(int anim, const char* clip, int row, int col, const char* list) {
    int want[64], n = 0;
    for (const char* p = list; *p; ++p)
        if (*p == 'x') want[n++] = -1;
        else if (*p >= '0' && *p <= '9') want[n++] = *p - '0';
    return Order(anim, clip, want, n, row, col);
}
#define ORDER(clip, row, col, list) OrderText(anim, clip, row, col, list)
static bool SavePng(const char* name, const u32* px, int w, int h) {
    wchar_t path[1300];
    swprintf_s(path, 1300, L"%ls\\%hs", root, name);
    return AseSavePng(path, px, w, h);
}
static const char* anim_text = "MAG_ANIM 1\nsheet @image.kisi 8 10\n# not\nclip idle 0 0 2 4 loop\nclip walk 4 0 4 8 loop\nclip attack 8 0 5 12 once\nattack_frames 2 1\n"
                               "clip el_salla 0 6 3 6 loop rows=1\nclip kopya 4 1 2 5 once rows=4\nevent walk 0 0\nevent walk 2 1\ntime walk 1 200\npoint hand walk down 3 5 6\n"
                               "point pivot walk left 1 4 9\ncue walk 2 sound @sound.x at feet\ngrip down 3 2 4\ncombo attack hit=3 active=1\n";
int main(void) {
    int checks = 0;
    wchar_t base[1024], manifest[1300], path[1300];
    CHECK(GetTempPathW(1024, base) > 0);
    swprintf_s(root, 1100, L"%lsmag-kare-%lu", base, GetCurrentProcessId());
    CHECK(CreateDirectoryW(root, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", root));
    const wchar_t* dirs[3] = {L"rooms", L"sprites", L"animations"};
    for (int i = 0; i < 3; ++i) {
        swprintf_s(path, 1300, L"%ls\\%ls", root, dirs[i]);
        CHECK(CreateDirectoryW(path, NULL));
    }
    static u32 px[12 * W * 13 * H];
    for (int y = 0; y < 12 * H; ++y)
        for (int x = 0; x < 9 * W; ++x) {
            int r = y / H, c = x / W;
            bool used = (r < 4 && c < 2) || (r >= 4 && r < 8 && c < 4) || (r >= 8 && c < 5) || (r == 0 && c >= 6);
            px[y * 9 * W + x] = used ? Tone(r, c) : 0;
        }
    CHECK(SavePng("sprites/kisi.png", px, 9 * W, 12 * H));
    CHECK(Put("project.mag", "MAG_PROJECT 1\nroom room.a rooms/a.mag\nimage image.kisi sprites/kisi.png\nanimation anim.kisi animations/kisi.animag\n"));
    CHECK(Put("rooms/a.mag", "MAG_LAYOUT 1\nwalls\nroom 800 600 223344 100 300\n") && Put("animations/kisi.animag", anim_text));
    swprintf_s(manifest, 1300, L"%ls\\project.mag", root);
    CHECK(EdOpenProject(manifest));
    int anim = EdFindAsset("@anim.kisi");
    CHECK(anim >= 0 && ORDER("walk", 4, 0, "0 1 2 3") && ORDER("el_salla", 0, 6, "0 1 2"));

    // --- Cogalt: iki hucre 'kopya' klibiyle ortak, yurume kendi kopyasini alir; oteki klip ve kareleri oldugu gibi.
    CHECK(EdFramesDuplicate(anim, "walk", 1, 1));
    CHECK(ORDER("walk", 4, 0, "0 1 1 2 3") && ORDER("kopya", 4, 1, "0 1") && ORDER("idle", 0, 0, "0 1") && ORDER("attack", 8, 0, "0 1 2 3 4"));
    CHECK(Load("animations/kisi.animag") && Has("event walk 0 0") && Has("event walk 3 1") && !Has("event walk 2 1"));
    CHECK(Has("time walk 1 200") && Has("time walk 2 200") && Has("point hand walk down 4 5 6") && Has("point pivot walk left 1 4 9") && Has("point pivot walk left 2 4 9"));
    CHECK(Has("cue walk 3 sound @sound.x at feet") && Has("# not") && Has("clip kopya 4 1 2 5 once rows=4"));
    CHECK(Disk("sprites/kisi.png", 4, 0) == Tone(4, 0)); // ortak eski hucreler durur
    // Tek geri al: sayfa ve kayitlar birlikte.
    EdJournalBreak();
    CHECK(EdUndoAll(false) && Load("animations/kisi.animag") && !strcmp(text, anim_text));
    CHECK(ORDER("walk", 4, 0, "0 1 2 3") && EdUndoAll(true) && ORDER("walk", 4, 0, "0 1 1 2 3") && EdUndoAll(false));

    // --- Sil, bos ekle, tasi: saldiri (hazirlik/etkin/toparlanma, tutma noktasi, vurus karesi).
    CHECK(EdFramesDelete(anim, "attack", 0, 1) && ORDER("attack", 8, 0, "1 2 3 4"));
    CHECK(Load("animations/kisi.animag") && Has("attack_frames 1 1") && Has("grip down 2 2 4") && strstr(text, "combo attack hit=2 active=1"));
    CHECK(Cell("sprites/kisi.png", 8, 4) == 0); // bosalan hucre
    CHECK(EdFramesBlank(anim, "attack", 1) && ORDER("attack", 8, 0, "1 x 2 3 4") && Load("animations/kisi.animag") && Has("attack_frames 2 1") && Has("grip down 3 2 4"));
    CHECK(EdFramesMove(anim, "attack", 1, 1, 4) && ORDER("attack", 8, 0, "1 2 3 4 x") && Load("animations/kisi.animag") && Has("grip down 2 2 4"));
    CHECK(EdFramesReverse(anim, "attack", 0, 4) && ORDER("attack", 8, 0, "4 3 2 1 x") && Load("animations/kisi.animag") && Has("grip down 1 2 4"));
    // Hazirlik karesi kalmadi: evreler yazilmaz, klip yine gecerli.
    CHECK(EdFramesDelete(anim, "idle", 0, 1) && ORDER("idle", 0, 0, "1") && !EdFramesDelete(anim, "idle", 0, 1) && strstr(ed.error, "en az bir kare"));
    CHECK(!EdFramesDelete(anim, "yok", 0, 1) && !EdFramesDuplicate(anim, "attack", 9, 1));

    // --- Geri donus, tek satirli klip; yanindaki klip doluysa bos yere tasinir, sayfa gerekiyorsa buyur.
    CHECK(EdFramesPingPong(anim, "el_salla") && ORDER("el_salla", 0, 6, "0 1 2 1") && ORDER("attack", 8, 0, "4 3 2 1 x"));
    for (int i = 0; i < 3; ++i) CHECK(EdFramesDuplicate(anim, "attack", 0, 5 << i)); // 10, 20, 40 kare
    CHECK(EdFramesCount(anim, "attack") == 40);
    CHECK(!EdFramesDuplicate(anim, "attack", 0, 40) && strstr(ed.error, "64 kare"));
    CHECK(EdFramesDelete(anim, "attack", 5, 35) && ORDER("attack", 8, 0, "4 3 2 1 x") && ORDER("kopya", 4, 1, "0 1") && ORDER("walk", 4, 0, "0 1 2 3"));

    // --- Kopyala / yapistir: klipler arasi, kayitlariyla (ayak sesi haric), farkli satir sayisi; baska boydaki animasyon reddeder.
    CHECK(EdFramesCopy(anim, "walk", 1, 2) && ed_frame_board.count == 2 && ed_frame_board.rows == 4);
    CHECK(EdFramesPaste(anim, "idle", 1) && EdFramesCount(anim, "idle") == 3);
    CHECK(Load("animations/kisi.animag") && Has("time idle 1 200") && Has("point pivot idle left 1 4 9") && !strstr(text, "event idle") && !strstr(text, "cue idle"));
    {
        static MagAnimSet set;
        char sheet[256];
        CHECK(MagParseAnim(text, &set, sheet));
        const MagAnimClip* k = &set.clips[MAG_ANIM_IDLE];
        CHECK(Cell(sheet, k->row, k->column) == Tone(0, 1) && Cell(sheet, k->row + 2, k->column + 1) == Tone(6, 1) && Cell(sheet, k->row + 3, k->column + 2) == Tone(7, 2));
        CHECK(EdFramesPaste(anim, "el_salla", 0) && Load("animations/kisi.animag") && MagParseAnim(text, &set, sheet));
        k = EdCheckClip(&set, MagAnimClipByName(&set, "el_salla"));
        CHECK(k->count == 6 && Cell(sheet, k->row, k->column) == Tone(4, 1));
    }
    static u32 other[16 * 16 * 2];
    for (int i = 0; i < 16 * 16 * 2; ++i) other[i] = 0xFF102030u;
    CHECK(SavePng("sprites/buyuk.png", other, 32, 16));
    CHECK(Put("animations/buyuk.animag", "MAG_ANIM 1\nsheet @image.buyuk 16 16\ndirections 1\nclip idle 0 0 2 4 loop\n"));
    CHECK(Put("project.mag", "MAG_PROJECT 1\nroom room.a rooms/a.mag\nimage image.kisi sprites/kisi.png\nanimation anim.kisi animations/kisi.animag\nimage image.buyuk sprites/buyuk.png\nanimation anim.buyuk animations/buyuk.animag\n"));
    CHECK(EdOpenProject(manifest));
    int big = EdFindAsset("@anim.buyuk");
    anim = EdFindAsset("@anim.kisi");
    CHECK(big >= 0 && !EdFramesPaste(big, "idle", 0) && strstr(ed.error, "başka boyda") && EdFramesDuplicate(big, "idle", 0, 2) && EdFramesCount(big, "idle") == 4);
    CHECK(MagImageAt(MagLoadImage("sprites/buyuk.png"))->width == 64);

    // --- PNG'den kareye cizim ve kareyi PNG'ye yazma.
    static u32 small_px[4 * 4];
    for (int i = 0; i < 16; ++i) small_px[i] = 0xFFFF8800u;
    CHECK(SavePng("kucuk.png", small_px, 4, 4));
    swprintf_s(path, 1300, L"%ls\\kucuk.png", root);
    CHECK(EdFramePng(anim, "walk", 1, 0, path));
    {
        static MagAnimSet set;
        char sheet[256];
        CHECK(Load("animations/kisi.animag") && MagParseAnim(text, &set, sheet));
        const MagAnimClip* k = &set.clips[MAG_ANIM_WALK];
        const MagImage* m = MagImageAt(MagLoadImage(sheet));
        const u32* cell = m->pixels + (k->row + 1) * H * m->width + k->column * W;
        CHECK(cell[0] == 0 && cell[(H - 1) * m->width + 2] == 0xFFFF8800u && cell[(H - 4) * m->width + 5] == 0xFFFF8800u && !cell[(H - 5) * m->width + 3]);
        wchar_t out[1300];
        MagImage saved = {0};
        swprintf_s(out, 1300, L"%ls\\kare.png", root);
        CHECK(EdFrameSavePng(anim, "walk", 1, 0, out) && EdLoadPng(out, &saved) && saved.width == W && saved.height == H && saved.pixels[(H - 1) * W + 2] == 0xFFFF8800u);
        free(saved.pixels);
        swprintf_s(out, 1300, L"%ls\\sprites\\kisi.png", root);
        CHECK(!EdFramePng(anim, "walk", 1, 0, out) && strstr(ed.error, "büyük"));
    }

    // --- Katman pozlama: kare cizimi altta, ustune iki PNG katman; tam piksel, yalniz istenen karede.
    {
        static MagAnimSet set;
        char sheet[256];
        CHECK(Load("animations/kisi.animag") && MagParseAnim(text, &set, sheet));
        static u32 hat[3 * 2];
        for (int i = 0; i < 6; ++i) hat[i] = i % 3 ? 0xFF0000FFu : 0xFF00FF00u; // sol sutun yesil
        CHECK(SavePng("sapka.png", hat, 3, 2));
        wchar_t one[1300];
        swprintf_s(one, 1300, L"%ls\\sapka.png", root);
        const wchar_t* list[1] = {one};
        CHECK(!EdPoseOpen(anim, &set, MAG_ANIM_WALK, 0, sheet));
        CHECK(EdPoseAddPng(anim, &set, MAG_ANIM_WALK, 0, sheet, list, 1) && ed_pose.count == 2 && ed_pose.frames == 4);
        const MagAnimClip k = set.clips[MAG_ANIM_WALK];
        const MagImage* m = MagImageAt(MagLoadImage(sheet));
#define AT(f, x, y) m->pixels[(k.row * H + (y)) * m->width + (k.column + (f)) * W + (x)]
        CHECK(AT(0, 2, 8) == 0xFF00FF00u && AT(0, 3, 9) == 0xFF0000FFu && AT(3, 2, 8) == 0xFF00FF00u && AT(0, 0, 0) == Tone(4, 0) && AT(2, 0, 0) == Tone(4, 2));
        // Yalniz 1. kare: 1 sola 6 yukari; aynala; gizle. Oteki kareler ayni kalir.
        ed_pose.pose[1][1] = (EdPose){-1, -6, 0, false, false};
        CHECK(EdPoseCommit(false));
        m = MagImageAt(MagLoadImage(sheet));
        CHECK(AT(1, 1, 2) == 0xFF00FF00u && AT(1, 3, 3) == 0xFF0000FFu && AT(1, 2, 8) == Tone(4, 1) && AT(0, 2, 8) == 0xFF00FF00u && AT(2, 2, 8) == 0xFF00FF00u);
        ed_pose.pose[1][1].flip = true, ed_pose.pose[2][1].hide = true;
        CHECK(EdPoseCommit(false));
        m = MagImageAt(MagLoadImage(sheet));
        CHECK(AT(1, 1, 2) == 0xFF0000FFu && AT(1, 3, 2) == 0xFF00FF00u && AT(2, 2, 8) == Tone(4, 2));
        CHECK(EdPoseHit(&ed_pose, 1, 3, 2) == 1 && EdPoseHit(&ed_pose, 1, 6, 6) == 0 && EdPoseHit(&ed_pose, 2, 2, 8) == 0);
        CHECK((Disk("sprites/kisi.png", k.row, k.column) & 0xFFFFFF) == (Tone(4, 0) & 0xFFFFFF)); // kucuk sayfa hemen basilir
        // Buyuk sayfada (esik 0) islem yalniz bellekte gorunur; Kaydet basar.
        ed_pose_auto = 0;
        ed_pose.pose[0][1].hide = true;
        CHECK(EdPoseCommit(false) && ed_pose_dirty);
        m = MagImageAt(MagLoadImage(sheet));
        CHECK(AT(0, 2, 8) == Tone(4, 0) && EdPoseFlush() && !ed_pose_dirty);
        ed_pose_auto = 8 * 1024 * 1024;
        // Kapatip acinca ayni pozlar; geri al poz dosyasini da geri getirir.
        EdPoseClose();
        CHECK(EdPoseOpen(anim, &set, MAG_ANIM_WALK, 0, sheet) && ed_pose.count == 2 && ed_pose.pose[1][1].x == -1 && ed_pose.pose[1][1].y == -6 && ed_pose.pose[1][1].flip && ed_pose.pose[2][1].hide);
        CHECK(!strcmp(ed_pose.layer[0].name, "Kare çizimi") && !strcmp(ed_pose.layer[1].name, "sapka"));
        // Kare islemi pozlari da tasir: 1. kare silinince 2.'nin pozu 1.'ye gelir; bos kare bos kalir.
        CHECK(EdFramesDelete(anim, "walk", 0, 1) && EdFramesBlank(anim, "walk", 3) && Load("animations/kisi.animag") && MagParseAnim(text, &set, sheet));
        CHECK(EdPoseOpen(anim, &set, MAG_ANIM_WALK, 0, sheet) && ed_pose.frames == 4 && ed_pose.pose[0][1].y == -6 && ed_pose.pose[1][1].hide && ed_pose.pose[3][0].hide && ed_pose.pose[3][1].hide);
        // Baska kliptan yapistirilan kare ayri katman olur: gorunus degismez.
        CHECK(EdFramesCopy(anim, "attack", 0, 1) && EdFramesPaste(anim, "walk", 2) && Load("animations/kisi.animag") && MagParseAnim(text, &set, sheet));
        CHECK(EdPoseOpen(anim, &set, MAG_ANIM_WALK, 0, sheet) && ed_pose.frames == 5 && ed_pose.count == 3 && !ed_pose.pose[2][2].hide && ed_pose.pose[1][2].hide);
        CHECK(Cell(sheet, set.clips[MAG_ANIM_WALK].row, set.clips[MAG_ANIM_WALK].column + 2) == Tone(8, 4));
        // Katman sirasi, silme; pozlari kaldirinca sayfa oldugu gibi kalir.
        CHECK(EdPoseMoveLayer(1, 1) && !strcmp(ed_pose.layer[2].name, "sapka") && EdPoseMoveLayer(2, -1) && EdPoseDeleteLayer(1) && ed_pose.count == 2 && ed_pose.layer[1].first == ed_pose.layer[0].cels);
        u32 look = Cell(sheet, set.clips[MAG_ANIM_WALK].row, set.clips[MAG_ANIM_WALK].column);
        CHECK(look == Tone(4, 1) && EdPoseRemove() && !ed_pose.open && !EdPoseOpen(anim, &set, MAG_ANIM_WALK, 0, sheet) && Cell(sheet, set.clips[MAG_ANIM_WALK].row, set.clips[MAG_ANIM_WALK].column) == look);
#undef AT
    }

    // --- Aseprite: kare sirasi yeniden iceri almada yeni cizime uygulanir; elle eklenen kare ve kayit kalir.
    wchar_t v1[1024], v2[1024];
    CHECK(GetFullPathNameW(L"examples\\aseprite\\walker.aseprite", 1024, v1, NULL) && GetFullPathNameW(L"tests\\fixtures\\walker_v2.aseprite", 1024, v2, NULL));
    int walker = EdImportAseprite(v1, "walker");
    CHECK(walker >= 0 && Load("animations/walker.animag") && Has("clip walk 4 0 4 8 loop"));
    strcpy_s(before, sizeof(before), text);
    CHECK(EdFramesDuplicate(walker, "walk", 0, 1) && EdFramesBlank(walker, "walk", 5) && EdFramesDelete(walker, "walk", 2, 1) && EdFramesCount(walker, "walk") == 5);
    CHECK(Load(".editor/aseprite/anim.walker.frames.txt") && Has("clip walk walk 4 0 0 2 3 x"));
    CHECK(EdReimportAseprite(walker, v2));
    CHECK(Load("animations/walker.animag") && EdFramesCount(walker, "walk") == 7); // v2'de 6 kare: 0 0 2 3 x 4 5
    CHECK(Load(".editor/aseprite/anim.walker.frames.txt") && Has("clip walk walk 6 0 0 2 3 x 4 5"));
    {
        static MagAnimSet set;
        char sheet[256];
        CHECK(Load("animations/walker.animag") && MagParseAnim(text, &set, sheet));
        const MagAnimClip* k = &set.clips[MAG_ANIM_WALK];
        const MagImage* m = MagImageAt(MagLoadImage(sheet));
        bool same = true, empty = true;
        for (int y = 0; y < 24; ++y)
            for (int x = 0; x < 16; ++x) {
                const u32* row = m->pixels + (k->row * 24 + y) * m->width + k->column * 16;
                same = same && row[x] == row[16 + x], empty = empty && !row[4 * 16 + x];
            }
        CHECK(same && empty);
        // Ayni kaynakla bir daha: degisiklik yok. Klip adi degisince ve silinince sira dosyasi izler.
        CHECK(Load("animations/walker.animag"));
        strcpy_s(before, sizeof(before), text);
        CHECK(EdReimportAseprite(walker, NULL) && Load("animations/walker.animag") && !strcmp(text, before));
    }
    CHECK(EdAnimClipEdit(walker, "walk", "yavas", 0, -1) && Load(".editor/aseprite/anim.walker.frames.txt") && Has("clip yavas walk 6 0 0 2 3 x 4 5"));
    CHECK(EdReimportAseprite(walker, NULL) && EdFramesCount(walker, "yavas") == 7);
    CHECK(EdAnimClipEdit(walker, "yavas", NULL, 0, -1) && Load(".editor/aseprite/anim.walker.frames.txt") && !strstr(text, "yavas"));
    // Aseprite katmanlari: klibin etiketi bulunur, gizli katman kapali gelir; basilan kare Aseprite'in gosterdigiyle ayni.
    {
        static MagAnimSet set;
        char sheet[256];
        CHECK(Load("animations/walker.animag") && MagParseAnim(text, &set, sheet));
        const MagAnimClip k = set.clips[MAG_ANIM_ATTACK];
        const MagImage* m = MagImageAt(MagLoadImage(sheet));
        size_t bytes = (size_t)m->width * m->height * 4;
        u32* old = malloc(bytes);
        memcpy(old, m->pixels, bytes);
        CHECK(EdPoseAddAse(walker, &set, MAG_ANIM_ATTACK, 0, v2) && ed_pose.count >= 2 && ed_pose.frames == k.count);
        bool hidden = false;
        for (int l = 0; l < ed_pose.count; ++l) hidden |= ed_pose.layer[l].off;
        CHECK(hidden);
        m = MagImageAt(MagLoadImage(sheet));
        CHECK(!memcmp(old, m->pixels, bytes)); // hicbir sey kaymadi
        // El katmani kaydirilir; yeniden iceri alinca kaynak katmanlar ve pozlar yine basilir.
        for (int l = 0; l < ed_pose.count; ++l) ed_pose.pose[0][l].x = 2;
        CHECK(EdPoseCommit(false));
        m = MagImageAt(MagLoadImage(sheet));
        CHECK(memcmp(old, m->pixels, bytes));
        memcpy(old, m->pixels, bytes);
        int old_w = m->width, same = 0;
        CHECK(EdReimportAseprite(walker, NULL));
        m = MagImageAt(MagLoadImage(sheet));
        for (int y = 0; y < 4 * 24; ++y) // saldirinin dort yonu (sayfanin gerisi Aseprite'tan yeniden kurulur)
            same += !memcmp(old + (k.row * 24 + y) * old_w + k.column * 16, m->pixels + (k.row * 24 + y) * m->width + k.column * 16, (size_t)k.count * 16 * 4);
        CHECK(same == 4 * 24);
        free(old);
    }
    fprintf(stderr, "PASS: %d checks\n", checks);
    return 0;
}
