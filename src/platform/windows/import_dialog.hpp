#pragma once
#ifdef _WIN32
#include "assets/content.hpp"
#include <windows.h>
#include "renderer/display.hpp"
#include "launcher.h"
#include <commdlg.h>
#include <fstream>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(                                                                                             \
    linker,                                                                                                  \
    "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace content {
namespace setup {
struct Mode {
    const char* id;
    const wchar_t* label;
};
// Keep the combo box in Display::Mode order.
inline constexpr Mode modes[] = {{"auto", L"Adaptive"},
                                 {"original", L"Original (640 x 480)"},
                                 {"1:1", L"Square (1:1)"},
                                 {"4:3", L"Classic (4:3)"},
                                 {"16:9", L"Widescreen (16:9)"}};
struct Launch {
    fs::path base, zip;
    int width = 960, height = 720, mode = 0;
    bool installed = false;
    void read() {
        std::ifstream file(base / "HopmonDisplay.cfg");
        std::string size, id;
        if (!(file >> size >> id))
            return;
        for (int i = 0; i < int(std::size(modes)); ++i)
            if (id == modes[i].id) {
                int w, h;
                try {
                    Display::parseSize(size, w, h);
                } catch (const std::runtime_error&) {
                    return;
                }
                width = w;
                height = h;
                mode = i;
                return;
            }
    }
    bool save() const {
        std::ofstream file(base / "HopmonDisplay.cfg");
        file << width << "x" << height << "\n" << modes[mode].id << "\n";
        file.close();
        return bool(file);
    }
    void show(HWND dlg) const {
        const bool selected = !zip.empty();
        SetDlgItemTextW(dlg, IDC_PATH,
                        selected    ? zip.c_str()
                        : installed ? L"HopmonData  -  Verified"
                                    : L"No game files selected");
        SetDlgItemTextW(dlg, IDC_HINT,
                        selected    ? L"Play will verify the ZIP and import game files beside this program."
                        : installed ? L"Ready to play offline. Browse to re-import the original ZIP."
                                    : L"Choose Hopmon_v2.0_Win_Preinstalled_EN.zip. Keep it compressed.");
        EnableWindow(GetDlgItem(dlg, IDOK), selected || installed);
    }
    void browse(HWND dlg) {
        std::wstring path(32768, L'\0');
        OPENFILENAMEW pick{sizeof(pick)};
        pick.hwndOwner = dlg;
        pick.lpstrFilter = L"Hopmon 2.0 (*.zip)\0*.zip\0All files\0*.*\0";
        pick.lpstrTitle = L"Select the original Hopmon ZIP";
        pick.lpstrFile = path.data();
        pick.nMaxFile = DWORD(path.size());
        pick.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
        if (GetOpenFileNameW(&pick)) {
            zip = path.c_str();
            show(dlg);
            SetFocus(GetDlgItem(dlg, IDOK));
        } else if (CommDlgExtendedError()) {
            MessageBoxW(dlg, L"Could not open the file picker.", L"Hopmon", MB_ICONERROR);
        }
    }
};
inline INT_PTR CALLBACK dialog(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG)
        SetWindowLongPtrW(dlg, DWLP_USER, lp);
    auto* app = reinterpret_cast<Launch*>(GetWindowLongPtrW(dlg, DWLP_USER));
    if (!app)
        return FALSE;
    auto& a = *app;
    try {
        if (msg == WM_INITDIALOG) {
            auto ico = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_HOPMON));
            SendMessageW(dlg, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(ico));
            for (auto size : {L"640x480", L"720x720", L"960x720", L"1024x768", L"1280x720", L"1280x960",
                              L"1600x900", L"1920x1080", L"2560x1440", L"3840x2160"})
                SendDlgItemMessageW(dlg, IDC_RESOLUTION, CB_ADDSTRING, 0, LPARAM(size));
            SendDlgItemMessageW(dlg, IDC_RESOLUTION, CB_LIMITTEXT, 20, 0);
            SetDlgItemTextW(dlg, IDC_RESOLUTION,
                            (std::to_wstring(a.width) + L"x" + std::to_wstring(a.height)).c_str());
            for (auto& mode : modes)
                SendDlgItemMessageW(dlg, IDC_MODE, CB_ADDSTRING, 0, LPARAM(mode.label));
            SendDlgItemMessageW(dlg, IDC_MODE, CB_SETCURSEL, a.mode, 0);
            a.show(dlg);
            SetFocus(GetDlgItem(dlg, a.installed || !a.zip.empty() ? IDOK : IDC_BROWSE));
            return FALSE;
        }
        if (msg == WM_CLOSE) {
            EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        if (msg != WM_COMMAND)
            return FALSE;
        switch (LOWORD(wp)) {
        case IDCANCEL:
            EndDialog(dlg, IDCANCEL);
            return TRUE;
        case IDC_BROWSE:
            a.browse(dlg);
            return TRUE;
        case IDOK: {
            if (a.zip.empty() && !a.installed) {
                a.browse(dlg);
                return TRUE;
            }
            wchar_t text[32]{};
            GetDlgItemTextW(dlg, IDC_RESOLUTION, text, 32);
            std::string size;
            for (wchar_t c : text) {
                if (!c)
                    break;
                if (c != L' ')
                    size += c == 0xd7 ? 'x' : c < 128 ? char(c) : '?';
            }
            try {
                Display::parseSize(size, a.width, a.height);
            } catch (const std::runtime_error&) {
                MessageBoxW(dlg, L"Enter a resolution like 1280x720. Each side must be between 1 and 16384.",
                            L"Hopmon", MB_ICONWARNING);
                SetFocus(GetDlgItem(dlg, IDC_RESOLUTION));
                return TRUE;
            }
            a.mode = int(SendDlgItemMessageW(dlg, IDC_MODE, CB_GETCURSEL, 0, 0));
            if (a.mode < 0 || a.mode >= int(std::size(modes)))
                return TRUE;
            if (!a.zip.empty()) {
                try {
                    content::open(a.base, a.zip.u8string());
                } catch (const std::exception&) {
                    MessageBoxW(dlg,
                                L"Could not import game files. Use the unmodified Hopmon 2.0 English ZIP "
                                L"and a writable game folder.",
                                L"Hopmon", MB_ICONWARNING);
                    a.zip.clear();
                    a.show(dlg);
                    SetFocus(GetDlgItem(dlg, IDC_BROWSE));
                    return TRUE;
                }
            }
            EndDialog(dlg, IDOK);
            return TRUE;
        }
        }
    } catch (const std::exception&) {
        MessageBoxW(dlg, L"Could not load the selected settings.", L"Hopmon", MB_ICONERROR);
        EndDialog(dlg, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}
} // namespace setup

