// Ikiye bolerek arama (Asama 18.4): bir testi hangi commit ya da hangi yerel degisiklik bozdu?
//   bisect.exe --commits IYI [KOTU] [--test AD | --cmd "KOMUT"]   git bisect run, gecici worktree'de (calisma agacina dokunmaz)
//   bisect.exe --content [--test AD | --cmd "KOMUT"]             commit edilmemis degisikliklerden testi bozan dosya
// --test AD: tests\AD.c derlenir ve calistirilir (commit'te yoksa o commit atlanir); varsayilan komut: build.bat --no-run.
// Komut cikis kodu: 0 iyi, 125 atla, diger kotu (git bisect run ile ayni). Sonuc build\bisect_report.txt'ye de yazilir.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
// Komutu dir icinde cmd ile calistirir; ciktinin sonu output'a (en fazla cap). Donus: cikis kodu (-1 baslatilamadi).
static int BisectShell(const wchar_t* dir, const char* command, char* output, size_t cap) {
    if (output && cap) output[0] = 0;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE read = NULL, write = NULL;
    if (!CreatePipe(&read, &write, &sa, 0)) return -1;
    SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0);
    wchar_t wide[4096];
    if (!MultiByteToWideChar(CP_UTF8, 0, command, -1, wide, 4096)) {
        CloseHandle(read);
        CloseHandle(write);
        return -1;
    }
    wchar_t line[4200];
    swprintf_s(line, 4200, L"cmd.exe /d /s /c \"%ls\"", wide);
    STARTUPINFOW si = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = si.hStdError = write;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi = {0};
    BOOL ok = CreateProcessW(NULL, line, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, dir, &si, &pi);
    CloseHandle(write);
    if (!ok) {
        CloseHandle(read);
        return -1;
    }
    char chunk[4096];
    DWORD got = 0;
    size_t at = 0;
    while (ReadFile(read, chunk, sizeof(chunk), &got, NULL) && got) {
        if (output && cap > 1) {
            if (got >= cap - 1) {
                memcpy(output, chunk + got - (cap - 1), cap - 1);
                at = cap - 1;
            } else {
                if (at + got >= cap) {
                    size_t drop = at + got - (cap - 1);
                    memmove(output, output + drop, at - drop);
                    at -= drop;
                }
                memcpy(output + at, chunk, got);
                at += got;
            }
            output[at] = 0;
        }
    }
    CloseHandle(read);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
}
// --test AD icin derle+calistir komutu; ilk satiri test yoksa 125 (atla).
static void BisectTestCommand(const char* name, char* out, size_t cap) {
    sprintf_s(
        out, cap,
        "(if not exist tests\\%s.c exit /b 125) && (if not exist build\\bisect mkdir build\\bisect) && xcopy data build\\bisect\\data\\ /E /I /Y /Q >nul && call tools\\compiler.bat >nul 2>&1 && "
        "cl /nologo /std:c17 /utf-8 /W4 /WX /Od tests\\%s.c /Fo:build\\bisect\\test.obj /Fe:build\\bisect\\test.exe /link /incremental:no ole32.lib windowscodecs.lib >nul && .\\build\\bisect\\test.exe",
        name, name);
}
// Gecici worktree yolu.
static void BisectTemp(wchar_t* out, size_t cap, const char* tag) {
    wchar_t base[1024];
    GetTempPathW(1024, base);
    swprintf_s(out, cap, L"%lsmag-bisect-%hs-%lu", base, tag, GetCurrentProcessId());
}
// Commit aramasi: repo'da gecici worktree, git bisect run. result: "sha konu" (ilk kotu commit).
static bool BisectCommits(const wchar_t* repo, const char* good, const char* bad, const char* command, char* result, size_t cap) {
    static char output[65536];
    char line[4600];
    wchar_t tree[1100], step[1100];
    bool ok = false;
    result[0] = 0;
    BisectTemp(tree, 1100, "commits");
    swprintf_s(step, 1100, L"%ls.bat", tree);
    // Adim betigi worktree disinda: commit gecislerini kirletmez.
    FILE* f = NULL;
    if (_wfopen_s(&f, step, L"wb") || !f) {
        strcpy_s(result, cap, "cannot write step script");
        return false;
    }
    fprintf(f, "@echo off\r\n%s\r\nexit /b %%errorlevel%%\r\n", command);
    fclose(f);
    sprintf_s(line, sizeof(line), "git worktree add --detach \"%ls\" %s", tree, bad);
    if (BisectShell(repo, line, output, sizeof(output))) {
        sprintf_s(result, cap, "git worktree add failed: %.200s", output);
        DeleteFileW(step);
        return false;
    }
    // Uclar SHA'ya cozulur (HEAD kontrol sirasinda yer degistirir).
    char good_sha[64] = "", bad_sha[64] = "";
    sprintf_s(line, sizeof(line), "git rev-parse %s", good);
    if (!BisectShell(tree, line, good_sha, sizeof(good_sha))) {
        good_sha[40] = 0;
        good = good_sha;
    }
    sprintf_s(line, sizeof(line), "git rev-parse %s", bad);
    if (!BisectShell(tree, line, bad_sha, sizeof(bad_sha))) {
        bad_sha[40] = 0;
        bad = bad_sha;
    }
    // Uclar: kotu commit testi bozmali, iyi commit gecmeli (yoksa arama anlamsiz).
    bool bad_fails = BisectShell(tree, command, NULL, 0) != 0;
    sprintf_s(line, sizeof(line), "git checkout -q --detach %s", good);
    bool good_passes = !BisectShell(tree, line, NULL, 0) && BisectShell(tree, command, NULL, 0) == 0;
    sprintf_s(line, sizeof(line), "git checkout -q --detach %s", bad);
    BisectShell(tree, line, NULL, 0);
    if (!bad_fails)
        sprintf_s(result, cap, "the test passes at %s - nothing to find", bad);
    else if (!good_passes)
        sprintf_s(result, cap, "the test already fails at the good commit %s - choose an older good commit", good);
    else if (sprintf_s(line, sizeof(line), "git bisect start %s %s", bad, good), BisectShell(tree, line, output, sizeof(output)))
        sprintf_s(result, cap, "git bisect start failed: %.200s", output);
    else {
        char script[1200];
        sprintf_s(script, sizeof(script), "%ls", step);
        for (char* c = script; *c; ++c)
            if (*c == '\\') *c = '/';
        sprintf_s(line, sizeof(line), "git bisect run \"%s\"", script);
        // git surumune gore "is the first bad commit" ya da "is the first 'bad' commit".
        BisectShell(tree, line, output, sizeof(output));
        const char* hit = strstr(output, " is the first bad commit");
        if (!hit) hit = strstr(output, " is the first 'bad' commit");
        if (hit) {
            const char* begin = hit;
            while (begin > output && begin[-1] != '\n') --begin;
            char sha[64] = {0};
            size_t n = (size_t)(hit - begin);
            if (n < sizeof(sha)) {
                memcpy(sha, begin, n);
                sprintf_s(line, sizeof(line), "git log -1 --format=\"%%h %%s\" %s", sha);
                char subject[512];
                if (!BisectShell(tree, line, subject, sizeof(subject))) {
                    size_t l = strlen(subject);
                    while (l && (subject[l - 1] == '\n' || subject[l - 1] == '\r')) subject[--l] = 0;
                    strcpy_s(result, cap, subject);
                    ok = true;
                }
            }
        } else {
            size_t len = strlen(output);
            sprintf_s(result, cap, "no first bad commit found (good commit may already fail, or the range has skips): %.300s",
                      len > 300 ? output + len - 300 : output);
        }
    }
    BisectShell(tree, "git bisect reset", NULL, 0);
    sprintf_s(line, sizeof(line), "git worktree remove --force \"%ls\"", tree);
    BisectShell(repo, line, NULL, 0);
    BisectShell(repo, "git worktree prune", NULL, 0);
    DeleteFileW(step);
    return ok;
}
// Icerik aramasi: commit edilmemis degisikliklerden (degismis, yeni, silinmis dosya) testi bozan tek dosya.
// Gecici worktree HEAD'de; her denemede dosyalarin bir yarisi uygulanir.
static char bisect_paths[512][260];
static char bisect_state[512];
static int bisect_count;
static bool BisectApply(const wchar_t* repo, const wchar_t* tree, const int* pick, int n) {
    BisectShell(tree, "git checkout -q -- . && git clean -fdq", NULL, 0);
    for (int i = 0; i < n; ++i) {
        const char* path = bisect_paths[pick[i]];
        wchar_t from[1400], to[1400];
        swprintf_s(from, 1400, L"%ls\\%hs", repo, path);
        swprintf_s(to, 1400, L"%ls\\%hs", tree, path);
        for (wchar_t* c = to; *c; ++c)
            if (*c == L'/') *c = L'\\';
        for (wchar_t* c = from; *c; ++c)
            if (*c == L'/') *c = L'\\';
        if (bisect_state[pick[i]] == 'D') {
            DeleteFileW(to);
            continue;
        }
        wchar_t dir[1400];
        wcscpy_s(dir, 1400, to);
        for (wchar_t* c = dir + wcslen(tree) + 1; *c; ++c)
            if (*c == L'\\') {
                *c = 0;
                CreateDirectoryW(dir, NULL);
                *c = L'\\';
            }
        if (!CopyFileW(from, to, FALSE)) return false;
    }
    return true;
}
static bool BisectContent(const wchar_t* repo, const char* command, char* result, size_t cap) {
    static char output[65536];
    char line[1400];
    wchar_t tree[1100];
    result[0] = 0;
    bisect_count = 0;
    if (BisectShell(repo, "git status --porcelain=v1 -uall", output, sizeof(output))) {
        strcpy_s(result, cap, "git status failed");
        return false;
    }
    for (char* p = output; *p && bisect_count < 512;) {
        char* end = strchr(p, '\n');
        if (end) *end = 0;
        size_t len = strlen(p);
        if (len && p[len - 1] == '\r') p[--len] = 0;
        if (len > 3) {
            const char* path = p + 3;
            const char* arrow = strstr(path, " -> ");
            if (arrow) path = arrow + 4;
            if (strlen(path) < 260 && path[0] != '"') {
                strcpy_s(bisect_paths[bisect_count], 260, path);
                bisect_state[bisect_count] = p[1] == 'D' || p[0] == 'D' ? 'D' : 'M';
                ++bisect_count;
            }
        }
        if (!end) break;
        p = end + 1;
    }
    if (!bisect_count) {
        strcpy_s(result, cap, "no uncommitted changes");
        return false;
    }
    BisectTemp(tree, 1100, "content");
    sprintf_s(line, sizeof(line), "git worktree add --detach \"%ls\" HEAD", tree);
    if (BisectShell(repo, line, output, sizeof(output))) {
        sprintf_s(result, cap, "git worktree add failed: %.200s", output);
        return false;
    }
    int all[512], candidates[512], n = bisect_count;
    for (int i = 0; i < n; ++i) all[i] = candidates[i] = i;
    bool ok = false;
    if (!BisectApply(repo, tree, all, 0) || BisectShell(tree, command, NULL, 0) != 0)
        strcpy_s(result, cap, "the test already fails without the changes (HEAD) - use --commits");
    else if (!BisectApply(repo, tree, all, n) || BisectShell(tree, command, NULL, 0) == 0)
        strcpy_s(result, cap, "the test passes with all changes applied - nothing to find");
    else {
        while (n > 1) {
            int half = n / 2;
            if (!BisectApply(repo, tree, candidates, half)) break;
            if (BisectShell(tree, command, NULL, 0) != 0)
                n = half;
            else {
                memmove(candidates, candidates + half, (size_t)(n - half) * sizeof(int));
                n -= half;
            }
        }
        // Tek basina bozuyor mu? Bozmuyorsa birden cok degisikligin birlesimi (ozet olarak bildirilir).
        if (n == 1 && BisectApply(repo, tree, candidates, 1) && BisectShell(tree, command, NULL, 0) != 0) {
            sprintf_s(result, cap, "%s (%s)", bisect_paths[candidates[0]],
                      bisect_state[candidates[0]] == 'D' ? "deleted" : "changed");
            ok = true;
        } else
            strcpy_s(result, cap, "no single file breaks the test alone; the failure needs several changes together");
    }
    sprintf_s(line, sizeof(line), "git worktree remove --force \"%ls\"", tree);
    BisectShell(repo, line, NULL, 0);
    BisectShell(repo, "git worktree prune", NULL, 0);
    return ok;
}
#ifndef BISECT_LIBRARY
int main(int argc, char** argv) {
    char command[1400] = "build.bat --no-run", result[700];
    const char* good = NULL;
    const char* bad = "HEAD";
    int mode = 0;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--commits") && i + 1 < argc) {
            mode = 1;
            good = argv[++i];
            if (i + 1 < argc && argv[i + 1][0] != '-') bad = argv[++i];
        } else if (!strcmp(argv[i], "--content"))
            mode = 2;
        else if (!strcmp(argv[i], "--test") && i + 1 < argc)
            BisectTestCommand(argv[++i], command, sizeof(command));
        else if (!strcmp(argv[i], "--cmd") && i + 1 < argc)
            strcpy_s(command, sizeof(command), argv[++i]);
        else
            mode = 0;
    }
    if (!mode) {
        puts(
            "Usage: bisect.exe --commits GOOD [BAD] [--test NAME | --cmd \"COMMAND\"]\n       bisect.exe --content [--test NAME | --cmd \"COMMAND\"]");
        return 2;
    }
    wchar_t repo[1024];
    GetCurrentDirectoryW(1024, repo);
    printf("MAG BISECT / %s / test: %s\n", mode == 1 ? "commits" : "content", command);
    bool ok = mode == 1 ? BisectCommits(repo, good, bad, command, result, sizeof(result))
                        : BisectContent(repo, command, result, sizeof(result));
    printf("%s %s\n", ok ? (mode == 1 ? "FIRST BAD COMMIT:" : "BREAKING CHANGE:") : "NOT FOUND:", result);
    CreateDirectoryW(L"build", NULL);
    FILE* f = NULL;
    if (!fopen_s(&f, "build\\bisect_report.txt", "wb") && f) {
        fprintf(f, "%s %s\n", ok ? (mode == 1 ? "FIRST BAD COMMIT:" : "BREAKING CHANGE:") : "NOT FOUND:", result);
        fclose(f);
    }
    return ok ? 0 : 1;
}
#endif
