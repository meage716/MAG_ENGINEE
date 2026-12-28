// 3B mankenden kare animasyonu editorde (27.8): animatore birakilan .glb (iskeletli glTF) tools/mannequin_bake.c ile 4 yonden
// piksel net sayfaya pisirilir; sprites/<ad>.png (image.<ad>) ve animations/<ad>.animag (anim.<ad>) olarak kaydedilir.
// Klipler animasyon adlarindan secilir: once Quaternius adlari (mq_default_clips), yoksa ad parcasi (idle, walk, run|jog ...);
// kalan animasyonlar adli ozel klip olur (en cok 24 klip; sayfa 8192 pikseli asarsa sondan atilir).
#define MQ_NO_MAIN
#include "../../tools/mannequin_bake.c"

// Animasyon adinda parca (buyuk/kucuk harf duyarsiz).
static bool EdMqHas(const char* name, const char* part) {
    char low[64];
    size_t n = 0;
    for (; name[n] && n + 1 < sizeof(low); ++n) low[n] = (char)(name[n] >= 'A' && name[n] <= 'Z' ? name[n] + 32 : name[n]);
    low[n] = 0;
    return strstr(low, part) != NULL;
}
// Modelin animasyonlarindan klip listesi.
static int EdMqClips(const MqModel* m, MqClip* clips, int cap) {
    int count = 0;
    bool used[256] = {false};
    for (size_t i = 0; i < sizeof(mq_default_clips) / sizeof(mq_default_clips[0]) && count < cap; ++i) {
        int a = MqFindAnim(m, mq_default_clips[i].anim);
        if (a >= 0 && a < 256 && !used[a]) used[a] = true, clips[count++] = mq_default_clips[i];
    }
    static const struct {
        const char *state, *parts[3];
        bool loop;
    } guess[] = {{"idle", {"idle", "stand", "breath"}, true}, {"walk", {"walk", NULL, NULL}, true},
                 {"run", {"run", "jog", "sprint"}, true},     {"attack", {"attack", "punch", "slash"}, false},
                 {"hurt", {"hit", "hurt", "damage"}, false},  {"death", {"death", "die", "dead"}, false},
                 {"dodge", {"roll", "dodge", NULL}, false},   {"pickup", {"pick", NULL, NULL}, false},
                 {"open", {"interact", "open", "use"}, false}, {"talk", {"talk", NULL, NULL}, true},
                 {"fall", {"fall", "jump", NULL}, true}};
    for (size_t g = 0; g < sizeof(guess) / sizeof(guess[0]) && count < cap; ++g) {
        bool have = false;
        for (int c = 0; c < count; ++c) have |= !strcmp(clips[c].state, guess[g].state);
        for (int a = 0; a < m->anim_count && a < 256 && !have; ++a)
            for (int p = 0; p < 3 && !have; ++p)
                if (!used[a] && guess[g].parts[p] && EdMqHas(m->anims[a].name, guess[g].parts[p])) {
                    used[a] = have = true;
                    MqClip* c = &clips[count++];
                    strcpy_s(c->state, sizeof(c->state), guess[g].state);
                    strcpy_s(c->anim, sizeof(c->anim), m->anims[a].name);
                    c->loop = guess[g].loop || EdMqHas(m->anims[a].name, "loop");
                }
    }
    if (count && strcmp(clips[0].state, "idle")) { // motor bekleme klibini ister: yoksa ilk animasyon
        for (int c = 1; c < count; ++c)
            if (!strcmp(clips[c].state, "idle")) {
                MqClip t = clips[0];
                clips[0] = clips[c];
                clips[c] = t;
            }
    }
    if (!count && m->anim_count) {
        strcpy_s(clips[0].state, sizeof(clips[0].state), "idle");
        strcpy_s(clips[0].anim, sizeof(clips[0].anim), m->anims[0].name);
        clips[0].loop = true;
        used[0] = true;
        count = 1;
    }
    for (int a = 0; a < m->anim_count && a < 256 && count < cap; ++a) { // kalanlar: adli ozel klip
        if (used[a] || EdMqHas(m->anims[a].name, "tpose") || EdMqHas(m->anims[a].name, "t-pose")) continue;
        char name[64];
        if (!EdNameFromText(m->anims[a].name, name, sizeof(name))) continue;
        name[23] = 0;
        bool taken = false;
        for (int c = 0; c < count; ++c) taken |= !strcmp(clips[c].state, name);
        if (taken) continue;
        MqClip* c = &clips[count++];
        strcpy_s(c->state, sizeof(c->state), name);
        strcpy_s(c->anim, sizeof(c->anim), m->anims[a].name);
        c->loop = EdMqHas(m->anims[a].name, "loop") || EdMqHas(m->anims[a].name, "idle");
    }
    return count;
}
static MqModel ed_mq_model;
static MqSheet ed_mq_sheet;
static char ed_mq_report[256];
// .glb iceri al. height: karakter boyu (piksel), dirs 4 ya da 8. Donus: animasyonun sirasi.
static int EdImportGlb(const wchar_t* source, const char* name, int height, int dirs) {
    if (ed.playing || EdDirty()) {
        EdFail("Önce önizlemeyi durdur ve odayı kaydet.");
        return -1;
    }
    if (!EdContentName(name)) {
        EdFail("Ad: küçük harf, rakam ve _ (harfle başlar).");
        return -1;
    }
    char image_id[64], anim_id[64], image_file[96], anim_file[96], ref[72], anim_ref[72];
    snprintf(image_id, sizeof(image_id), "image.%s", name);
    snprintf(anim_id, sizeof(anim_id), "anim.%s", name);
    snprintf(image_file, sizeof(image_file), "sprites/%s.png", name);
    snprintf(anim_file, sizeof(anim_file), "animations/%s.animag", name);
    snprintf(ref, sizeof(ref), "@%s", image_id);
    snprintf(anim_ref, sizeof(anim_ref), "@%s", anim_id);
    if (EdFindAsset(ref) >= 0 || EdFindAsset(anim_ref) >= 0) {
        EdFail("Bu ad projede kullanılıyor; başka ad seç.");
        return -1;
    }
    FILE* f = NULL;
    if (_wfopen_s(&f, source, L"rb") || !f) {
        EdFail("Dosya açılamadı.");
        return -1;
    }
    _fseeki64(f, 0, SEEK_END);
    long long size = _ftelli64(f);
    _fseeki64(f, 0, SEEK_SET);
    unsigned char* data = size > 0 && size < (256ll << 20) ? malloc((size_t)size) : NULL;
    bool read = data && fread(data, 1, (size_t)size, f) == (size_t)size;
    fclose(f);
    if (!read || !MqLoadGlb(data, (size_t)size, &ed_mq_model)) {
        free(data);
        EdFail(read ? ed_mq_model.error : "Dosya okunamadı (en çok 256 MiB).");
        return -1;
    }
    free(data);
    static MqClip clips[24];
    int count = EdMqClips(&ed_mq_model, clips, 24);
    if (!count) {
        EdFail("Dosyada animasyon yok.");
        return -1;
    }
    MqStyle st = {height < 16 ? 16 : height > 256 ? 256 : height, dirs == 8 ? 8 : 4, 12, 25, false};
    bool baked = false;
    while (count > 0 && !(baked = MqBake(&ed_mq_model, clips, count, &st, ref, &ed_mq_sheet))) {
        free(ed_mq_sheet.pixels);
        ed_mq_sheet.pixels = NULL;
        if (!strstr(ed_mq_sheet.text, "buyuk")) break; // sayfa sigmadi: sondan bir klip at
        --count;
    }
    if (!baked) {
        EdFail(ed_mq_sheet.text[0] ? ed_mq_sheet.text : "Pisirilemedi.");
        return -1;
    }
    wchar_t temp[1024], folder[1024];
    GetTempPathW(1024, folder);
    swprintf_s(temp, 1024, L"%lsmag-mannequin-%lu.png", folder, GetCurrentProcessId());
    bool saved = MqSavePng(temp, ed_mq_sheet.pixels, ed_mq_sheet.width, ed_mq_sheet.height);
    free(ed_mq_sheet.pixels);
    ed_mq_sheet.pixels = NULL;
    if (!saved) {
        DeleteFileW(temp);
        EdFail("Sayfa PNG olarak yazılamadı.");
        return -1;
    }
    int image = EdRegisterContent(MAG_CONTENT_IMAGE, image_id, image_file, NULL, temp);
    DeleteFileW(temp);
    if (image < 0) return -1;
    int anim = EdRegisterContent(MAG_CONTENT_ANIMATION, anim_id, anim_file, ed_mq_sheet.text, NULL);
    if (anim >= 0)
        snprintf(ed_mq_report, sizeof(ed_mq_report), "3B mankenden %d klip, %d yön, kare %dx%d piksel pişirildi.", count, st.dirs,
                 ed_mq_sheet.cell_w, ed_mq_sheet.cell_h);
    return anim;
}
