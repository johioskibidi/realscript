/* RealScriptInstaller.exe - installs RealScript for the current user and
   adds the 'realscript' command to PATH, so it works in any terminal. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void join(char *out, const char *a, const char *b) {
    size_t la = strlen(a);
    if (la > 0 && (a[la - 1] == '\\' || a[la - 1] == '/')) sprintf(out, "%s%s", a, b);
    else sprintf(out, "%s\\%s", a, b);
}
static void exe_dir(const char *path, char *out) {
    size_t i, n = strlen(path), cut = 0;
    for (i = 0; i < n; i++) if (path[i] == '\\' || path[i] == '/') cut = i;
    memcpy(out, path, cut);
    out[cut] = 0;
}
static void copy_dir(const char *from, const char *to) {
    WIN32_FIND_DATAA fd;
    char pat[MAX_PATH], src[MAX_PATH], dst[MAX_PATH];
    HANDLE h;
    CreateDirectoryA(to, 0);
    join(pat, from, "*");
    h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
        join(src, from, fd.cFileName);
        join(dst, to, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) copy_dir(src, dst);
        else CopyFileA(src, dst, FALSE);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}
static void add_to_path(const char *dir) {
    HKEY key;
    DWORD type = 0, size = 0;
    char *old, *neu;
    size_t n;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Environment", 0, KEY_READ | KEY_SET_VALUE, &key) != ERROR_SUCCESS) {
        printf("Could not open the user environment. Add this folder to PATH yourself:\n  %s\n", dir);
        return;
    }
    RegQueryValueExA(key, "Path", 0, &type, 0, &size);
    if (size > 100000) size = 0;
    old = (char *)malloc(size + 2);
    old[0] = 0;
    if (size > 0) RegQueryValueExA(key, "Path", 0, &type, (LPBYTE)old, &size);
    if (strstr(old, dir)) {
        printf("PATH already has: %s\n", dir);
        RegCloseKey(key);
        return;
    }
    n = strlen(old);
    neu = (char *)malloc(n + strlen(dir) + 4);
    strcpy(neu, old);
    if (n > 0 && neu[n - 1] != ';') strcat(neu, ";");
    strcat(neu, dir);
    if (RegSetValueExA(key, "Path", 0, REG_SZ, (const BYTE *)neu, (DWORD)strlen(neu) + 1) != ERROR_SUCCESS) {
        printf("Could not update PATH. Add this folder to PATH yourself:\n  %s\n", dir);
    } else {
        printf("Added to PATH: %s\n", dir);
        SendMessageTimeoutA(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)"Environment", SMTO_ABORTIFHUNG, 5000, 0);
    }
    RegCloseKey(key);
}

int main(void) {
    char exe[MAX_PATH], src[MAX_PATH], lad[MAX_PATH], root[MAX_PATH], bin[MAX_PATH];
    char from[MAX_PATH], to[MAX_PATH];
    const char *p;
    printf("RealScript Installer 1.14.0\n\n");
    GetModuleFileNameA(0, exe, MAX_PATH);
    exe_dir(exe, src);
    p = getenv("LOCALAPPDATA");
    if (!p || !p[0]) p = getenv("USERPROFILE");
    if (!p || !p[0]) { printf("I can not find your user folder.\n"); return 1; }
    strncpy(lad, p, MAX_PATH - 1);
    lad[MAX_PATH - 1] = 0;
    join(root, lad, "RealScript");
    join(bin, root, "bin");
    CreateDirectoryA(root, 0);
    CreateDirectoryA(bin, 0);

    join(from, src, "realscript.exe");
    join(to, bin, "realscript.exe");
    if (!CopyFileA(from, to, FALSE)) {
        printf("I could not find realscript.exe next to this installer.\nPut RealScriptInstaller.exe and realscript.exe in the same folder.\n");
        return 1;
    }
    printf("Installed: %s\n", to);
    join(from, src, "RealScriptAgent.exe");
    join(to, bin, "RealScriptAgent.exe");
    if (CopyFileA(from, to, FALSE)) printf("Installed: %s\n", to);
    join(from, src, "RealUSB.exe");
    join(to, bin, "RealUSB.exe");
    if (CopyFileA(from, to, FALSE)) printf("Installed: %s\n", to);

    join(from, src, "RealScript-Guide.md");
    join(to, root, "RealScript-Guide.md");
    CopyFileA(from, to, FALSE);
    join(from, src, "README.md");
    join(to, root, "README.md");
    CopyFileA(from, to, FALSE);
    join(from, src, "examples");
    join(to, root, "examples");
    copy_dir(from, to);
    join(from, src, "extensions");
    join(to, root, "extensions");
    copy_dir(from, to);
    join(from, src, "compiler");
    join(to, root, "compiler");
    copy_dir(from, to);
    join(from, src, "engine");
    join(to, root, "engine");
    copy_dir(from, to);
    join(from, src, "realscript");
    join(to, root, "realscript");
    CopyFileA(from, to, FALSE);

    add_to_path(bin);
    printf("\nRealScript is ready.\n");
    printf("Close this window and open a NEW terminal (Command Prompt or PowerShell).\n");
    printf("Then type:\n");
    printf("  realscript help\n");
    printf("  realscript filename.rs run\n");
    printf("\nPress Enter to close.\n");
    getchar();
    return 0;
}
