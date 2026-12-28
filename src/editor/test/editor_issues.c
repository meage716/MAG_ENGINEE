// Hata Merkezi modeli (Eksikler 13, 28.6): bulunan her hata kalici bir kayit olur. Dosya <proje>/tests/issues.mag (oyuna ve
// pakete girmez; ekip git ile paylasir). Ayni hata (tur + iletinin sayilardan arinmis hali; sikismada oda da) tek kayitta
// birikir: kac kez, ilk ve son tarih, onu yeniden oynatan tohum, kisilik ve an. Durum: open acik, fixed duzeldi, ignored
// bilincli (sayilmaya devam eder, uyarmaz), again duzeldi denmisti ama yeniden cikti.
//   issue|1|open|bot|stuck|room.depo|3|2026-12-26|2026-12-26|14|explorer|812|3600|@settings.x|hedef|not|ileti
// Kaynaklar: bot (bulgu, gerileme), crash (oyuncu ya da editor cokmesi), rule (onizlemede bozulan kural), playtest.
enum { ED_ISSUE_OPEN, ED_ISSUE_FIXED, ED_ISSUE_IGNORED, ED_ISSUE_AGAIN, ED_ISSUE_STATES };
static const char* const ed_issue_words[ED_ISSUE_STATES] = {"open", "fixed", "ignored", "again"};
static const char* const ed_issue_names[ED_ISSUE_STATES] = {"Açık", "Düzeldi", "Bilerek böyle", "Yeniden çıktı"};
enum { ED_ISSUE_LIMIT = 512 };
typedef struct {
    int number, status, count, step, steps, style;
    uint64_t seed;
    char source[12], kind[16], room[64], first[12], last[12], profile[72], goal[64], note[200], message[200];
    bool passed; // bu oturumda yeniden denendi ve cikmadi (dosyada yok)
} EdIssue;
static EdIssue ed_issues[ED_ISSUE_LIMIT];
static int ed_issue_count, ed_issue_next = 1;
static bool ed_issues_dirty;
static wchar_t ed_issues_of[1024]; // hangi projenin
static FILETIME ed_issues_time;
static bool EdIssuesPath(wchar_t* path) { return EdBotsPath(L"tests\\issues.mag", path); }
static void EdIssueToday(char* out, size_t cap) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    snprintf(out, cap, "%04d-%02d-%02d", t.wYear, t.wMonth, t.wDay);
}
static void EdIssuesLoad(void) { // proje degisince ya da dosya disarida degisince
    wchar_t path[1100];
    if (!EdIssuesPath(path)) return;
    WIN32_FILE_ATTRIBUTE_DATA info = {0};
    (void)GetFileAttributesExW(path, GetFileExInfoStandard, &info);
    if (!wcscmp(ed_issues_of, ed_manifest_path) && (ed_issues_dirty || !CompareFileTime(&info.ftLastWriteTime, &ed_issues_time))) return;
    wcscpy_s(ed_issues_of, 1024, ed_manifest_path);
    ed_issues_time = info.ftLastWriteTime;
    ed_issue_count = 0, ed_issue_next = 1, ed_issues_dirty = false;
    static char text[512 * 1024];
    if (!EdRead(path, text, sizeof(text))) return;
    for (char* line = text; line && *line && ed_issue_count < ED_ISSUE_LIMIT;) {
        char* end = strchr(line, '\n');
        if (end) *end = 0;
        line[strcspn(line, "\r")] = 0;
        char* f[17];
        int n = 0;
        for (char* p = line; n < 17;) {
            f[n++] = p;
            p = n < 17 ? strchr(p, '|') : NULL;
            if (!p) break;
            *p++ = 0;
        }
        if (n == 17 && !strcmp(f[0], "issue")) {
            EdIssue* e = &ed_issues[ed_issue_count++];
            memset(e, 0, sizeof(*e));
            e->number = atoi(f[1]);
            for (int k = 0; k < ED_ISSUE_STATES; ++k)
                if (!strcmp(f[2], ed_issue_words[k])) e->status = k;
            strncpy_s(e->source, sizeof(e->source), f[3], _TRUNCATE);
            strncpy_s(e->kind, sizeof(e->kind), f[4], _TRUNCATE);
            strncpy_s(e->room, sizeof(e->room), strcmp(f[5], "-") ? f[5] : "", _TRUNCATE);
            e->count = atoi(f[6]);
            strncpy_s(e->first, sizeof(e->first), f[7], _TRUNCATE);
            strncpy_s(e->last, sizeof(e->last), f[8], _TRUNCATE);
            e->seed = _strtoui64(f[9], NULL, 10);
            e->style = EdBotStyleOf(BotStyleByName(f[10]), 1);
            e->step = atoi(f[11]), e->steps = atoi(f[12]);
            strncpy_s(e->profile, sizeof(e->profile), strcmp(f[13], "-") ? f[13] : "", _TRUNCATE);
            strncpy_s(e->goal, sizeof(e->goal), strcmp(f[14], "-") ? f[14] : "", _TRUNCATE);
            strncpy_s(e->note, sizeof(e->note), f[15], _TRUNCATE);
            strncpy_s(e->message, sizeof(e->message), f[16], _TRUNCATE);
            if (e->number >= ed_issue_next) ed_issue_next = e->number + 1;
        }
        line = end ? end + 1 : NULL;
    }
}
// Kayit gunluge (geri al) girmez: botlar da yazar; durum ve silme ekrandan geri cevrilir.
static bool EdIssuesSave(void) {
    wchar_t path[1100], dir[1100];
    if (!EdIssuesPath(path) || !EdBotsPath(L"tests", dir)) return EdFail("Proje yolu bulunamadı.");
    CreateDirectoryW(dir, NULL);
    FILE* f = NULL;
    if (_wfopen_s(&f, path, L"wb") || !f) return EdFail("tests/issues.mag yazılamadı.");
    fprintf(f, "# Hata Merkezi (Test ekranı): bulunan hatalar, durumları ve onları yeniden oynatan tohumlar.\n");
    for (int i = 0; i < ed_issue_count; ++i) {
        const EdIssue* e = &ed_issues[i];
        fprintf(f, "issue|%d|%s|%s|%s|%s|%d|%s|%s|%llu|%s|%d|%d|%s|%s|%s|%s\n", e->number, ed_issue_words[e->status], e->source, e->kind, e->room[0] ? e->room : "-", e->count,
                e->first, e->last, (unsigned long long)e->seed, BotStyleWord(e->style), e->step, e->steps, e->profile[0] ? e->profile : "-", e->goal[0] ? e->goal : "-", e->note,
                e->message);
    }
    bool ok = !ferror(f);
    ok = !fclose(f) && ok;
    WIN32_FILE_ATTRIBUTE_DATA info = {0};
    (void)GetFileAttributesExW(path, GetFileExInfoStandard, &info);
    ed_issues_time = info.ftLastWriteTime;
    ed_issues_dirty = false;
    return ok || EdFail("tests/issues.mag yazılamadı.");
}
static void EdIssueKey(const char* kind, const char* room, const char* message, char* out, size_t cap) { // sayilar # olur
    size_t at = (size_t)snprintf(out, cap, "%s/%s/", kind, !strcmp(kind, "stuck") || !strcmp(kind, "modal") ? room : "");
    for (const char* p = message; *p && at + 1 < cap; ++p) {
        if (*p >= '0' && *p <= '9') {
            if (at && out[at - 1] == '#') continue;
            out[at++] = '#';
        } else
            out[at++] = *p;
    }
    out[at] = 0;
}
static int EdIssueOf(const char* kind, const char* room, const char* message) {
    char want[320], have[320];
    EdIssueKey(kind, room, message, want, sizeof(want));
    for (int i = 0; i < ed_issue_count; ++i) {
        EdIssueKey(ed_issues[i].kind, ed_issues[i].room, ed_issues[i].message, have, sizeof(have));
        if (!strcmp(want, have)) return i;
    }
    return -1;
}
static void EdIssueClean(char* s) {
    for (; *s; ++s)
        if (*s == '|' || *s == '\n' || *s == '\r' || *s == '\t') *s = ' ';
}
static void EdIssueFound(const EdBotFinding* f, const char* source) {
    EdIssuesLoad();
    char message[200];
    strcpy_s(message, sizeof(message), f->message);
    EdIssueClean(message);
    int i = EdIssueOf(f->kind, f->room, message);
    if (i < 0) {
        if (ed_issue_count == ED_ISSUE_LIMIT) return;
        i = ed_issue_count++;
        EdIssue* e = &ed_issues[i];
        memset(e, 0, sizeof(*e));
        e->number = ed_issue_next++;
        strcpy_s(e->kind, sizeof(e->kind), f->kind);
        strcpy_s(e->message, sizeof(e->message), message);
        EdIssueToday(e->first, sizeof(e->first));
    }
    EdIssue* e = &ed_issues[i];
    ++e->count;
    e->passed = false;
    if (e->status == ED_ISSUE_FIXED) e->status = ED_ISSUE_AGAIN;
    strncpy_s(e->source, sizeof(e->source), source, _TRUNCATE);
    strcpy_s(e->room, sizeof(e->room), f->room);
    if (f->steps) { // yeniden oynatilabilir
        e->seed = f->seed, e->style = f->style, e->step = f->step, e->steps = f->steps;
        strcpy_s(e->profile, sizeof(e->profile), f->profile);
        strcpy_s(e->goal, sizeof(e->goal), f->goal);
    }
    EdIssueToday(e->last, sizeof(e->last));
    ed_issues_dirty = true;
}
static void EdIssuesDone(bool finished) { // kosu bitti: kayit yazilir; gerileme kosusunda gecen tohumlarin hatasi "cikmadi" olur
    if (finished && ed_bots.regression)
        for (int k = 0; k < ed_bots.seed_count; ++k)
            for (int i = 0; i < ed_issue_count; ++i)
                if (ed_bots.seed_result[k] == 1 && ed_issues[i].seed == ed_bots.seeds[k] && ed_issues[i].style == ed_bots.seed_style[k]) ed_issues[i].passed = true;
    if (ed_issues_dirty) (void)EdIssuesSave();
}
static int EdIssuesOpen(void) { // bekleyen hata sayisi
    EdIssuesLoad();
    int n = 0;
    for (int i = 0; i < ed_issue_count; ++i) n += ed_issues[i].status == ED_ISSUE_OPEN || ed_issues[i].status == ED_ISSUE_AGAIN;
    return n;
}
static bool EdIssueSetStatus(int i, int status) {
    if (i < 0 || i >= ed_issue_count || status < 0 || status >= ED_ISSUE_STATES) return EdFail("Hata kaydı bulunamadı.");
    ed_issues[i].status = status;
    ed_issues[i].passed = false;
    return EdIssuesSave();
}
static bool EdIssueSetNote(int i, const char* note) {
    if (i < 0 || i >= ed_issue_count) return EdFail("Hata kaydı bulunamadı.");
    strncpy_s(ed_issues[i].note, sizeof(ed_issues[i].note), note, _TRUNCATE);
    EdIssueClean(ed_issues[i].note);
    return EdIssuesSave();
}
static bool EdIssueDelete(int i) {
    if (i < 0 || i >= ed_issue_count) return EdFail("Hata kaydı bulunamadı.");
    memmove(&ed_issues[i], &ed_issues[i + 1], (size_t)(ed_issue_count - i - 1) * sizeof(ed_issues[0]));
    --ed_issue_count;
    return EdIssuesSave();
}
static void EdIssueFinding(const EdIssue* e, EdBotFinding* f) {
    memset(f, 0, sizeof(*f));
    f->seed = e->seed, f->step = e->step, f->steps = e->steps, f->style = e->style;
    strcpy_s(f->kind, sizeof(f->kind), e->kind);
    strcpy_s(f->message, sizeof(f->message), e->message);
    strcpy_s(f->room, sizeof(f->room), e->room);
    strcpy_s(f->profile, sizeof(f->profile), e->profile);
    strcpy_s(f->goal, sizeof(f->goal), e->goal);
}
// Yalniz bu hatayi yeniden dene: ayni tohum, ayni kisilik; bulgu cikmazsa "passed".
static bool EdIssueRetry(int i) {
    if (ed_bots.running) return EdFail("Botlar zaten çalışıyor.");
    if (i < 0 || i >= ed_issue_count || !ed_issues[i].steps) return EdFail("Bu kaydın yeniden oynatılacak tohumu yok.");
    const EdIssue* e = &ed_issues[i];
    ed_bots.regression = true;
    ed_bots.seed_count = 1;
    ed_bots.seeds[0] = e->seed, ed_bots.seed_style[0] = e->style, ed_bots.seed_steps[0] = ed_bots.steps = e->step + 600 > e->steps ? e->step + 600 : e->steps;
    ed_bots.seed_result[0] = 0;
    strcpy_s(ed_bots.seed_profile[0], sizeof(ed_bots.seed_profile[0]), e->profile);
    strcpy_s(ed_bots.seed_goal[0], sizeof(ed_bots.seed_goal[0]), e->goal);
    return EdBotsBegin();
}
