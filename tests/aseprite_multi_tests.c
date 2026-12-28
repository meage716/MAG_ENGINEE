// bir karakterin birden cok Aseprite dosyasi tek animasyon olur (Kate'in 6 dosyasi) ve tek dosya eski
// yerlesime (klip basina sabit 4/8 satir, 8192 siniri) sigmazsa sayfa sigdirilir. Klip basina satir: her yonde ayni 1,
// caprazlar yanin aynisi 4 (motor 'rows=' ile ayni satiri cizer); ozel kliplerde kare suresi, olay ve nokta (8 yon);
// ayni adli klip ikinci dosyada atlanir; tuval yuksekligi farkli dosya reddedilir, genisligi farkli dosya en genis hucrenin
// ortasina konur (noktalar da kayar); yeniden iceri alma butun dosyalari okur ve elle
// eklenen ozel klip satirlarini korur. Eski tek dosya yolu (rows yok) degismez. Fikstürler: tools/make_aseprite_multi.py.
#include "../src/editor/editor_runtime.h"
#include <shellapi.h>
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s / %s / %s\n",__LINE__,#x,ed.error,MagAnimationError(),ase_report);return 1;}}while(0)
static wchar_t root[1100];
static char text[EX_BYTES];
static bool Load(const char* file) {
    wchar_t path[1300];
    swprintf_s(path, 1300, L"%ls\\data\\%hs", root, file);
    return EdRead(path, text, sizeof(text));
}
static bool Save(const char* file) {
    wchar_t path[1300];
    swprintf_s(path, 1300, L"%ls\\data\\%hs", root, file);
    return EdWriteText(path, text);
}
static bool Has(const char* line) {
    char needle[200];
    snprintf(needle, sizeof(needle), "\n%s\n", line);
    return strstr(text, needle) != NULL;
}
static bool HasPrefix(const char* prefix) {
    char needle[200];
    snprintf(needle, sizeof(needle), "\n%s", prefix);
    return strstr(text, needle) != NULL;
}
// Sayfadaki hucrenin isareti (sol ust piksel): R = dosya*40+10, G = dosyadaki kare.
static bool Mark(int col, int row, int fw, int fh, int file_id, int frame) {
    u32 c = ase_sheet[(size_t)row * fh * ase_sheet_w + (size_t)col * fw];
    return ((c >> 16) & 255) == (u32)(file_id * 40 + 10) && ((c >> 8) & 255) == (u32)frame && (c & 255) == 77;
}
int main(void) {
    int checks = 0;
    wchar_t base[1024], manifest[1200], move[1024], whip[1024], tiny[1024], big[1024], walker[1024], wide[1024];
    static wchar_t src[4096];
    CHECK(GetTempPathW(1024, base) > 0);
    CHECK(GetFullPathNameW(L"tests\\fixtures\\multi_move.aseprite", 1024, move, NULL) &&
          GetFullPathNameW(L"tests\\fixtures\\multi_whip.aseprite", 1024, whip, NULL) &&
          GetFullPathNameW(L"tests\\fixtures\\multi_small.aseprite", 1024, tiny, NULL) &&
          GetFullPathNameW(L"tests\\fixtures\\multi_big.aseprite", 1024, big, NULL) &&
          GetFullPathNameW(L"tests\\fixtures\\multi_wide.aseprite", 1024, wide, NULL) &&
          GetFullPathNameW(L"tests\\fixtures\\walker_v2.aseprite", 1024, walker, NULL));
    swprintf_s(root, 1100, L"%lsmag-asemulti-%lu", base, GetCurrentProcessId());
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", base));
    CHECK(EdNewProject(root, false));
    swprintf_s(manifest, 1200, L"%ls\\data\\project.mag", root);
    CHECK(EdOpenProject(manifest));
    // 1) Iki dosya tek animasyon.
    swprintf_s(src, 4096, L"%ls|%ls", move, whip);
    int anim = EdImportAseprite(src, "kate");
    CHECK(anim >= 0 && strstr(ase_report, "2 dosya") && strstr(ase_report, "iki dosyada"));
    CHECK(Load("animations/kate.animag"));
    CHECK(Has("directions 8") && Has("sheet @image.kate 32 48"));
    CHECK(HasPrefix("clip idle ") && HasPrefix("clip walk ") && HasPrefix("clip hurt ") && HasPrefix("clip kamci ") && HasPrefix("clip tek "));
    {char* w = strstr(text, "\nclip walk "); CHECK(w && strstr(w, " rows=4\n") && strstr(w, " rows=4\n") < strchr(w + 1, '\n') + 1);}
    {char* w = strstr(text, "\nclip tek "); CHECK(w && strstr(w, " rows=1\n") && strstr(w, " rows=1\n") < strchr(w + 1, '\n') + 1);}
    {char* w = strstr(text, "\nclip kamci "); char* e = strchr(w + 1, '\n'); CHECK(w && e && !memchr(w, '=', (size_t)(e - w)));} // 8 satir
    {char* w = strstr(text, "\nclip hurt "); CHECK(w && strstr(w, " rows=4\n") && strstr(w, " rows=4\n") < strchr(w + 1, '\n') + 1);}
    CHECK(Has("time kamci 0 55") && Has("time kamci 2 55"));             // ozel klipte kare suresi (55 ms != 1000/18)
    CHECK(Has("point hand kamci downleft 0 3 14") && Has("point hand kamci downleft 2 5 14")); // ozel klip, capraz
    CHECK(Has("point hand idle down 0 3 10") && Has("point hand idle upright 1 4 17"));
    CHECK(strstr(text, "clip idle ") && strstr(strstr(text, "clip idle "), " 2 ") != NULL); // idle ilk dosyadan (2 kare)
    // 2) Motor: yukler, satirlar ve isaretler.
    MagDataSession(false);
    int set = MagLoadAnim("animations/kate.animag");
    CHECK(set >= 0);
    MagAnimSet* s = &mag_anim_sets[set];
    int kamci = MagAnimClipByName(s, "kamci"), tek = MagAnimClipByName(s, "tek");
    CHECK(kamci >= MAG_ANIM_COUNT && tek >= MAG_ANIM_COUNT && s->directions == 8 && s->xpoint_count > 0);
    const MagAnimClip *k = MagAnimClipAt(s, kamci), *t = MagAnimClipAt(s, tek), *walk = &s->clips[MAG_ANIM_WALK], *hurt = &s->clips[MAG_ANIM_HURT];
    CHECK(MagClipRows(s, k) == 8 && MagClipRows(s, t) == 1 && MagClipRows(s, walk) == 4 && MagClipRows(s, hurt) == 4);
    CHECK(MagClipRow(s, t, 3) == t->row && MagClipRow(s, t, 6) == t->row);           // tek satir: hep ilk satir
    CHECK(MagClipRow(s, walk, 5) == walk->row + 2 && MagClipRow(s, walk, 4) == walk->row + 1 && MagClipRow(s, walk, 3) == walk->row + 3);
    CHECK(MagClipRow(s, k, 6) == k->row + 6);
    // Sayfadaki kareler: kamci (dosya 2) yon d kare i = dosyadaki d*3+i; walk (dosya 1) idle 16 karesinden sonra.
    for (int d = 0; d < 8; ++d)
        for (int i = 0; i < 3; ++i) CHECK(Mark(k->column + i, k->row + d, 32, 48, 2, d * 3 + i));
    for (int d = 0; d < 4; ++d)
        for (int i = 0; i < 2; ++i) CHECK(Mark(walk->column + i, walk->row + d, 32, 48, 1, 16 + d * 2 + i));
    CHECK(Mark(t->column + 1, t->row, 32, 48, 2, 24 + 1));
    // Noktalar: ozel klibin kendi noktasi (o kare, yoksa ilk kare); tek'in karelerinde kamcinin son anahtari surer.
    {const MagAnimPoint* p = MagAnimPointAt(s, MAG_POINT_HAND, kamci, 4, 2); CHECK(p && p->x == 5 && p->y == 14);
     p = MagAnimPointAt(s, MAG_POINT_HAND, kamci, 1, 7); CHECK(p && p->x == 3 && p->y == 11); // kare yok: ilk kare
     p = MagAnimPointAt(s, MAG_POINT_HAND, tek, 0, 0); CHECK(p && p->x == 5 && p->y == 17);} // Aseprite: anahtar bir sonrakine dek gecerli
    // 3) Yeniden iceri alma: butun dosyalar okunur; elle eklenen ozel klip olayi ve suresi korunur.
    CHECK(Load("animations/kate.animag"));
    strcat_s(text, sizeof(text), "event kamci 1 0\n");
    {char* line = strstr(text, "\ntime kamci 1 55\n"); CHECK(line); memcpy(line + 14, "70", 2);}
    CHECK(Save("animations/kate.animag"));
    ed_revision++;
    CHECK(EdReimportAseprite(anim, NULL) && strstr(ase_report, "2 dosya"));
    CHECK(Load("animations/kate.animag") && Has("event kamci 1 0") && Has("time kamci 1 70") && Has("time kamci 0 55"));
    MagDataSession(false);
    MagFreeImages();
    // 3b) Ayni yukseklik, farkli genislik (Kate: hareket 128x240, kamci 192x240): hucre en genis tuval, dar tuval ortaya
    // (taban ayni), noktalar da kayar; genis dosyanin karesi kaymaz.
    swprintf_s(src, 4096, L"%ls|%ls", move, wide);
    CHECK(EdImportAseprite(src, "genis") >= 0 && strstr(ase_report, "2 dosya") && strstr(ase_report, "ortasına"));
    CHECK(Load("animations/genis.animag") && Has("sheet @image.genis 48 48") && HasPrefix("clip genis "));
    CHECK(Has("point hand idle down 0 11 10") && Has("point hand genis down 0 3 10")); // dar dosya +8, genis dosya aynen
    {MagDataSession(false);
     int gs = MagLoadAnim("animations/genis.animag");
     CHECK(gs >= 0);
     MagAnimSet* g = &mag_anim_sets[gs];
     const MagAnimClip *gi = &g->clips[MAG_ANIM_IDLE], *gw = MagAnimClipAt(g, MagAnimClipByName(g, "genis"));
     CHECK(gw && MagClipRows(g, gw) == 4);
     u32 left = ase_sheet[(size_t)gi->row * 48 * ase_sheet_w + (size_t)gi->column * 48];
     u32 mark = ase_sheet[(size_t)gi->row * 48 * ase_sheet_w + (size_t)gi->column * 48 + 8];
     CHECK((left >> 24) == 0 && ((mark >> 16) & 255) == 50 && (mark & 255) == 77); // dar dosyanin isareti 8 px saga
     CHECK(Mark(gw->column + 1, gw->row + 2, 48, 48, 5, 2 * 2 + 1));} // genis dosya: sag yon, 2. kare
    MagDataSession(false);
    MagFreeImages();
    // 4) Tuvali farkli yukseklikte dosya reddedilir; tek buyuk dosya sigdirilir; eski tek dosya yolu degismez.
    swprintf_s(src, 4096, L"%ls|%ls", move, tiny);
    CHECK(EdImportAseprite(src, "bozuk") < 0 && strstr(ed.error, "tuvali"));
    CHECK(EdImportAseprite(big, "buyuk") >= 0 && strstr(ase_report, "1 dosya") && ase_sheet_w <= 8192 && ase_sheet_h <= 8192);
    CHECK(Load("animations/buyuk.animag") && HasPrefix("clip ozel03 ") && Has("directions 8"));
    {int sets = MagLoadAnim("animations/buyuk.animag"); CHECK(sets >= 0 && mag_anim_sets[sets].custom_count == 4);}
    CHECK(EdImportAseprite(walker, "eski") >= 0 && !strstr(ase_report, "dosya,"));
    CHECK(Load("animations/eski.animag") && !strstr(text, "rows="));
    // 5) Editor: animatore uc dosya birakilir; farkli boydaki atlanir, ikisi tek karakter (ad ortak onek: multi).
    {const wchar_t* three[3] = {move, whip, tiny};
     sh.screen = SH_ROLE; sh.role = SH_ROLE_ANIMATION;
     ShDropFiles(three, 3, 0, 0);
     int a = EdFindAsset("@anim.multi");
     CHECK(a >= 0 && an.anim == a && strstr(an.status, "2 dosya") && strstr(an.status, "başka boyda"));
     // Var olan animasyona dosya ekle: once tek dosya, sonra ikincisi eklenir (kaynaklar birlesir, yeniden alinir).
     const wchar_t* one[1] = {move};
     int solo = AnImportAsepriteMany(one, 1, -1);
     CHECK(solo >= 0 && EdFindAsset("@anim.multi_move") == solo); // tek dosya: kendi adiyla
     int b = EdImportAseprite(move, "ekli");
     CHECK(b >= 0 && Load("animations/ekli.animag") && !HasPrefix("clip kamci "));
     const wchar_t* add[1] = {whip};
     CHECK(AnImportAsepriteMany(add, 1, b) == b && Load("animations/ekli.animag") && HasPrefix("clip kamci ") && strstr(ase_report, "2 dosya"));
     CHECK(AnImportAsepriteMany(add, 1, b) == b && strstr(ase_report, "2 dosya"));} // ayni dosya ikinci kez eklenmez
    // 6) Motor ayristirmasi: gecersiz satir sayisi, tanimdan once ozel klip suresi reddedilir.
    {static char a[512]; MagAnimSet tmp; char image[256];
     strcpy_s(a, sizeof(a), "MAG_ANIM 1\nsheet x.png 8 8\nclip idle 0 0 1 4 loop rows=3\n"); CHECK(!MagParseAnim(a, &tmp, image));
     strcpy_s(a, sizeof(a), "MAG_ANIM 1\nsheet x.png 8 8\nclip idle 0 0 1 4 loop\ntime vur 0 50\nclip vur 1 0 2 4 once\n"); CHECK(!MagParseAnim(a, &tmp, image));
     strcpy_s(a, sizeof(a), "MAG_ANIM 1\nsheet x.png 8 8\nclip idle 0 0 1 4 loop rows=1\nclip vur 1 0 2 4 once rows=4\ntime vur 1 50\nevent vur 1 3\npoint hand vur upright 1 2 3\n");
     CHECK(MagParseAnim(a, &tmp, image) && tmp.customs[0].rows == 4 && tmp.customs[0].ms[1] == 50 && tmp.event_count == 1 && tmp.xpoint_count == 1);
     const MagAnimPoint* p = MagAnimPointAt(&tmp, MAG_POINT_HAND, MAG_ANIM_COUNT, 7, 1); CHECK(p && p->x == 2 && p->y == 3);
     p = MagAnimPointAt(&tmp, MAG_POINT_HAND, MAG_ANIM_COUNT, 2, 1); CHECK(!p); // capraz noktasi yanda yok, bekleme de yok
     // 7) native: kare kendi piksel boyunda (x mag_pixel_scale x scale), kutudan bagimsiz; yoksa 30x40 kutuya sigar.
     strcpy_s(a, sizeof(a), "MAG_ANIM 1\nsheet x.png 128 240\nnative\nclip idle 0 0 1 4 loop\n");
     CHECK(MagParseAnim(a, &tmp, image) && tmp.native);
     f32 sx, sy;
     MagPoseScale(&tmp, 30, 40, &sx, &sy); CHECK(sx == 2 && sy == 2);
     mag_pixel_scale = 1; MagPoseScale(&tmp, 99, 7, &sx, &sy); CHECK(sx == 1 && sy == 1);
     strcpy_s(a, sizeof(a), "MAG_ANIM 1\nsheet x.png 128 240\nnative\nscale 50\nclip idle 0 0 1 4 loop\n");
     CHECK(MagParseAnim(a, &tmp, image)); MagPoseScale(&tmp, 30, 40, &sx, &sy); CHECK(sx == 0.5f && sy == 0.5f);
     mag_pixel_scale = 2;
     strcpy_s(a, sizeof(a), "MAG_ANIM 1\nsheet x.png 128 240\nclip idle 0 0 1 4 loop\n");
     CHECK(MagParseAnim(a, &tmp, image) && !tmp.native); MagPoseScale(&tmp, 30, 40, &sx, &sy); CHECK(sy == 0.2f); // eski: 240 -> 48
     strcpy_s(a, sizeof(a), "MAG_ANIM 1\nsheet x.png 8 8\nnative\nnative\nclip idle 0 0 1 4 loop\n"); CHECK(!MagParseAnim(a, &tmp, image));}
    CHECK(Load("animations/kate.animag") && Has("native")); // Aseprite'tan gelen karakter gercek piksel boyunda
    // 8) Animasyon silinince kullanilmayan kare sayfasi da gider; ayni adla yeniden alinir. Eski projede kalan sahipsiz
    // sayfa (animasyon tek basina silinmis) yeniden iceri almayi engellemez.
    {int s1 = EdImportAseprite(move, "silinen");
     CHECK(s1 >= 0 && EdFindAsset("@image.silinen") >= 0);
     ed_revision++;
     CHECK(EdDeleteAsset(s1) && EdFindAsset("@anim.silinen") < 0 && EdFindAsset("@image.silinen") < 0);
     CHECK(EdImportAseprite(move, "silinen") >= 0);
     int s2 = EdFindAsset("@anim.silinen");
     CHECK(s2 >= 0 && EdDeleteContent(s2, true, true) && EdFindAsset("@image.silinen") >= 0); // sahipsiz sayfa
     CHECK(EdImportAseprite(move, "silinen") >= 0 && EdFindAsset("@anim.silinen") >= 0 && EdFindAsset("@image.silinen") >= 0);
     CHECK(EdImportAseprite(move, "silinen") < 0 && strstr(ed.error, "kullanılıyor"));} // animasyon varken ad dolu
    {wchar_t from[1110] = {0}; wcscpy_s(from, 1100, root); SHFILEOPSTRUCTW op = {0}; op.wFunc = FO_DELETE; op.pFrom = from; op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI; SHFileOperationW(&op);}
    printf("aseprite_multi_tests: %d checks passed\n", checks);
    return 0;
}
