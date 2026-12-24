// ======================================================================
//  EA FC 27 Limpo - Instalador (Win32 nativo, C++)
//  Cria os arquivos mestres limpos do fcsetup.ini, a pasta "FC27 Limpo"
//  e os atalhos da Area de Trabalho para abrir o EA SPORTS FC 27 limpo.
//  Licenca MIT.
// ======================================================================
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <cstdio>
#include <cwchar>
#include <cstring>

// ---------------------------------------------------------------- IDs
enum {
    IDC_GAMEEDIT = 1001, IDC_BROWSE, IDC_DETECT,
    IDC_RES, IDC_HZ1, IDC_CHK2, IDC_HZ2,
    IDC_WARN, IDC_INSTALL, IDC_UNINSTALL, IDC_STATUS,
    IDC_LBL_DATA, IDC_LBL_MON
};

static HINSTANCE g_hInst;
static HWND g_hWnd;
static HFONT g_font, g_fontBold, g_fontTitle;
static UINT g_dpi = 96;
static int S(int v) { return MulDiv(v, (int)g_dpi, 96); }

struct Mode { int w, h, hz; };
static std::vector<Mode> g_modes;
static int g_curW = 0, g_curH = 0, g_curHz = 0;
static std::vector<std::pair<int,int>> g_resList;   // resolucoes no combo
static std::vector<int> g_hzList1, g_hzList2;       // hz no combo

static const int kCommonHz[] = {60, 75, 100, 120, 144, 165, 180, 200, 240, 280, 300, 325};
static const int kCommonRes[][2] = {{1920,1080},{2560,1440},{3840,2160},{1600,900},{1366,768},{1280,720}};

// ------------------------------------------------------------ strings
static std::wstring Fmt(const wchar_t* f, ...) {
    wchar_t buf[2048];
    va_list ap; va_start(ap, f);
    _vsnwprintf(buf, 2047, f, ap);
    va_end(ap); buf[2047] = 0;
    return buf;
}

static std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, NULL, NULL);
    return s;
}

static std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

static std::string ToCRLF(const std::string& in) {
    std::string out;
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '\n' && (i == 0 || in[i-1] != '\r')) out += '\r';
        out += in[i];
    }
    return out;
}

static void ReplaceAll(std::string& s, const std::string& from, const std::string& to) {
    if (from.empty()) return;
    size_t p = 0;
    while ((p = s.find(from, p)) != std::string::npos) { s.replace(p, from.size(), to); p += to.size(); }
}

static std::wstring Join(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    if (a.back() == L'\\') return a + b;
    return a + L"\\" + b;
}

static bool FileExists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
static bool DirExists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool EnsureDir(const std::wstring& p) {
    if (DirExists(p)) return true;
    int r = SHCreateDirectoryExW(NULL, p.c_str(), NULL);
    return r == ERROR_SUCCESS || r == ERROR_ALREADY_EXISTS || DirExists(p);
}

static std::wstring KnownFolder(REFKNOWNFOLDERID id) {
    PWSTR p = NULL; std::wstring r;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_CREATE, NULL, &p)) && p) { r = p; CoTaskMemFree(p); }
    return r;
}

static std::wstring EnvVar(const wchar_t* n) {
    wchar_t buf[MAX_PATH * 2]; DWORD k = GetEnvironmentVariableW(n, buf, MAX_PATH * 2);
    return (k && k < MAX_PATH * 2) ? std::wstring(buf) : L"";
}

static std::string LoadResText(int id) {
    HRSRC h = FindResourceW(g_hInst, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!h) return "";
    HGLOBAL g = LoadResource(g_hInst, h);
    DWORD n = SizeofResource(g_hInst, h);
    const char* p = (const char*)LockResource(g);
    std::string s(p, n);
    if (s.size() >= 3 && (unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF) s.erase(0, 3);
    return s;
}

static bool WriteBytes(const std::wstring& path, const std::string& data) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, data.data(), (DWORD)data.size(), &wr, NULL);
    CloseHandle(h);
    return ok && wr == data.size();
}

static bool WriteTextFile(const std::wstring& path, const std::string& utf8, bool bom) {
    std::string d;
    if (bom) d += "\xEF\xBB\xBF";
    d += ToCRLF(utf8);
    return WriteBytes(path, d);
}

static void ClearReadOnly(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_READONLY))
        SetFileAttributesW(p.c_str(), a & ~FILE_ATTRIBUTE_READONLY);
}

// ------------------------------------------------------------ pastas
static std::wstring FcDataDir() {
    std::wstring la = KnownFolder(FOLDERID_LocalAppData);
    if (la.empty()) la = EnvVar(L"LOCALAPPDATA");
    return Join(la, L"EA SPORTS FC 27");
}
static std::wstring DesktopDir() {
    std::wstring d = KnownFolder(FOLDERID_Desktop);
    if (d.empty()) d = Join(EnvVar(L"USERPROFILE"), L"Desktop");
    return d;
}
static std::wstring ToolsDir() { return Join(DesktopDir(), L"FC27 Limpo"); }

static bool FolderHasGame(const std::wstring& dir) {
    if (dir.empty() || !DirExists(dir)) return false;
    if (FileExists(Join(dir, L"FC27.exe"))) return true;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(Join(dir, L"FC27*.exe").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) { FindClose(h); return true; }
    return false;
}

