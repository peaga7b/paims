// Atualização automática do P'Aims (Windows): confere version.txt no GitHub,
// baixa o PAims.exe novo, troca o executável e reinicia.
#include "updater.h"
#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define UPD_HOST L"raw.githubusercontent.com"
#define UPD_VER  L"/peaga7b/paims/main/version.txt"
#define UPD_EXE  L"/peaga7b/paims/main/dist/PAims.exe"

static volatile LONG st = UPD_IDLE;
static char cur[16], remote[16];
static wchar_t exePath[MAX_PATH], newPath[MAX_PATH], oldPath[MAX_PATH];

static int Get(const wchar_t *path, char **out, DWORD *len) {
    *out = NULL; *len = 0;
    HINTERNET s = WinHttpOpen(L"PAims-Updater", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0);
    if (!s) return 0;
    WinHttpSetTimeouts(s, 5000, 5000, 10000, 30000);
    HINTERNET c = WinHttpConnect(s, UPD_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path, NULL, NULL, NULL, WINHTTP_FLAG_SECURE) : NULL;
    int ok = 0;
    if (r && WinHttpSendRequest(r, NULL, 0, NULL, 0, 0, 0) && WinHttpReceiveResponse(r, NULL)) {
        DWORD code = 0, sz = sizeof code;
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &code, &sz, NULL);
        if (code == 200) {
            size_t cap = 1 << 16, n = 0; char *buf = malloc(cap); DWORD avail = 0;
            while (buf && WinHttpQueryDataAvailable(r, &avail) && avail) {
                if (n + avail + 1 > cap) { while (n + avail + 1 > cap) cap *= 2; char *nb = realloc(buf, cap); if (!nb) { free(buf); buf = NULL; break; } buf = nb; }
                DWORD rd = 0; if (!WinHttpReadData(r, buf + n, avail, &rd)) break; n += rd;
            }
            if (buf) { buf[n] = 0; *out = buf; *len = (DWORD)n; ok = 1; }
        }
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return ok;
}
static int VerCmp(const char *a, const char *b) {
    int a1 = 0, a2 = 0, a3 = 0, b1 = 0, b2 = 0, b3 = 0;
    sscanf(a, "%d.%d.%d", &a1, &a2, &a3); sscanf(b, "%d.%d.%d", &b1, &b2, &b3);
    if (a1 != b1) return a1 - b1; if (a2 != b2) return a2 - b2; return a3 - b3;
}
static DWORD WINAPI Worker(LPVOID p) {
    (void)p; char *v = NULL; DWORD n = 0;
    if (!Get(UPD_VER, &v, &n)) { InterlockedExchange(&st, UPD_FAIL); return 0; }
    int k = 0; for (DWORD i = 0; i < n && k < 15; i++) if ((v[i] >= '0' && v[i] <= '9') || v[i] == '.') remote[k++] = v[i];
    remote[k] = 0; free(v);
    if (!k || VerCmp(remote, cur) <= 0) { InterlockedExchange(&st, UPD_LATEST); return 0; }
    InterlockedExchange(&st, UPD_DOWNLOADING);
    char *exe = NULL;
    if (!Get(UPD_EXE, &exe, &n) || n < 100000 || exe[0] != 'M' || exe[1] != 'Z') { free(exe); InterlockedExchange(&st, UPD_FAIL); return 0; }
    FILE *f = _wfopen(newPath, L"wb"); int ok = f && fwrite(exe, 1, n, f) == n; if (f) fclose(f); free(exe);
    InterlockedExchange(&st, ok ? UPD_READY : UPD_FAIL);
    return 0;
}
void UpdStart(const char *version) {
    strncpy(cur, version, 15);
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    wcscpy(newPath, exePath); wcscat(newPath, L".new");
    wcscpy(oldPath, exePath); wcscat(oldPath, L".old");
    DeleteFileW(oldPath); DeleteFileW(newPath);
    InterlockedExchange(&st, UPD_CHECKING);
    HANDLE h = CreateThread(NULL, 0, Worker, NULL, 0, NULL); if (h) CloseHandle(h); else st = UPD_FAIL;
}
int UpdState(void) { return (int)st; }
const char *UpdRemote(void) { return remote; }
int UpdApplyAndRestart(void) {
    if (st != UPD_READY) return 0;
    if (!MoveFileExW(exePath, oldPath, MOVEFILE_REPLACE_EXISTING)) return 0;
    if (!MoveFileExW(newPath, exePath, MOVEFILE_REPLACE_EXISTING)) { MoveFileExW(oldPath, exePath, MOVEFILE_REPLACE_EXISTING); return 0; }
    STARTUPINFOW si; PROCESS_INFORMATION pi; ZeroMemory(&si, sizeof si); si.cb = sizeof si; ZeroMemory(&pi, sizeof pi);
    if (CreateProcessW(exePath, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return 1; }
    return 0;
}
#else
void UpdStart(const char *version) { (void)version; }
int UpdState(void) { return UPD_IDLE; }
const char *UpdRemote(void) { return ""; }
int UpdApplyAndRestart(void) { return 0; }
#endif