inline bool prepare(std::string source, bool choose, bool silent, bool showSetup, bool explicitMode,
                    int& width, int& height) {
    const fs::path base = platformRoot();
    bool installed = false;
    if (silent && choose)
        throw std::runtime_error("--choose requires interactive mode.");
    if (choose)
        source.clear();
    if (!choose && source.empty()) {
        try {
            content::open(base, {});
            installed = true;
        } catch (const std::exception&) {
            if (fs::exists(base / zipName))
                source = (base / zipName).u8string();
            else if (silent)
                throw std::runtime_error("Missing or damaged HopmonData. Provide --data <original.zip>.");
        }
    }
    if (!showSetup && !choose) {
        if (installed)
            return true;
        if (!source.empty()) {
            try {
                content::open(base, source);
                return true;
            } catch (const std::exception& e) {
                if (silent)
                    throw;
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Hopmon", e.what(), nullptr);
                source.clear();
            }
        }
    }
    setup::Launch a{base, fs::u8path(source)};
    a.installed = installed;
    a.read();
    if (width) {
        a.width = width;
        a.height = height;
    }
    if (explicitMode)
        a.mode = int(display.mode);
    const INT_PTR result = DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_SETUP), nullptr,
                                           setup::dialog, reinterpret_cast<LPARAM>(&a));
    if (result == -1)
        throw std::runtime_error("Cannot open the Hopmon setup window.");
    if (result != IDOK)
        return false;
    width = a.width;
    height = a.height;
    display.setMode(setup::modes[a.mode].id);
    if (!a.save())
        MessageBoxW(nullptr, L"Cannot save display settings. You can play with these settings now.",
                    L"Hopmon", MB_ICONWARNING);
    return true;
}
} // namespace content
#endif