static std::wstring RegString(HKEY root, const wchar_t* sub, const wchar_t* name) {
    HKEY k; std::wstring r;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | KEY_WOW64_32KEY, &k) == ERROR_SUCCESS ||
        RegOpenKeyExW(root, sub, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        wchar_t buf[MAX_PATH * 2]; DWORD sz = sizeof(buf), type = 0;
        if (RegQueryValueExW(k, name, NULL, &type, (LPBYTE)buf, &sz) == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ)) {
            buf[(sz / sizeof(wchar_t)) < MAX_PATH * 2 ? sz / sizeof(wchar_t) : MAX_PATH * 2 - 1] = 0;
            r = buf;
            while (!r.empty() && r.back() == 0) r.pop_back();
            for (auto& c : r) if (c == L'/') c = L'\\';
        }
        RegCloseKey(k);
    }
    return r;
}

static std::vector<std::wstring> SteamLibraries() {
    std::vector<std::wstring> libs;
    std::wstring sp = RegString(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
    if (sp.empty()) sp = RegString(HKEY_LOCAL_MACHINE, L"Software\\Valve\\Steam", L"InstallPath");
    if (sp.empty()) return libs;
    libs.push_back(sp);
    std::wstring vdf = Join(sp, L"steamapps\\libraryfolders.vdf");
    HANDLE h = CreateFileW(vdf.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD sz = GetFileSize(h, NULL), rd = 0;
        if (sz > 0 && sz < 4 * 1024 * 1024) {
            std::string txt(sz, 0);
            ReadFile(h, &txt[0], sz, &rd, NULL);
            std::wstring w = Utf8ToWide(txt);
            size_t p = 0;
            while ((p = w.find(L"\"path\"", p)) != std::wstring::npos) {
                p += 6;
                size_t a = w.find(L'"', p); if (a == std::wstring::npos) break;
                size_t b = w.find(L'"', a + 1); if (b == std::wstring::npos) break;
                std::wstring path = w.substr(a + 1, b - a - 1);
                std::wstring clean;
                for (size_t i = 0; i < path.size(); ++i) {
                    if (path[i] == L'\\' && i + 1 < path.size() && path[i+1] == L'\\') { clean += L'\\'; ++i; }
                    else if (path[i] == L'/') clean += L'\\';
                    else clean += path[i];
                }
                libs.push_back(clean);
                p = b + 1;
            }
        }
        CloseHandle(h);
    }
    return libs;
}

static std::wstring DetectGameDir() {
    std::vector<std::wstring> cands;
    const wchar_t* names[] = {L"EA SPORTS FC 27", L"EA SPORTS FC\u2122 27"};
    for (wchar_t d = L'C'; d <= L'Z'; ++d) {
        std::wstring root = std::wstring(1, d) + L":\\";
        if (GetDriveTypeW(root.c_str()) != DRIVE_FIXED) continue;
        for (auto n : names) {
            cands.push_back(root + L"Program Files\\EA Games\\" + n);
            cands.push_back(root + L"Program Files (x86)\\EA Games\\" + n);
            cands.push_back(root + L"Program Files\\Steam\\steamapps\\common\\" + n);
            cands.push_back(root + L"Program Files (x86)\\Steam\\steamapps\\common\\" + n);
            cands.push_back(root + L"SteamLibrary\\steamapps\\common\\" + n);
            cands.push_back(root + L"Steam\\steamapps\\common\\" + n);
            cands.push_back(root + L"Program Files\\Epic Games\\" + n);
            cands.push_back(root + L"Epic Games\\" + n);
            cands.push_back(root + L"Games\\" + n);
            cands.push_back(root + L"EA Games\\" + n);
            cands.push_back(root + n);
        }
    }
    for (auto& lib : SteamLibraries())
        for (auto n : names) cands.push_back(Join(lib, std::wstring(L"steamapps\\common\\") + n));
    for (auto& c : cands) if (FolderHasGame(c)) return c;
    return L"";
}

// ------------------------------------------------------------ monitor
static int NormalizeHz(int hz) {
    for (int k : kCommonHz) if (hz == k - 1) return k;   // 59 -> 60, 143 -> 144...
    return hz;
}

static void ReadMonitor() {
    g_modes.clear();
    DEVMODEW dm; ZeroMemory(&dm, sizeof(dm)); dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm)) {
        g_curW = (int)dm.dmPelsWidth; g_curH = (int)dm.dmPelsHeight; g_curHz = NormalizeHz((int)dm.dmDisplayFrequency);
        if (g_curHz <= 1) g_curHz = 0;
    }
    for (int i = 0;; ++i) {
        ZeroMemory(&dm, sizeof(dm)); dm.dmSize = sizeof(dm);
        if (!EnumDisplaySettingsW(NULL, i, &dm)) break;
        if (dm.dmBitsPerPel < 32) continue;
        Mode m{(int)dm.dmPelsWidth, (int)dm.dmPelsHeight, NormalizeHz((int)dm.dmDisplayFrequency)};
        if (m.hz <= 1) continue;
        bool dup = false;
        for (auto& e : g_modes) if (e.w == m.w && e.h == m.h && e.hz == m.hz) { dup = true; break; }
        if (!dup) g_modes.push_back(m);
    }
}

