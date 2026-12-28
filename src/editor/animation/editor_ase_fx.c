// vurus efektleri ve dizi bilgisi Aseprite'in yanindaki <ad>_baglari.json dosyasindan (cizerin araci yazar).
// Cok dosyali iceri almada her karakter dosyasi islendikten sonra AseFxBindings cagrilir: her bag (klip_yon) icin efekt
// Aseprite'i okunur, kareleri birlestirilir, saydam kenarlari kirpilir ve karakter karesine gore yeri (el capasi + hucredeki
// yer - efekt kokeni) yazilir. Uretimin sonunda AseFxSheet kirpilmis kareleri raflara dizip efekt sayfasini kurar; metne
// 'fx_sheet' ve 'fx' kayitlari, vurus karesi verilmis kliplere 'combo' kayitlari eklenir (editor_aseprite.c AsePackText).
// JSON okuyucu tools/mannequin_bake.c'nin MqJ* islevleri (editor_mannequin.c icerir; bu dosya ondan sonra gelir).

// Etiket adinin yon son eki (asagi, sol, ..., yukarisag; Ingilizcesi de): 8 yonlu sira; yoksa -1. Taban ad base'e.
static int AseFxSplit(const char* name, int len, char* base, size_t cap) {
    static const char* tr[8] = {"asagi", "sol", "sag", "yukari", "asagisol", "asagisag", "yukarisol", "yukarisag"};
    static const char* en[8] = {"down", "left", "right", "up", "downleft", "downright", "upleft", "upright"};
    char low[64];
    int n = len < 63 ? len : 63;
    for (int i = 0; i < n; ++i) low[i] = (char)tolower((unsigned char)name[i]);
    low[n] = 0;
    char* cut = strrchr(low, '_');
    if (!cut) return -1;
    *cut = 0;
    for (int d = 0; d < 8; ++d)
        if (!strcmp(cut + 1, tr[d]) || !strcmp(cut + 1, en[d])) {
            if (!low[0] || strlen(low) >= cap || strlen(low) >= 24) return -1;
            strcpy_s(base, cap, low);
            return d;
        }
    return -1;
}
// Kaynak dosyanin bag dosyasi: "x.aseprite" -> "x_baglari.json" (ayni klasor).
static bool AseFxJsonPath(const wchar_t* source, wchar_t* out, size_t cap) {
    if (wcslen(source) + 16 >= cap) return false;
    wcscpy_s(out, cap, source);
    wchar_t* dot = wcsrchr(out, L'.');
    wchar_t* slash = wcsrchr(out, L'\\');
    wchar_t* slash2 = wcsrchr(out, L'/');
    if (slash2 > slash) slash = slash2;
    if (dot && (!slash || dot > slash)) *dot = 0;
    wcscat_s(out, cap, L"_baglari.json");
    return GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES;
}
static bool AseHasBindings(const wchar_t* source) {
    wchar_t path[1100];
    return AseFxJsonPath(source, path, 1100);
}
// Dosyayi bellege (en cok 8 MiB); cagiran serbest birakir.
static char* AseFxReadAll(const wchar_t* path, size_t* size) {
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"rb") || !f) return NULL;
    char* data = NULL;
    if (!fseek(f, 0, SEEK_END)) {
        long n = ftell(f);
        if (n > 0 && n <= 8 * 1024 * 1024 && !fseek(f, 0, SEEK_SET) && (data = malloc((size_t)n + 1)) != NULL) {
            if (fread(data, 1, (size_t)n, f) == (size_t)n)
                data[n] = 0, *size = (size_t)n;
            else
                free(data), data = NULL;
        }
    }
    fclose(f);
    return data;
}
typedef struct {
    char clip[24];
    int dir, start, frames, anchors[64][2], origin_x, origin_y, ox, oy;
    bool behind;
    wchar_t effect[1100];
} AseFxJob;
static void AseFxPathOf(const wchar_t* json, const MqJsonDoc* d, int node, wchar_t* out, size_t cap) {
    char rel[600];
    int n = d->nodes[node].len < 599 ? d->nodes[node].len : 599, k = 0;
    for (int i = 0; i < n; ++i) {
        char c = d->nodes[node].str[i];
        if (c == '\\' && i + 1 < n) c = d->nodes[node].str[++i]; // kacis: \\ ve \/
        rel[k++] = c == '/' ? '\\' : c;
    }
    rel[k] = 0;
    wchar_t wrel[600];
    if (!MultiByteToWideChar(CP_UTF8, 0, rel, -1, wrel, 600)) wrel[0] = 0;
    wcscpy_s(out, cap, json);
    wchar_t* slash = wcsrchr(out, L'\\');
    wchar_t* slash2 = wcsrchr(out, L'/');
    if (slash2 > slash) slash = slash2;
    if (slash) slash[1] = 0;
    else out[0] = 0;
    wcscat_s(out, cap, wrel);
}
// Bir karakter dosyasinin baglari (ase_clips ve ase_pack_ox/oy bu dosyanin): isleri topla, sonra efektleri oku.
static bool AseFxBindings(const wchar_t* source) {
    wchar_t json[1100];
    if (!AseFxJsonPath(source, json, 1100)) return true;
    size_t size = 0;
    char* data = AseFxReadAll(json, &size);
    char fname[260], w[300];
    AseSourceName(json, fname, sizeof(fname));
    if (!data) {
        snprintf(w, sizeof(w), "%.60s okunamadı", fname);
        AsePackWarn(w);
        return true;
    }
    MqJsonDoc d = {0};
    d.p = data, d.end = data + size;
    int root = MqJValue(&d, 0), list = d.bad ? -1 : MqJGet(&d, root, "bindings");
    if (list < 0 || d.nodes[list].type != MQ_JARR) {
        snprintf(w, sizeof(w), "%.60s geçersiz (bindings listesi yok)", fname);
        AsePackWarn(w);
        free(d.nodes);
        free(data);
        return true;
    }
    static AseFxJob jobs[256];
    int count = 0, missing = 0, skipped = 0;
    char missing_name[120] = "";
    int ox = ase_pack_ox, oy = ase_pack_oy;
    for (int b = d.nodes[list].first; b >= 0; b = d.nodes[b].next) {
        int clip_node = MqJGet(&d, b, "clip");
        if (clip_node < 0 || d.nodes[clip_node].type != MQ_JSTR) continue;
        AseFxJob job = {0};
        job.dir = AseFxSplit(d.nodes[clip_node].str, d.nodes[clip_node].len, job.clip, sizeof(job.clip));
        int slot = -1;
        if (job.dir >= 0) {
            for (int s = 0; s < MAG_ANIM_COUNT; ++s)
                if (!strcmp(mag_anim_names[s], job.clip)) slot = s;
            for (int k = 0; k < ase_custom_count && slot < 0; ++k)
                if (!strcmp(ase_custom_names[k], job.clip)) slot = MAG_ANIM_COUNT + k;
        }
        const AseClip* c = slot >= 0 ? &ase_clips[slot] : NULL;
        if (!c || !c->defined || c->flip[job.dir] || (job.dir >= 4 && !ase_eight)) {
            ++skipped;
            continue;
        }
        // Vurus karesi (1 tabanli): dizinin bu klibi.
        int hit = (int)MqJNum(&d, MqJGet(&d, b, "on_vurus_frame"), 0);
        if (hit >= 1 && hit <= c->count) {
            int k = 0;
            while (k < ase_hit_count && strcmp(ase_hits[k].clip, job.clip)) ++k;
            if (k == ase_hit_count && k < ASE_HITS) strcpy_s(ase_hits[ase_hit_count++].clip, 24, job.clip);
            if (k < ase_hit_count) ase_hits[k].hit = hit - 1;
        }
        int effect = MqJGet(&d, b, "effect");
        if (effect < 0 || d.nodes[effect].type != MQ_JSTR) continue;
        if (MqJNum(&d, MqJGet(&d, b, "effect_scale_in_source_pixels"), 1) != 1) {
            AsePackWarn("efekt ölçeği 1 değil: atlandı");
            continue;
        }
        AseFxPathOf(json, &d, effect, job.effect, 1100);
        if (GetFileAttributesW(job.effect) == INVALID_FILE_ATTRIBUTES) {
            if (!missing++) snprintf(missing_name, sizeof(missing_name), "%.*s", d.nodes[effect].len < 80 ? d.nodes[effect].len : 80, d.nodes[effect].str);
            continue;
        }
        job.start = (int)MqJNum(&d, MqJGet(&d, b, "effect_start_frame"), 1) - 1;
        if (job.start < 0) job.start = 0;
        int origin = MqJGet(&d, b, "effect_origin_px"), anchors = MqJGet(&d, b, "anchors_px");
        job.origin_x = (int)MqJNum(&d, MqJAt(&d, origin, 0), 0);
        job.origin_y = (int)MqJNum(&d, MqJAt(&d, origin, 1), 0);
        job.frames = c->count;
        for (int i = 0; i < c->count && i < 64; ++i) {
            int a = MqJAt(&d, anchors, i);
            if (a < 0) a = MqJAt(&d, anchors, MqJCount(&d, anchors) - 1); // eksik capa: son capa
            job.anchors[i][0] = (int)MqJNum(&d, MqJAt(&d, a, 0), 0);
            job.anchors[i][1] = (int)MqJNum(&d, MqJAt(&d, a, 1), 0);
        }
        job.behind = MqJNum(&d, MqJGet(&d, b, "effect_behind_body"), 0) != 0;
        job.ox = ox, job.oy = oy;
        if (count < 256) jobs[count++] = job;
    }
    free(d.nodes);
    free(data);
    if (missing) {
        snprintf(w, sizeof(w), "%d efekt dosyası yok (%.80s ...)", missing, missing_name);
        AsePackWarn(w);
    }
    if (skipped) {
        snprintf(w, sizeof(w), "%.40s: %d bağ eşleşen klip/yön bulamadı", fname, skipped);
        AsePackWarn(w);
    }
    // Efektler: her dosya okununca 'ase' degisir (karakter dosyasi isi bitti).
    for (int j = 0; j < count; ++j) {
        const AseFxJob* job = &jobs[j];
        if (!AseLoad(job->effect)) {
            AseSourceName(job->effect, fname, sizeof(fname));
            snprintf(w, sizeof(w), "efekt okunamadı: %.60s", fname);
            AsePackWarn(w);
            ed.error[0] = 0;
            continue;
        }
        int from = 0, to = ase.frames - 1;
        if (ase.tag_count >= 1) from = ase.tags[0].from, to = ase.tags[0].to;
        size_t area = (size_t)ase.width * ase.height;
        for (int i = 0; from + i <= to; ++i) {
            int frame = job->start + i;
            if (frame >= job->frames || frame >= 64) break;
            const u32* src = ase.frame_pixels + area * (size_t)(from + i);
            int x0 = ase.width, y0 = ase.height, x1 = -1, y1 = -1;
            for (int y = 0; y < ase.height; ++y)
                for (int x = 0; x < ase.width; ++x)
                    if (src[(size_t)y * ase.width + x] >> 24) {
                        if (x < x0) x0 = x;
                        if (x > x1) x1 = x;
                        if (y < y0) y0 = y;
                        if (y > y1) y1 = y;
                    }
            if (x1 < 0) continue; // bos kare
            if (ase_fx_count == ASE_FX_LIMIT) return EdFail("Aseprite: efekt karesi çok (en çok 1024).");
            AseFx* f = &ase_fx[ase_fx_count];
            memset(f, 0, sizeof(*f));
            strcpy_s(f->clip, sizeof(f->clip), job->clip);
            f->dir = job->dir, f->frame = frame, f->behind = job->behind;
            f->w = x1 - x0 + 1, f->h = y1 - y0 + 1;
            f->ox = job->anchors[frame][0] + job->ox + x0 - job->origin_x;
            f->oy = job->anchors[frame][1] + job->oy + y0 - job->origin_y;
            f->px = malloc((size_t)f->w * f->h * 4);
            if (!f->px) return EdFail("Bellek yetmedi.");
            for (int y = 0; y < f->h; ++y) memcpy(f->px + (size_t)y * f->w, src + (size_t)(y0 + y) * ase.width + x0, (size_t)f->w * 4);
            ++ase_fx_count;
        }
    }
    return true;
}
// Kirpilmis efekt kareleri raflara (uzunlar once); genislik alanin karekokunden.
static bool AseFxSheet(void) {
    free(ase_fx_sheet);
    ase_fx_sheet = NULL;
    ase_fx_w = ase_fx_h = 0;
    if (!ase_fx_count) return true;
    static int order[ASE_FX_LIMIT];
    long long area = 0;
    int widest = 1;
    for (int i = 0; i < ase_fx_count; ++i) {
        order[i] = i;
        area += (long long)(ase_fx[i].w + 1) * (ase_fx[i].h + 1);
        if (ase_fx[i].w > widest) widest = ase_fx[i].w;
    }
    for (int i = 1; i < ase_fx_count; ++i) // yukseklige gore (azalan), kararli
        for (int k = i; k > 0 && ase_fx[order[k]].h > ase_fx[order[k - 1]].h; --k) {
            int t = order[k];
            order[k] = order[k - 1];
            order[k - 1] = t;
        }
    int width = (int)sqrt((double)area * 1.2) + 1;
    if (width < widest) width = widest;
    if (width > 8192) width = 8192;
    int x = 0, y = 0, shelf = 0, used = 0;
    for (int k = 0; k < ase_fx_count; ++k) {
        AseFx* f = &ase_fx[order[k]];
        if (x + f->w > width) x = 0, y += shelf + 1, shelf = 0;
        f->sx = x, f->sy = y;
        x += f->w + 1;
        if (x - 1 > used) used = x - 1;
        if (f->h > shelf) shelf = f->h;
    }
    ase_fx_w = used, ase_fx_h = y + shelf;
    if (ase_fx_h > 8192) return EdFail("Aseprite: efektler 8192x8192 sayfaya sığmıyor.");
    ase_fx_sheet = calloc((size_t)ase_fx_w * ase_fx_h, 4);
    if (!ase_fx_sheet) return EdFail("Bellek yetmedi.");
    for (int i = 0; i < ase_fx_count; ++i) {
        const AseFx* f = &ase_fx[i];
        for (int r = 0; r < f->h; ++r)
            memcpy(ase_fx_sheet + (size_t)(f->sy + r) * ase_fx_w + f->sx, f->px + (size_t)r * f->w, (size_t)f->w * 4);
    }
    return true;
}
// Metne: efekt sayfasi ve kareleri, dizi (vurus karesi bilinen klipler ada gore, efekti olan 'auto'; 3+ vurusta sonuncusu bitirici: 120 derece %150).
static bool AseFxText(const char* sheet, char* out, size_t cap, size_t* at) {
    if (ase_fx_count) {
        if (!AseAppend(out, cap, at, "fx_sheet %s_fx\n", sheet)) return false;
        for (int i = 0; i < ase_fx_count; ++i) {
            const AseFx* f = &ase_fx[i];
            if (!AseAppend(out, cap, at, "fx %s %s %d %d %d %d %d %d %d%s\n", f->clip, mag_direction8_names[f->dir], f->frame, f->sx, f->sy,
                           f->w, f->h, f->ox, f->oy, f->behind ? " behind" : ""))
                return false;
        }
    }
    int order[ASE_HITS];
    for (int i = 0; i < ase_hit_count; ++i) order[i] = i;
    for (int i = 1; i < ase_hit_count; ++i)
        for (int k = i; k > 0 && strcmp(ase_hits[order[k]].clip, ase_hits[order[k - 1]].clip) < 0; --k) {
            int t = order[k];
            order[k] = order[k - 1];
            order[k - 1] = t;
        }
    int combos = ase_hit_count < MAG_COMBO_MAX ? ase_hit_count : MAG_COMBO_MAX;
    for (int i = 0; i < combos; ++i) {
        bool finisher = combos >= 3 && i == combos - 1;
        const char* clip = ase_hits[order[i]].clip;
        bool drawn = false; // efekti gelen vurus: menzil ve etkin kareler cizimden ('auto')
        for (int k = 0; k < ase_fx_count; ++k) drawn = drawn || !strcmp(ase_fx[k].clip, clip);
        if (!AseAppend(out, cap, at, "combo %s%s hit=%d%s\n", clip, drawn ? " auto" : "", ase_hits[order[i]].hit, finisher ? " angle=120 damage=150" : ""))
            return false;
    }
    return true;
}
