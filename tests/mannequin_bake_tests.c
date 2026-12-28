// 27.8: 3B mankenden 2B kare (tools/mannequin_bake.c). Test kendi kucuk .glb'sini bellekte kurar (iki kemikli, iki kutulu
// derili ag, iki animasyon) ve sinar: glTF okunur (dugum agaci, deri, erisimciler, animasyon), poz orneklenir (ust kemik
// donunce ust kutu yana yatar), sayfa sabit olcekte 4 yonden cizilir (ayak taban satirinda, dis cizgi), loop klibinde son kare
// atlanir, cikti motorun .animag'i olarak ayristirilir (durum klibi + adli ozel klip, directions), iki pisirme ayni pikseller.
// Editor: animatore birakilan .glb gorsel + animasyon olarak projeye kaydedilir, proje hatasiz kalir, Ctrl+Z geri alir.
#include "../src/editor/editor_runtime.h" // tools/mannequin_bake.c editor_mannequin.c icinde
#include <shellapi.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s / %s / %s\n",__LINE__,#e,model.error,sheet.text); return 1; } } while(0)
static MqModel model;
static MqSheet sheet, again;
static unsigned char glb[16384];
static unsigned char bin[8192];
static size_t bin_at;
static size_t Put(const void* data, size_t n) {
    size_t at = bin_at;
    memcpy(bin + bin_at, data, n);
    bin_at += (n + 3) & ~(size_t)3;
    return at;
}
// Iki kutu ust uste (alt kemik 0, ust kemik 1), yarim genislik 0.15, boy 0..1 ve 1..2.
static size_t BuildGlb(void) {
    float pos[16][3], nrm[16][3], wgt[16][4];
    unsigned char jnt[16][4];
    unsigned short idx[72];
    static const int faces[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 3, 7, 4}, {1, 2, 6, 5}};
    int n = 0;
    for (int b = 0; b < 2; ++b)
        for (int k = 0; k < 8; ++k) {
            float x = (k & 1) ^ ((k >> 1) & 1) ? 0.15f : -0.15f, z = (k & 2) ? 0.15f : -0.15f, y = (float)b + ((k & 4) ? 1.0f : 0.0f);
            pos[b * 8 + k][0] = x, pos[b * 8 + k][1] = y, pos[b * 8 + k][2] = z;
            nrm[b * 8 + k][0] = x * 4, nrm[b * 8 + k][1] = 0.3f, nrm[b * 8 + k][2] = z * 4;
            memset(jnt[b * 8 + k], 0, 4);
            jnt[b * 8 + k][0] = (unsigned char)b;
            wgt[b * 8 + k][0] = 1, wgt[b * 8 + k][1] = wgt[b * 8 + k][2] = wgt[b * 8 + k][3] = 0;
        }
    for (int b = 0; b < 2; ++b)
        for (int f = 0; f < 6; ++f) {
            const int* q = faces[f];
            unsigned short o = (unsigned short)(b * 8);
            idx[n++] = (unsigned short)(o + q[0]), idx[n++] = (unsigned short)(o + q[1]), idx[n++] = (unsigned short)(o + q[2]);
            idx[n++] = (unsigned short)(o + q[0]), idx[n++] = (unsigned short)(o + q[2]), idx[n++] = (unsigned short)(o + q[3]);
        }
    float ibm[2][16] = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}, {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, -1, 0, 1}};
    float times[2] = {0, 1};
    float s = sinf(3.14159265f / 4), c = cosf(3.14159265f / 4);
    float rot_a[2][4] = {{0, 0, 0, 1}, {0, 0, s, c}}, rot_b[2][4] = {{0, 0, 0, 1}, {0, 0, -s, c}}; // Z ekseninde +-90 derece
    bin_at = 0;
    size_t o_pos = Put(pos, sizeof(pos)), o_nrm = Put(nrm, sizeof(nrm)), o_jnt = Put(jnt, sizeof(jnt)), o_wgt = Put(wgt, sizeof(wgt)),
           o_idx = Put(idx, sizeof(idx)), o_ibm = Put(ibm, sizeof(ibm)), o_t = Put(times, sizeof(times)), o_ra = Put(rot_a, sizeof(rot_a)),
           o_rb = Put(rot_b, sizeof(rot_b));
    char json[6000];
    int len = sprintf_s(
        json, sizeof(json),
        "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[2]}],"
        "\"nodes\":[{\"name\":\"alt\",\"children\":[1]},{\"name\":\"ust\",\"translation\":[0,1,0]},{\"name\":\"Rig\",\"children\":[0,3]},"
        "{\"name\":\"Govde\",\"mesh\":0,\"skin\":0}],"
        "\"skins\":[{\"joints\":[0,1],\"inverseBindMatrices\":5}],"
        "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.6,0.6,0.6,1]}}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"JOINTS_0\":2,\"WEIGHTS_0\":3},\"indices\":4,\"material\":0}]}],"
        "\"animations\":[{\"name\":\"Idle_Loop\",\"channels\":[{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"rotation\"}}],"
        "\"samplers\":[{\"input\":6,\"output\":7,\"interpolation\":\"LINEAR\"}]},"
        "{\"name\":\"Wave\",\"channels\":[{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"rotation\"}}],"
        "\"samplers\":[{\"input\":6,\"output\":8}]}],"
        "\"buffers\":[{\"byteLength\":%zu}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":192},{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":192},"
        "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":64},{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":256},"
        "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":144},{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":128},"
        "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":8},{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":32},"
        "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":32}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":16,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":16,\"type\":\"VEC3\"},"
        "{\"bufferView\":2,\"componentType\":5121,\"count\":16,\"type\":\"VEC4\"},"
        "{\"bufferView\":3,\"componentType\":5126,\"count\":16,\"type\":\"VEC4\"},"
        "{\"bufferView\":4,\"componentType\":5123,\"count\":72,\"type\":\"SCALAR\"},"
        "{\"bufferView\":5,\"componentType\":5126,\"count\":2,\"type\":\"MAT4\"},"
        "{\"bufferView\":6,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[0],\"max\":[1]},"
        "{\"bufferView\":7,\"componentType\":5126,\"count\":2,\"type\":\"VEC4\"},"
        "{\"bufferView\":8,\"componentType\":5126,\"count\":2,\"type\":\"VEC4\"}]}",
        bin_at, o_pos, o_nrm, o_jnt, o_wgt, o_idx, o_ibm, o_t, o_ra, o_rb);
    while (len % 4) json[len++] = ' ';
    uint32_t head[5] = {0x46546C67, 2, 0, (uint32_t)len, 0x4E4F534A}, bin_head[2] = {(uint32_t)bin_at, 0x004E4942};
    head[2] = (uint32_t)(20 + len + 8 + bin_at);
    memcpy(glb, head, 20);
    memcpy(glb + 20, json, (size_t)len);
    memcpy(glb + 20 + len, bin_head, 8);
    memcpy(glb + 28 + len, bin, bin_at);
    return head[2];
}
// Hucrenin dolu piksellerinin yatay genisligi ve en alt dolu satiri.
static void Extent(const MqSheet* s, int row, int frame, int* width, int* bottom) {
    int x0 = 99999, x1 = -1;
    *bottom = -1;
    for (int y = 0; y < s->cell_h; ++y)
        for (int x = 0; x < s->cell_w; ++x)
            if (s->pixels[(size_t)(row * s->cell_h + y) * s->width + frame * s->cell_w + x] >> 24) {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                *bottom = y;
            }
    *width = x1 >= x0 ? x1 - x0 + 1 : 0;
}
int main(void) {
    int checks = 0;
    size_t size = BuildGlb();
    CHECK(MqLoadGlb(glb, size, &model));
    CHECK(model.joint_count == 2 && model.anim_count == 2 && model.prim_count == 1 && model.prims[0].count == 16 &&
          model.prims[0].index_count == 72);
    CHECK(MqFindAnim(&model, "idle_loop") == 0 && fabsf(model.anims[0].duration - 1) < 1e-4f && MqFindJoint(&model, "ust") == 1);
    // Poz: yarim yolda ust kemik 45 derece; ust kutunun tepesi (0, 2) -> (-sin45, 1 + cos45).
    {
        float joints[32], globals[64];
        MqPose(&model, 0, 0.5f, joints, globals);
        float top[3] = {0, 2, 0}, out[3], n[3];
        MqPrim one = {1, 0, 0, top, (float[]){0, 0, 1}, (float[]){1, 0, 0, 0}, (unsigned short[]){1, 0, 0, 0}, NULL};
        MqSkin(&one, joints, 2, out, n);
        CHECK(fabsf(out[0] + 0.7071f) < 0.01f && fabsf(out[1] - 1.7071f) < 0.01f);
    }
    // Pisirme: idle (loop) 8 kare, ozel klip "el" (once) 9 kare; 4 yon; boy 32 px.
    MqClip clips[2] = {{"idle", "Idle_Loop", true}, {"el", "Wave", false}};
    MqStyle style = {32, 4, 8, 0, false};
    CHECK(MqBake(&model, clips, 2, &style, "@image.manken", &sheet));
    CHECK(sheet.frames[0] == 8 && sheet.frames[1] == 9 && sheet.columns == 9 && sheet.height == sheet.cell_h * 8);
    int w0, b0, w4, b4, wl;
    Extent(&sheet, 0, 0, &w0, &b0);
    Extent(&sheet, 0, 4, &w4, &b4);
    Extent(&sheet, 1, 4, &wl, &b0);
    Extent(&sheet, 0, 0, &w0, &b0);
    CHECK(w0 > 4 && w0 < 16 && w4 > w0 + 6); // ust kutu yatinca genislik artar
    CHECK(b0 >= sheet.cell_h - 3 && b0 <= sheet.cell_h - 1); // ayak taban satirinda (dis cizgi dahil)
    CHECK(wl > 4 && wl < w4 - 4); // soldan bakis: Z eksenindeki donus derinlige gider, dar kalir
    {
        int outline = 0;
        for (int i = 0; i < sheet.width * sheet.height; ++i) outline += sheet.pixels[i] == 0xFF1B1D24u;
        CHECK(outline > 100);
    }
    // .animag motorda ayristirilir.
    {
        static char text[16384], image[256];
        static MagAnimSet set;
        strcpy_s(text, sizeof(text), sheet.text);
        CHECK(MagParseAnim(text, &set, image));
        CHECK(set.width == sheet.cell_w && set.height == sheet.cell_h && set.directions == 4 && !strcmp(image, "@image.manken"));
        CHECK(set.clips[MAG_ANIM_IDLE].defined && set.clips[MAG_ANIM_IDLE].count == 8 && set.clips[MAG_ANIM_IDLE].loop);
        CHECK(set.custom_count == 1 && !strcmp(set.custom_names[0], "el") && set.customs[0].row == 4 && !set.customs[0].loop);
    }
    // Belirlenimci: ayni girdi ayni pikseller.
    CHECK(MqBake(&model, clips, 2, &style, "@image.manken", &again) && again.width == sheet.width && again.height == sheet.height &&
          !memcmp(again.pixels, sheet.pixels, (size_t)sheet.width * sheet.height * 4));
    // Editor: animatore birakilan .glb -> image.<ad> + anim.<ad>; proje hatasiz; klip adlari tahmin edilir (Idle_Loop -> idle).
    {
        wchar_t base[1024], folder[1100], project[1200], manifest[1300], file[1300];
        CHECK(GetTempPathW(1024, base) > 0);
        swprintf_s(folder, 1100, L"%lsmag-mannequin-%lu", base, GetCurrentProcessId());
        wchar_t from[1110] = {0};
        wcscpy_s(from, 1100, folder);
        SHFILEOPSTRUCTW op = {0};
        op.wFunc = FO_DELETE;
        op.pFrom = from;
        op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
        CHECK(CreateDirectoryW(folder, NULL) && SetEnvironmentVariableW(L"LOCALAPPDATA", folder));
        swprintf_s(project, 1200, L"%ls\\oyun", folder);
        CHECK(EdNewProject(project, false));
        swprintf_s(manifest, 1300, L"%ls\\data\\project.mag", project);
        CHECK(EdOpenProject(manifest));
        swprintf_s(file, 1300, L"%ls\\Kutu Adam.glb", folder);
        FILE* f = NULL;
        CHECK(!_wfopen_s(&f, file, L"wb") && f);
        fwrite(glb, 1, size, f);
        fclose(f);
        CHECK(AnDropFile(file, 0, 0));
        int anim = EdFindAsset("@anim.kutu_adam");
        CHECK(anim >= 0 && an.anim == anim && EdFindAsset("@image.kutu_adam") >= 0);
        static char text[16384];
        wchar_t path[1024];
        CHECK(MagEditorAssetPath(ed.project.entries[anim].file, path, 1024) && EdRead(path, text, sizeof(text)));
        CHECK(strstr(text, "clip idle 0 0 ") && strstr(text, "clip wave ") && strstr(text, "sheet @image.kutu_adam "));
        ed.links_stale = true;
        EdRefreshLinks();
        CHECK(ed_problem_errors == 0);
        EdJournalBreak(); // editorde her birakma ayri ileti = ayri geri alma adimi
        CHECK(AnDropFile(file, 0, 0) && EdFindAsset("@anim.kutu_adam_2") >= 0); // ayni ad: _2
        EdJournalBreak();
        CHECK(EdUndoAll(false) != ED_UNDO_NONE && EdFindAsset("@anim.kutu_adam_2") < 0 && EdFindAsset("@anim.kutu_adam") >= 0);
        SHFileOperationW(&op);
    }
    // Bozuk dosya acik hatayla reddedilir.
    glb[0] = 'x';
    CHECK(!MqLoadGlb(glb, size, &model) && strstr(model.error, "glTF"));
    printf("PASS: %d checks; mannequin bake: glb (node tree, skin, accessors, animation) loads, pose skins the upper box, 4-direction "
           "sheet at fixed scale with feet on the bottom row and outline, loop clip drops the repeated last frame, .animag parses in the "
           "engine (state clip + custom clip), bake is deterministic, broken file rejected.\n",
           checks);
    return 0;
}