static std::set<int> SupportedHzFor(int w, int h) {
    std::set<int> s;
    for (auto& m : g_modes) if (m.w == w && m.h == h) s.insert(m.hz);
    if (s.empty()) for (auto& m : g_modes) s.insert(m.hz);
    return s;
}

// ------------------------------------------------------------ UI helpers
static HWND Ctrl(int id) { return GetDlgItem(g_hWnd, id); }
static void SetText(int id, const std::wstring& t) { SetWindowTextW(Ctrl(id), t.c_str()); }
static std::wstring GetText(int id) {
    int n = GetWindowTextLengthW(Ctrl(id));
    std::wstring s(n + 1, 0);
    GetWindowTextW(Ctrl(id), &s[0], n + 1);
    s.resize(n);
    return s;
}
static int ComboSel(int id) { return (int)SendMessageW(Ctrl(id), CB_GETCURSEL, 0, 0); }

static HWND Make(const wchar_t* cls, const wchar_t* txt, DWORD style, int x, int y, int w, int h, int id, DWORD ex = 0) {
    HWND c = CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(h), g_hWnd, (HMENU)(INT_PTR)id, g_hInst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    return c;
}

static int SelectedRes(int& w, int& h) {
    int i = ComboSel(IDC_RES);
    if (i < 0 || i >= (int)g_resList.size()) { w = 1920; h = 1080; return -1; }
    w = g_resList[i].first; h = g_resList[i].second; return i;
}
static int SelectedHz(int comboId, const std::vector<int>& list) {
    int i = ComboSel(comboId);
    if (i < 0 || i >= (int)list.size()) return 0;
    return list[i];
}

static void FillHzCombo(int comboId, std::vector<int>& list, int keepHz) {
    int w, h; SelectedRes(w, h);
    std::set<int> sup = SupportedHzFor(w, h);
    std::set<int> all;
    for (int k : kCommonHz) all.insert(k);
    for (int k : sup) if (k >= 24 && k <= 1000) all.insert(k);
    if (g_curHz >= 24) all.insert(g_curHz);
    SendMessageW(Ctrl(comboId), CB_RESETCONTENT, 0, 0);
    list.clear();
    int sel = -1, bestDiff = 1 << 30;
    for (int hz : all) {
        std::wstring t = Fmt(L"%d Hz", hz);
        if (sup.count(hz)) t += L"   \u2713 seu monitor suporta";
        SendMessageW(Ctrl(comboId), CB_ADDSTRING, 0, (LPARAM)t.c_str());
        list.push_back(hz);
    }
    int want = keepHz > 0 ? keepHz : g_curHz;
    for (size_t i = 0; i < list.size(); ++i) {
        int d = abs(list[i] - want);
        if (d < bestDiff) { bestDiff = d; sel = (int)i; }
    }
    if (sel >= 0) SendMessageW(Ctrl(comboId), CB_SETCURSEL, sel, 0);
}

static void UpdateWarning() {
    int w, h; SelectedRes(w, h);
    std::set<int> sup = SupportedHzFor(w, h);
    std::wstring msg;
    int hz1 = SelectedHz(IDC_HZ1, g_hzList1);
    bool alt = SendMessageW(Ctrl(IDC_CHK2), BM_GETCHECK, 0, 0) == BST_CHECKED;
    int hz2 = SelectedHz(IDC_HZ2, g_hzList2);
    if (hz1 && !sup.empty() && !sup.count(hz1))
        msg += Fmt(L"\u26A0 Aten\u00E7\u00E3o: o seu monitor n\u00E3o mostrou %d Hz em %dx%d. Voc\u00EA pode instalar mesmo assim, mas confira no manual do monitor.\n", hz1, w, h);
    if (alt && hz2 && !sup.empty() && !sup.count(hz2))
        msg += Fmt(L"\u26A0 Aten\u00E7\u00E3o: o seu monitor n\u00E3o mostrou %d Hz (2\u00AA op\u00E7\u00E3o) em %dx%d.\n", hz2, w, h);
    if (alt && hz1 && hz1 == hz2)
        msg += L"\u26A0 A 2\u00AA op\u00E7\u00E3o est\u00E1 igual \u00E0 principal. Escolha outra frequ\u00EAncia ou desmarque a 2\u00AA op\u00E7\u00E3o.\n";
    SetText(IDC_WARN, msg);
}

static void UpdateAltEnabled() {
    bool alt = SendMessageW(Ctrl(IDC_CHK2), BM_GETCHECK, 0, 0) == BST_CHECKED;
    EnableWindow(Ctrl(IDC_HZ2), alt);
    UpdateWarning();
}

static std::wstring ResLabel(int w, int h) {
    const wchar_t* nick = L"";
    if (w == 1920 && h == 1080) nick = L"  (Full HD - padr\u00E3o)";
    else if (w == 2560 && h == 1440) nick = L"  (Quad HD)";
    else if (w == 3840 && h == 2160) nick = L"  (4K)";
    else if (w == 1280 && h == 720) nick = L"  (HD)";
    return Fmt(L"%d x %d%s", w, h, nick);
}

