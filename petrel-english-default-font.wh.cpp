// ==WindhawkMod==
// @id              petrel-english-default-font
// @name            Petrel 英文默认字体修复
// @description     仅针对 Petrel 进程，将中文 Windows 的默认 GUI 字体（宋体 9pt）替换为英文系统默认字体（Microsoft Sans Serif 8pt），解决 Panel 面板缺字与截断问题
// @version         1.2.0
// @author          mengwangjingan
// @github          https://github.com/mengwangjingan
// @include         Petrel.exe
// @compilerOptions -lgdi32
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Petrel 英文默认字体修复

解决在简体中文 Windows 环境下运行 Schlumberger Petrel 时，因系统底层默认 GUI 字体（`DEFAULT_GUI_FONT`）为**宋体（SimSun，9pt，英文字符等宽且偏宽）**导致的 Panel 面板文字截断、显示不全（缺字）问题。

## 特性
- **仅单进程生效**：只注入 `Petrel.exe`，完全不影响 Windows 系统界面和其他任何软件。
- **保留纯中文 Windows 环境**：无需安装英文语言包，也无需更改“非 Unicode 程序的语言”，可正常打开包含中文路径的工区。
- **自动适配高分屏 DPI**：按系统原始 `DEFAULT_GUI_FONT` 高度动态换算字号，兼容 100% / 125% / 150% / 200% 缩放。
- **极简极低开销**：仅 Hook `GetStockObject` 与 `DeleteObject` 两个 GDI 接口，正常运行期间热路径零锁。

## 使用说明
1. 在 Windhawk 中启用本模组后，**完全关闭并重新启动 Petrel** 即可生效（.NET 会在程序启动时缓存默认字体）。
2. 如需修改字体或字号，请在模组的 **设置（Settings）** 页面调整后保存，并重启 Petrel。
3. 如果你的 Petrel 主进程名称不是 `Petrel.exe`，请在源码头部修改 `@include` 后重新编译。
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- fontName: Microsoft Sans Serif
  $name: 字体名称
  $description: "必须填写 TrueType 字体（推荐 Microsoft Sans Serif、Tahoma 或 Segoe UI）。切勿填写旧版点阵字体 MS Sans Serif，否则 .NET GDI+ 会报错。"
- fontSizePt: 8
  $name: 字号（pt）
  $description: "英文版 Windows 默认值为 8（96 DPI 下为 -11px / .NET 中为 8.25pt，192 DPI 下为 -21px）。填 0 表示保留系统原始高度。"
*/
// ==/WindhawkModSettings==

#include <windows.h>
#include <atomic>
#include <cwchar>
#include <mutex>
#include <string>
#include <vector>

using GetStockObject_t = HGDIOBJ(WINAPI*)(int);
using DeleteObject_t = BOOL(WINAPI*)(HGDIOBJ);

static GetStockObject_t pOrig_GetStockObject_Gdi32 = nullptr;
static GetStockObject_t pOrig_GetStockObject_Full = nullptr;
static DeleteObject_t pOrig_DeleteObject = nullptr;

static std::mutex g_mutex;
static std::wstring g_fontName = L"Microsoft Sans Serif";
static int g_fontSizePt = 8;
static std::vector<HFONT> g_retiredFonts;

static std::atomic<HFONT> g_customFont{nullptr};
static std::atomic<int> g_cachedOrigHeight{0};
static std::atomic<bool> g_hasRetiredFonts{false};

static void LoadSettings() {
    std::wstring name = L"Microsoft Sans Serif";
    if (PCWSTR raw = Wh_GetStringSetting(L"fontName")) {
        if (raw[0]) {
            name = raw;
        }
        Wh_FreeStringSetting(raw);
    }
    int sizePt = Wh_GetIntSetting(L"fontSizePt");

    std::lock_guard<std::mutex> lock(g_mutex);
    g_fontName = std::move(name);
    g_fontSizePt = sizePt;
}