static void FillResCombo() {
    g_resList.clear();
    for (auto& r : kCommonRes) g_resList.push_back({r[0], r[1]});
    if (g_curW > 0 && g_curH > 0) {
        bool found = false;
        for (auto& r : g_resList) if (r.first == g_curW && r.second == g_curH) found = true;
        if (!found) g_resList.push_back({g_curW, g_curH});
    }
    SendMessageW(Ctrl(IDC_RES), CB_RESETCONTENT, 0, 0);
    int sel = 0;
    for (size_t i = 0; i < g_resList.size(); ++i) {
        std::wstring t = ResLabel(g_resList[i].first, g_resList[i].second);
        if (g_resList[i].first == g_curW && g_resList[i].second == g_curH) t += L"  \u2190 atual";
        SendMessageW(Ctrl(IDC_RES), CB_ADDSTRING, 0, (LPARAM)t.c_str());
        if (g_resList[i].first == g_curW && g_resList[i].second == g_curH) sel = (int)i;
    }
    SendMessageW(Ctrl(IDC_RES), CB_SETCURSEL, sel, 0);
}

static void ShowDetected() {
    std::wstring data = FcDataDir();
    SetText(IDC_LBL_DATA, Fmt(L"Pasta de dados do jogo: %s%s", data.c_str(), DirExists(data) ? L"" : L"  (ser\u00E1 criada)"));
    std::set<int> sup = SupportedHzFor(g_curW, g_curH);
    std::wstring hz;
    for (int k : sup) { if (!hz.empty()) hz += L", "; hz += Fmt(L"%d", k); }
    SetText(IDC_LBL_MON, Fmt(L"Monitor principal agora: %d x %d  em  %d Hz.   Frequ\u00EAncias que ele aceita: %s Hz", g_curW, g_curH, g_curHz, hz.empty() ? L"(não informado)" : hz.c_str()));
}

// ------------------------------------------------------------ atalhos
static bool CreateShortcut(const std::wstring& lnkPath, const std::wstring& target, const std::wstring& args,
                           const std::wstring& workDir, const std::wstring& icon, const std::wstring& desc) {
    IShellLinkW* sl = NULL;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl);
    if (FAILED(hr)) return false;
    sl->SetPath(target.c_str());
    sl->SetArguments(args.c_str());
    sl->SetWorkingDirectory(workDir.c_str());
    sl->SetDescription(desc.c_str());
    sl->SetShowCmd(SW_SHOWNORMAL);
    if (!icon.empty()) sl->SetIconLocation(icon.c_str(), 0);
    IPersistFile* pf = NULL;
    bool ok = false;
    if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, (void**)&pf))) {
        ok = SUCCEEDED(pf->Save(lnkPath.c_str(), TRUE));
        pf->Release();
    }
    sl->Release();
    return ok;
}

static std::wstring ShortcutName(int hz) { return Fmt(L"FC 27 (%dHz Limpo).lnk", hz); }
static std::wstring MasterName(int hz) { return Fmt(L"fcsetup.master_%dhz.ini", hz); }

static std::string MasterIni(int w, int h, int hz) {
    char b[2048];
    snprintf(b, sizeof(b),
        "// version = 102\n"
        "AUTODETECT_LEVEL = -1\n"
        "PERFORMANCE_PRESET = 2\n"
        "GRAPHICS_PRESET = 0\n"
        "GRAPHICS_QUALITY = 0\n"
        "LIGHTING_QUALITY = 0\n"
        "EFFECTS_QUALITY = 0\n"
        "CLOTH_QUALITY = 0\n"
        "GRASS_QUALITY = 0\n"
        "CROWD_QUALITY = 0\n"
        "TERRAIN_QUALITY = 0\n"
        "TERRAIN_DECORATION_QUALITY = 0\n"
        "DYNAMIC_AO_QUALITY = 0\n"
        "MOTION_BLUR = 0\n"
        "STRAND_BASED_HAIR = 0\n"
        "NIS_AT_FULL_FPS = 1\n"
        "USE_GOAL_NETS_3D = 0\n"
        "FUTURE_GEN_VISUALS = 0\n"
        "RESOLUTIONWIDTH = %d\n"
        "RESOLUTIONHEIGHT = %d\n"
        "RENDERING_SCALE = 1.0\n"
        "WAITFORVSYNC = 0\n"
        "REFRESH_RATE = %d\n"
        "MAX_FRAME_RATE_ENABLE = 0\n"
        "MAX_FRAME_RATE = 0\n"
        "FULLSCREEN = 1\n"
        "WINDOWED_BORDERLESS = 0\n"
        "FULLSCREEN_OUTPUT_INDEX = 0\n"
        "DYNAMIC_RESOLUTION = 0\n"
        "TARGET_FRAME_RATE = %d\n"
        "CONFIG_APP_LOCALE = en-US\n"
        "AUDIO_MIX_MODE = 0\n"
        "VOICECHAT = 1\n"
        "RESOLUTION_FOR_MONITOR_MODE_LIST =\n", w, h, hz, hz);
    return b;
}

static void DeleteGlob(const std::wstring& dir, const std::wstring& pattern) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(Join(dir, pattern).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            std::wstring p = Join(dir, fd.cFileName);
            ClearReadOnly(p);
            DeleteFileW(p.c_str());
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void Status(const std::wstring& s) { SetText(IDC_STATUS, s); UpdateWindow(Ctrl(IDC_STATUS)); }

// le atalhos.txt (um nome de atalho por linha), ignorando linhas vazias
static std::vector<std::string> ReadShortcutList(const std::wstring& path) {
    std::vector<std::string> out;
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return out;
    std::string data;
    char buf[4096]; DWORD rd = 0;
    while (ReadFile(h, buf, sizeof(buf), &rd, NULL) && rd > 0) data.append(buf, rd);
    CloseHandle(h);
    if (data.size() >= 3 && (unsigned char)data[0] == 0xEF && (unsigned char)data[1] == 0xBB && (unsigned char)data[2] == 0xBF) data.erase(0, 3);
    size_t start = 0;
    while (start <= data.size()) {
        size_t end = data.find('\n', start);
        if (end == std::string::npos) end = data.size();
        std::string line = data.substr(start, end - start);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
        size_t b = 0;
        while (b < line.size() && (line[b] == ' ' || line[b] == '\t')) ++b;
        line.erase(0, b);
        if (!line.empty()) {
            bool dup = false;
            for (const std::string& e : out) if (_stricmp(e.c_str(), line.c_str()) == 0) { dup = true; break; }
            if (!dup) out.push_back(line);
        }
        if (end == data.size()) break;
        start = end + 1;
    }
    return out;
}

// ------------------------------------------------------------ instalar
static void DoInstall() {
    std::wstring gameDir = GetText(IDC_GAMEEDIT);
    while (!gameDir.empty() && (gameDir.back() == L' ' || gameDir.back() == L'\\')) gameDir.pop_back();
    if (!FolderHasGame(gameDir)) {
        if (MessageBoxW(g_hWnd, L"N\u00E3o encontrei o FC27.exe nessa pasta.\n\nSe o jogo estiver em outro lugar, clique em \"Procurar...\" e escolha a pasta onde est\u00E1 o FC27.exe.\n\nQuer instalar mesmo assim? (os atalhos v\u00E3o usar essa pasta)",
                        L"EA FC 27 Limpo", MB_YESNO | MB_ICONWARNING) != IDYES) return;
    }
    int w, h; SelectedRes(w, h);
    int hz1 = SelectedHz(IDC_HZ1, g_hzList1);
    bool alt = SendMessageW(Ctrl(IDC_CHK2), BM_GETCHECK, 0, 0) == BST_CHECKED;
    int hz2 = SelectedHz(IDC_HZ2, g_hzList2);
    if (hz1 <= 0) { MessageBoxW(g_hWnd, L"Escolha a frequ\u00EAncia principal.", L"EA FC 27 Limpo", MB_ICONWARNING); return; }
    if (alt && hz2 == hz1) { MessageBoxW(g_hWnd, L"A 2\u00AA op\u00E7\u00E3o est\u00E1 igual \u00E0 principal.\nEscolha outra frequ\u00EAncia ou desmarque a 2\u00AA op\u00E7\u00E3o.", L"EA FC 27 Limpo", MB_ICONWARNING); return; }

    std::wstring data = FcDataDir();
    std::wstring tools = ToolsDir();
    std::wstring desk = DesktopDir();
    if (!EnsureDir(data)) { MessageBoxW(g_hWnd, Fmt(L"N\u00E3o consegui criar a pasta:\n%s", data.c_str()).c_str(), L"EA FC 27 Limpo", MB_ICONERROR); return; }
    if (!EnsureDir(tools)) { MessageBoxW(g_hWnd, Fmt(L"N\u00E3o consegui criar a pasta:\n%s", tools.c_str()).c_str(), L"EA FC 27 Limpo", MB_ICONERROR); return; }

    Status(L"Instalando...");
    std::wstring log;

    // 1) backup original (nunca sobrescreve um backup ja existente)
    std::wstring cur = Join(data, L"fcsetup.ini");
    std::wstring bak = Join(data, L"fcsetup.backup_original.ini");
    if (FileExists(bak)) log += L"\u2022 Backup original j\u00E1 existia (mantido).\n";
    else if (FileExists(cur)) {
        if (CopyFileW(cur.c_str(), bak.c_str(), TRUE)) log += L"\u2022 Backup do fcsetup.ini original criado.\n";
        else log += L"\u2022 Aviso: n\u00E3o consegui criar o backup do fcsetup.ini.\n";
    } else log += L"\u2022 N\u00E3o havia fcsetup.ini ainda (o jogo cria quando abre).\n";

    // 2) mestres
    std::vector<int> hzs = {hz1};
    if (alt && hz2 > 0) hzs.push_back(hz2);

    // reinstalar ADICIONA: nao apaga mestres, atalhos nem scripts de outras frequencias ja instaladas.
    // So os arquivos das frequencias escolhidas nesta vez sao regravados (abaixo).
    // Tudo so e removido quando a pessoa clica em Desinstalar.

    for (int hz : hzs) {
        std::wstring mp = Join(data, MasterName(hz));
        if (!WriteTextFile(mp, MasterIni(w, h, hz), false)) {
            MessageBoxW(g_hWnd, Fmt(L"N\u00E3o consegui gravar:\n%s", mp.c_str()).c_str(), L"EA FC 27 Limpo", MB_ICONERROR);
            Status(L"Erro ao instalar."); return;
        }
        log += Fmt(L"\u2022 Arquivo mestre %s criado.\n", MasterName(hz).c_str());
    }
    // aplica o mestre principal agora
    ClearReadOnly(cur);
    CopyFileW(Join(data, MasterName(hz1)).c_str(), cur.c_str(), FALSE);

    // 3) scripts
    std::string ps = LoadResText(101);
    std::string gd = WideToUtf8(gameDir);
    std::string gdEsc; for (char c : gd) { if (c == '\'') gdEsc += "''"; else gdEsc += c; }
    ReplaceAll(ps, "{{WIDTH}}", std::to_string(w));
    ReplaceAll(ps, "{{HEIGHT}}", std::to_string(h));
    ReplaceAll(ps, "{{HZ}}", std::to_string(hz1));
    ReplaceAll(ps, "{{MASTER}}", WideToUtf8(MasterName(hz1)));
    ReplaceAll(ps, "{{GAMEDIR}}", gdEsc);
    WriteTextFile(Join(tools, L"Launch-FC27.ps1"), ps, true);

    for (int hz : hzs) {
        std::string b = LoadResText(102);
        ReplaceAll(b, "{{HZ}}", std::to_string(hz));
        ReplaceAll(b, "{{MASTER}}", WideToUtf8(MasterName(hz)));
        WriteTextFile(Join(tools, Fmt(L"Restaurar FC27 Master (%dHz).bat", hz)), b, false);
    }
    WriteTextFile(Join(tools, L"Desinstalar FC27 Limpo.bat"), LoadResText(103), false);

    // atalhos.txt: junta a lista antiga com os atalhos desta vez (sem repetir, mantendo a ordem)
    std::vector<std::string> names = ReadShortcutList(Join(tools, L"atalhos.txt"));
    for (int hz : hzs) {
        std::string n = WideToUtf8(ShortcutName(hz));
        bool dup = false;
        for (const std::string& e : names) if (_stricmp(e.c_str(), n.c_str()) == 0) { dup = true; break; }
        if (!dup) names.push_back(n);
    }
    std::string lst;
    for (const std::string& n : names) lst += n + "\n";
    WriteTextFile(Join(tools, L"atalhos.txt"), lst, false);

    // 4) atalhos
    wchar_t sysdir[MAX_PATH]; GetSystemDirectoryW(sysdir, MAX_PATH);
    std::wstring pwsh = Join(sysdir, L"WindowsPowerShell\\v1.0\\powershell.exe");
    std::wstring icon = FileExists(Join(gameDir, L"FC27.exe")) ? Join(gameDir, L"FC27.exe") : L"";
    bool allOk = true;
    for (int hz : hzs) {
        std::wstring args = Fmt(L"-NoProfile -ExecutionPolicy Bypass -File \"%s\" -Width %d -Height %d -TargetHz %d -MasterName \"%s\" -GameDir \"%s\"",
                                Join(tools, L"Launch-FC27.ps1").c_str(), w, h, hz, MasterName(hz).c_str(), gameDir.c_str());
        bool ok = CreateShortcut(Join(desk, ShortcutName(hz)), pwsh, args, tools, icon, Fmt(L"EA SPORTS FC 27 limpo em %d Hz", hz));
        allOk = allOk && ok;
        log += Fmt(L"\u2022 Atalho \"%s\" %s\n", ShortcutName(hz).c_str(), ok ? L"criado na \u00C1rea de Trabalho." : L"N\u00C3O foi criado!");
    }
    log += Fmt(L"\u2022 Pasta com os programas: %s\n", tools.c_str());

    std::wstring msg = L"Pronto! Instala\u00E7\u00E3o conclu\u00EDda.\n\n" + log +
        L"\nComo jogar: d\u00EA dois cliques no atalho \"" + ShortcutName(hz1).substr(0, ShortcutName(hz1).size() - 4) +
        L"\" na \u00C1rea de Trabalho.\nEle coloca o monitor na frequ\u00EAncia certa, aplica a configura\u00E7\u00E3o limpa, abre o jogo e, quando voc\u00EA fecha o jogo, deixa tudo limpo de novo.";
    Status(allOk ? L"Instalado com sucesso." : L"Instalado, mas algum atalho falhou.");
    MessageBoxW(g_hWnd, msg.c_str(), L"EA FC 27 Limpo", allOk ? MB_ICONINFORMATION : MB_ICONWARNING);
}

// ------------------------------------------------------------ desinstalar
static void DoUninstall() {
    if (MessageBoxW(g_hWnd,
        L"Desinstalar o EA FC 27 Limpo?\n\nIsto vai:\n\u2022 devolver o fcsetup.ini original (se houver backup);\n\u2022 apagar os atalhos \"FC 27 (...Hz Limpo)\" da \u00C1rea de Trabalho;\n\u2022 apagar os arquivos mestres e a pasta \"FC27 Limpo\".\n\nFeche o jogo antes de continuar.",
        L"EA FC 27 Limpo", MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    std::wstring data = FcDataDir();
    std::wstring tools = ToolsDir();
    std::wstring desk = DesktopDir();
    std::wstring cur = Join(data, L"fcsetup.ini");
    std::wstring bak = Join(data, L"fcsetup.backup_original.ini");
    std::wstring log;

    ClearReadOnly(cur);
    if (FileExists(bak)) {
        if (CopyFileW(bak.c_str(), cur.c_str(), FALSE)) log += L"\u2022 fcsetup.ini original restaurado.\n";
        else log += L"\u2022 Aviso: n\u00E3o consegui restaurar o fcsetup.ini original.\n";
    } else log += L"\u2022 N\u00E3o havia backup do original; o fcsetup.ini atual foi mantido.\n";

    DeleteGlob(desk, L"FC 27 (*Hz Limpo).lnk");
    log += L"\u2022 Atalhos removidos.\n";
    DeleteGlob(data, L"fcsetup.master_*hz.ini");
    log += L"\u2022 Arquivos mestres removidos.\n";

    if (DirExists(tools)) {
        DeleteGlob(tools, L"*");
        if (RemoveDirectoryW(tools.c_str())) log += L"\u2022 Pasta \"FC27 Limpo\" removida.\n";
        else log += Fmt(L"\u2022 A pasta \"%s\" n\u00E3o p\u00F4de ser apagada (feche arquivos abertos dela e apague manualmente).\n", tools.c_str());
    }
    Status(L"Desinstalado.");
    MessageBoxW(g_hWnd, (L"Desinstala\u00E7\u00E3o conclu\u00EDda.\n\n" + log).c_str(), L"EA FC 27 Limpo", MB_ICONINFORMATION);
}

// ------------------------------------------------------------ procurar pasta
static void BrowseGameDir() {
    IFileOpenDialog* dlg = NULL;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, (void**)&dlg))) return;
    DWORD opt = 0; dlg->GetOptions(&opt);
    dlg->SetOptions(opt | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->SetTitle(L"Escolha a pasta onde est\u00E1 o FC27.exe");
    if (SUCCEEDED(dlg->Show(g_hWnd))) {
        IShellItem* item = NULL;
        if (SUCCEEDED(dlg->GetResult(&item))) {
            PWSTR p = NULL;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) {
                std::wstring d = p; CoTaskMemFree(p);
                if (!FolderHasGame(d) && FolderHasGame(Join(d, L"EA SPORTS FC 27"))) d = Join(d, L"EA SPORTS FC 27");
                SetText(IDC_GAMEEDIT, d);
                if (!FolderHasGame(d))
                    MessageBoxW(g_hWnd, L"N\u00E3o encontrei o FC27.exe nessa pasta.\nConfira se escolheu a pasta certa.", L"EA FC 27 Limpo", MB_ICONWARNING);
            }
            item->Release();
        }
    }
    dlg->Release();
}