static void RebuildFont(int origHeightHint = 0) {
    std::wstring fontName;
    int fontSizePt;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        fontName = g_fontName;
        fontSizePt = g_fontSizePt;
    }

    LOGFONTW lf = {};
    HFONT origFont = (HFONT)(pOrig_GetStockObject_Gdi32
                                 ? pOrig_GetStockObject_Gdi32(DEFAULT_GUI_FONT)
                                 : GetStockObject(DEFAULT_GUI_FONT));
    if (origFont) {
        GetObjectW(origFont, sizeof(lf), &lf);
    }

    int origH = origHeightHint ? origHeightHint : (lf.lfHeight ? lf.lfHeight : -12);
    lf.lfHeight = (fontSizePt > 0) ? MulDiv(origH, fontSizePt, 9) : origH;
    lf.lfWidth = 0;
    lf.lfWeight = FW_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfOutPrecision = OUT_DEFAULT_PRECIS;
    lf.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    lf.lfQuality = DEFAULT_QUALITY;
    lf.lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
    wcsncpy(lf.lfFaceName, fontName.c_str(), LF_FACESIZE - 1);
    lf.lfFaceName[LF_FACESIZE - 1] = L'\0';

    if (HFONT newFont = CreateFontIndirectW(&lf)) {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (HFONT oldFont = g_customFont.exchange(newFont, std::memory_order_acq_rel)) {
            g_retiredFonts.push_back(oldFont);
            g_hasRetiredFonts.store(true, std::memory_order_release);
        }
        g_cachedOrigHeight.store(origH, std::memory_order_release);
        Wh_Log(L"DEFAULT_GUI_FONT -> %s, %dpt (origH=%d, newH=%d)",
               lf.lfFaceName, fontSizePt, origH, lf.lfHeight);
    }
}

static HGDIOBJ HandleGetStockObject(int i, GetStockObject_t origFn) {
    static thread_local bool t_inHook = false;
    if (i != DEFAULT_GUI_FONT || t_inHook) {
        return origFn(i);
    }

    t_inHook = true;
    LOGFONTW origLf = {};
    if (HFONT origFont = (HFONT)origFn(DEFAULT_GUI_FONT);
        origFont && GetObjectW(origFont, sizeof(origLf), &origLf) > 0 &&
        origLf.lfHeight != 0 &&
        origLf.lfHeight != g_cachedOrigHeight.load(std::memory_order_acquire)) {
        RebuildFont(origLf.lfHeight);
    }
    t_inHook = false;

    HFONT h = g_customFont.load(std::memory_order_acquire);
    return h ? h : origFn(i);
}

static HGDIOBJ WINAPI Hook_GetStockObject_Gdi32(int i) {
    return HandleGetStockObject(i, pOrig_GetStockObject_Gdi32);
}

static HGDIOBJ WINAPI Hook_GetStockObject_Full(int i) {
    return HandleGetStockObject(i, pOrig_GetStockObject_Full);
}

static BOOL WINAPI Hook_DeleteObject(HGDIOBJ ho) {
    if (ho) {
        if (ho == g_customFont.load(std::memory_order_acquire)) {
            return TRUE;
        }
        if (g_hasRetiredFonts.load(std::memory_order_acquire)) {
            std::lock_guard<std::mutex> lock(g_mutex);
            for (HFONT old : g_retiredFonts) {
                if (ho == old) {
                    return TRUE;
                }
            }
        }
    }
    return pOrig_DeleteObject(ho);
}

BOOL Wh_ModInit() {
    LoadSettings();
    RebuildFont();

    HMODULE hGdi32 = LoadLibraryW(L"gdi32.dll");
    HMODULE hFull = GetModuleHandleW(L"gdi32full.dll");

    void* pGdi32 = hGdi32 ? (void*)GetProcAddress(hGdi32, "GetStockObject") : nullptr;
    void* pFull = hFull ? (void*)GetProcAddress(hFull, "GetStockObject") : nullptr;
    if (pGdi32) {
        Wh_SetFunctionHook(pGdi32, (void*)Hook_GetStockObject_Gdi32, (void**)&pOrig_GetStockObject_Gdi32);
    }
    if (pFull && pFull != pGdi32) {
        Wh_SetFunctionHook(pFull, (void*)Hook_GetStockObject_Full, (void**)&pOrig_GetStockObject_Full);
    }
    if (void* pDel = hGdi32 ? (void*)GetProcAddress(hGdi32, "DeleteObject") : nullptr) {
        Wh_SetFunctionHook(pDel, (void*)Hook_DeleteObject, (void**)&pOrig_DeleteObject);
    }
    return TRUE;
}

void Wh_ModSettingsChanged() {
    LoadSettings();
    g_cachedOrigHeight.store(0, std::memory_order_release);
    RebuildFont();
}

void Wh_ModUninit() {
    DeleteObject_t delFn = pOrig_DeleteObject ? pOrig_DeleteObject : DeleteObject;
    if (HFONT cur = g_customFont.exchange(nullptr, std::memory_order_acq_rel)) {
        delFn(cur);
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    for (HFONT old : g_retiredFonts) {
        delFn(old);
    }
    g_retiredFonts.clear();
    g_hasRetiredFonts.store(false, std::memory_order_release);
}