// ------------------------------------------------------------ janela
static void CreateFonts() {
    int base = -MulDiv(9, (int)g_dpi, 72);
    g_font = CreateFontW(base, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_fontBold = CreateFontW(base, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_fontTitle = CreateFontW(-MulDiv(15, (int)g_dpi, 72), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
}

enum { IDC_TITLE = 1100, IDC_SUB, IDC_G1, IDC_G2, IDC_G3, IDC_LBL_GAME, IDC_LBL_RES, IDC_LBL_HZ1, IDC_LBL_HZ2, IDC_TIP };

static void BuildUI() {
    HWND t = Make(L"STATIC", L"EA FC 27 Limpo", SS_LEFT, 20, 12, 600, 28, IDC_TITLE);
    SendMessageW(t, WM_SETFONT, (WPARAM)g_fontTitle, TRUE);
    Make(L"STATIC", L"Deixa o EA SPORTS FC 27 com a configura\u00E7\u00E3o limpa e a frequ\u00EAncia certa do seu monitor. \u00C9 s\u00F3 escolher e clicar em Instalar.", SS_LEFT, 20, 44, 620, 36, IDC_SUB);

    Make(L"BUTTON", L"1. Onde est\u00E1 o jogo", BS_GROUPBOX, 14, 84, 632, 118, IDC_G1);
    Make(L"STATIC", L"", SS_LEFT | SS_PATHELLIPSIS, 28, 106, 604, 18, IDC_LBL_DATA);
    Make(L"STATIC", L"Pasta onde o FC27.exe est\u00E1 instalado:", SS_LEFT, 28, 130, 400, 18, IDC_LBL_GAME);
    Make(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, 28, 152, 440, 24, IDC_GAMEEDIT, WS_EX_CLIENTEDGE);
    Make(L"BUTTON", L"Procurar...", BS_PUSHBUTTON | WS_TABSTOP, 476, 151, 80, 26, IDC_BROWSE);
    Make(L"BUTTON", L"Detectar", BS_PUSHBUTTON | WS_TABSTOP, 560, 151, 72, 26, IDC_DETECT);

    Make(L"BUTTON", L"2. Tela e frequ\u00EAncia", BS_GROUPBOX, 14, 210, 632, 208, IDC_G2);
    Make(L"STATIC", L"", SS_LEFT, 28, 232, 604, 18, IDC_LBL_MON);
    Make(L"STATIC", L"Resolu\u00E7\u00E3o:", SS_LEFT, 28, 264, 180, 18, IDC_LBL_RES);
    Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 210, 260, 300, 260, IDC_RES);
    Make(L"STATIC", L"Frequ\u00EAncia principal (Hz):", SS_LEFT, 28, 298, 180, 18, IDC_LBL_HZ1);
    Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 210, 294, 300, 320, IDC_HZ1);
    Make(L"BUTTON", L"Criar tamb\u00E9m uma 2\u00AA op\u00E7\u00E3o de frequ\u00EAncia alternativa", BS_AUTOCHECKBOX | WS_TABSTOP, 28, 330, 440, 20, IDC_CHK2);
    Make(L"STATIC", L"Frequ\u00EAncia alternativa (Hz):", SS_LEFT, 28, 360, 180, 18, IDC_LBL_HZ2);
    Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 210, 356, 300, 320, IDC_HZ2);
    Make(L"STATIC", L"", SS_LEFT, 28, 384, 604, 32, IDC_WARN);

    Make(L"BUTTON", L"3. Instalar", BS_GROUPBOX, 14, 424, 632, 136, IDC_G3);
    Make(L"STATIC", L"Instalar cria os atalhos \"FC 27 (...Hz Limpo)\" na \u00C1rea de Trabalho e guarda uma c\u00F3pia do seu fcsetup.ini original. Rodar o instalador de novo adiciona novas frequ\u00EAncias sem apagar os atalhos que j\u00E1 existem. S\u00F3 o bot\u00E3o Desinstalar remove tudo.", SS_LEFT, 28, 444, 604, 54, IDC_TIP);
    HWND bi = Make(L"BUTTON", L"Instalar", BS_DEFPUSHBUTTON | WS_TABSTOP, 28, 502, 200, 44, IDC_INSTALL);
    SendMessageW(bi, WM_SETFONT, (WPARAM)g_fontBold, TRUE);
    Make(L"BUTTON", L"Desinstalar / Restaurar Original", BS_PUSHBUTTON | WS_TABSTOP, 244, 502, 260, 44, IDC_UNINSTALL);
    Make(L"STATIC", L"", SS_LEFT, 20, 568, 620, 20, IDC_STATUS);
}

static void InitData() {
    ReadMonitor();
    EnsureDir(FcDataDir());
    ShowDetected();
    std::wstring g = DetectGameDir();
    SetText(IDC_GAMEEDIT, g);
    Status(g.empty() ? L"N\u00E3o achei a pasta do jogo sozinho. Clique em \"Procurar...\" e escolha a pasta do FC27.exe." : L"Pasta do jogo encontrada automaticamente.");
    FillResCombo();
    FillHzCombo(IDC_HZ1, g_hzList1, 0);
    FillHzCombo(IDC_HZ2, g_hzList2, 0);
    // 2a opcao: sugere uma frequencia diferente (a suportada mais proxima abaixo da principal)
    int hz1 = SelectedHz(IDC_HZ1, g_hzList1);
    int pick = -1;
    for (size_t i = 0; i < g_hzList2.size(); ++i) if (g_hzList2[i] < hz1) pick = (int)i;
    if (pick >= 0) SendMessageW(Ctrl(IDC_HZ2), CB_SETCURSEL, pick, 0);
    UpdateAltEnabled();
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE:
        g_hWnd = h;
        {
            HDC dc = GetDC(h); g_dpi = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(h, dc);
        }
        CreateFonts();
        BuildUI();
        InitData();
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w);
        if (id == IDC_BROWSE) BrowseGameDir();
        else if (id == IDC_DETECT) {
            std::wstring g = DetectGameDir();
            if (!g.empty()) { SetText(IDC_GAMEEDIT, g); Status(L"Pasta do jogo encontrada automaticamente."); }
            else Status(L"N\u00E3o achei a pasta do jogo. Clique em \"Procurar...\".");
        }
        else if (id == IDC_RES && code == CBN_SELCHANGE) {
            int k1 = SelectedHz(IDC_HZ1, g_hzList1), k2 = SelectedHz(IDC_HZ2, g_hzList2);
            FillHzCombo(IDC_HZ1, g_hzList1, k1);
            FillHzCombo(IDC_HZ2, g_hzList2, k2);
            UpdateWarning();
        }
        else if ((id == IDC_HZ1 || id == IDC_HZ2) && code == CBN_SELCHANGE) UpdateWarning();
        else if (id == IDC_CHK2) UpdateAltEnabled();
        else if (id == IDC_INSTALL) DoInstall();
        else if (id == IDC_UNINSTALL) DoUninstall();
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)w; HWND c = (HWND)l;
        SetBkMode(dc, TRANSPARENT);
        if (GetDlgCtrlID(c) == IDC_WARN) SetTextColor(dc, RGB(180, 90, 0));
        else if (GetDlgCtrlID(c) == IDC_STATUS) SetTextColor(dc, RGB(0, 100, 0));
        else SetTextColor(dc, GetSysColor(COLOR_WINDOWTEXT));
        return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR, int show) {
    g_hInst = hi;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX ic{sizeof(ic), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES};
    InitCommonControlsEx(&ic);

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"EAFC27LimpoInstallerWnd";
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassW(&wc);

    HDC dc = GetDC(NULL); UINT dpi = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(NULL, dc);
    g_dpi = dpi;
    RECT r{0, 0, MulDiv(660, (int)dpi, 96), MulDiv(596, (int)dpi, 96)};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRectEx(&r, style, FALSE, 0);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    HWND h = CreateWindowExW(0, wc.lpszClassName, L"EA FC 27 Limpo - Instalador", style,
                             (sw - (r.right - r.left)) / 2, (sh - (r.bottom - r.top)) / 2,
                             r.right - r.left, r.bottom - r.top, NULL, NULL, hi, NULL);
    ShowWindow(h, show);
    UpdateWindow(h);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(h, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    CoUninitialize();
    return 0;
}
