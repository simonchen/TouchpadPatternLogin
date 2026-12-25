#include "CalendarWidget.h"
#include <string>
#include <map>
#include <vector>
#include <cstdio>
#include <cwchar>
#include <algorithm>
#include <commctrl.h>
#include <windowsx.h>

#pragma comment(lib, "comctl32.lib")

namespace
{
    // In-process fallback clipboard buffer: ensures Cut/Copy/Paste works reliably
    // even when Windows Secure Desktop (LogonUI) restricts system clipboard access.
    std::wstring g_internalClipboard;

    // Context menu command IDs for the native multiline TODO editor
    enum EditMenuCmd : UINT_PTR
    {
        IDM_EDIT_UNDO      = 1,
        IDM_EDIT_CUT       = 2,
        IDM_EDIT_COPY      = 3,
        IDM_EDIT_PASTE     = 4,
        IDM_EDIT_DELETE    = 5,
        IDM_EDIT_SELECTALL = 6
    };

    // Copies selected text from the EDIT control into the internal buffer (and system clipboard if allowed).
    // Deletes the selection afterward when isCut is true.
    void DoEditCutOrCopy(HWND hEdit, bool isCut)
    {
        DWORD start = 0, end = 0;
        SendMessageW(hEdit, EM_GETSEL, reinterpret_cast<WPARAM>(&start), reinterpret_cast<LPARAM>(&end));
        if (end <= start)
            return;

        int totalLen = GetWindowTextLengthW(hEdit);
        std::wstring text(static_cast<size_t>(totalLen) + 1, L'\0');
        GetWindowTextW(hEdit, &text[0], totalLen + 1);
        g_internalClipboard = text.substr(start, end - start);

        // Best-effort sync to the OS clipboard when permitted by the current desktop
        if (OpenClipboard(hEdit))
        {
            EmptyClipboard();
            size_t bytes = (g_internalClipboard.size() + 1) * sizeof(wchar_t);
            HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (hMem)
            {
                void *p = GlobalLock(hMem);
                if (p)
                {
                    memcpy(p, g_internalClipboard.c_str(), bytes);
                    GlobalUnlock(hMem);
                }
                SetClipboardData(CF_UNICODETEXT, hMem);
            }
            CloseClipboard();
        }

        if (isCut)
            SendMessageW(hEdit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(L""));
    }

    // Pastes text into the EDIT control from the OS clipboard (if accessible) or the internal fallback buffer.
    void DoEditPaste(HWND hEdit)
    {
        std::wstring pasteText = g_internalClipboard;

        // Prefer OS clipboard text if available and readable on the current desktop
        if (OpenClipboard(hEdit))
        {
            HANDLE hData = GetClipboardData(CF_UNICODETEXT);
            if (hData)
            {
                const wchar_t *psz = static_cast<const wchar_t *>(GlobalLock(hData));
                if (psz && psz[0] != L'\0')
                    pasteText = psz;
                if (psz)
                    GlobalUnlock(hData);
            }
            CloseClipboard();
        }

        if (!pasteText.empty())
            SendMessageW(hEdit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(pasteText.c_str()));
    }

    enum class CalendarViewMode
    {
        MonthGrid = 0,
        EventEditor = 1
    };

    struct CalendarState
    {
        void *hostCtx = nullptr;
        const PatternHostAPI *api = nullptr;

        int todayYear = 2026;
        int todayMonth = 1;
        int todayDay = 1;

        int viewYear = 2026;
        int viewMonth = 1;

        int editYear = 2026;
        int editMonth = 1;
        int editDay = 1;
        bool returnToMonthAfterEdit = false;

        int slotHoverPart = 0; // 0 = none, 1 = date, 2 = today's tasks
        RECT rcSlotDate{};
        RECT rcSlotTodo{};

        CalendarViewMode viewMode = CalendarViewMode::MonthGrid;
        RECT rcLastCanvas{};
        RECT rcCloseBtn{};
        RECT rcPrevMonthBtn{};
        RECT rcNextMonthBtn{};
        RECT rcDayCells[42]{};
        int dayCellNumbers[42]{};

        std::wstring editorText;
        std::map<std::wstring, std::wstring> events;

        int hoverDayCell = -1;

        HWND hHostWnd = nullptr;
        HWND hEditCtrl = nullptr;
        HFONT hEditFont = nullptr;
        HBRUSH hEditBgBrush = nullptr;
    };

    CalendarState g_cal;

    void SaveCurrentEditorAndClose(bool closeEditor = true);
    void DestroyNativeEditor();

    std::wstring FormatDateKey(int y, int m, int d)
    {
        wchar_t buf[32]{};
        swprintf_s(buf, L"%04d-%02d-%02d", y, m, d);
        return buf;
    }

    void RefreshTodayDate()
    {
        SYSTEMTIME st{};
        GetLocalTime(&st);
        g_cal.todayYear = st.wYear;
        g_cal.todayMonth = st.wMonth;
        g_cal.todayDay = st.wDay;
    }

    bool IsPastDate(int y, int m, int d)
    {
        if (y != g_cal.todayYear)
            return y < g_cal.todayYear;
        if (m != g_cal.todayMonth)
            return m < g_cal.todayMonth;
        return d < g_cal.todayDay;
    }

    int GetDaysInMonth(int y, int m)
    {
        static const int kDays[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (m == 2)
        {
            bool leap = ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0));
            return leap ? 29 : 28;
        }
        return (m >= 1 && m <= 12) ? kDays[m] : 30;
    }

    int GetFirstWeekdayOfMonth(int y, int m)
    {
        SYSTEMTIME st{};
        st.wYear = static_cast<WORD>(y);
        st.wMonth = static_cast<WORD>(m);
        st.wDay = 1;
        FILETIME ft{};
        SystemTimeToFileTime(&st, &ft);
        FileTimeToSystemTime(&ft, &st);
        return st.wDayOfWeek;
    }

    std::wstring GetStorageFilePath()
    {
        if (!g_cal.api || !g_cal.api->dataDir)
            return L"calendar_events.dat";
        return std::wstring(g_cal.api->dataDir) + L"\\calendar_events.dat";
    }

    std::wstring EscapeText(const std::wstring &src)
    {
        std::wstring out;
        out.reserve(src.size());
        for (wchar_t ch : src)
        {
            if (ch == L'\\')
                out += L"\\\\";
            else if (ch == L'\n')
                out += L"\\n";
            else if (ch == L'\r')
                continue;
            else
                out += ch;
        }
        return out;
    }

    std::wstring UnescapeText(const std::wstring &src)
    {
        std::wstring out;
        out.reserve(src.size());
        for (size_t i = 0; i < src.size(); ++i)
        {
            if (src[i] == L'\\' && i + 1 < src.size())
            {
                if (src[i + 1] == L'n')
                {
                    out += L'\n';
                    ++i;
                    continue;
                }
                if (src[i + 1] == L'\\')
                {
                    out += L'\\';
                    ++i;
                    continue;
                }
            }
            out += src[i];
        }
        return out;
    }

    std::wstring NormalizeToCRLF(const std::wstring &s)
    {
        std::wstring out;
        out.reserve(s.size() + 16);
        for (size_t i = 0; i < s.size(); ++i)
        {
            if (s[i] == L'\r')
                continue;
            if (s[i] == L'\n')
                out += L"\r\n";
            else
                out += s[i];
        }
        return out;
    }

    std::wstring NormalizeToLF(const std::wstring &s)
    {
        std::wstring out;
        out.reserve(s.size());
        for (wchar_t ch : s)
        {
            if (ch != L'\r')
                out += ch;
        }
        return out;
    }
    void LoadEventsFromDisk()
    {
        g_cal.events.clear();
        FILE *fp = nullptr;
        if (_wfopen_s(&fp, GetStorageFilePath().c_str(), L"rb") != 0 || !fp)
            return;
        fseek(fp, 0, SEEK_END);
        long sz = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        if (sz <= 0 || sz > 1024 * 1024)
        {
            fclose(fp);
            return;
        }

        std::string utf8(static_cast<size_t>(sz), '\0');
        fread(&utf8[0], 1, static_cast<size_t>(sz), fp);
        fclose(fp);

        int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
        if (wlen <= 0)
            return;
        std::wstring content(static_cast<size_t>(wlen), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &content[0], wlen);

        size_t pos = 0;
        while (pos < content.size())
        {
            size_t eol = content.find(L'\n', pos);
            std::wstring line = (eol == std::wstring::npos) ? content.substr(pos) : content.substr(pos, eol - pos);
            if (!line.empty() && line.back() == L'\r')
                line.pop_back();
            size_t eq = line.find(L'=');
            if (eq != std::wstring::npos && eq >= 10)
            {
                std::wstring key = line.substr(0, eq);
                std::wstring val = UnescapeText(line.substr(eq + 1));
                if (!val.empty())
                    g_cal.events[key] = val;
            }
            if (eol == std::wstring::npos)
                break;
            pos = eol + 1;
        }
    }

    void SaveEventsToDisk()
    {
        std::wstring content;
        for (const auto &kv : g_cal.events)
        {
            if (kv.second.empty())
                continue;
            content += kv.first + L"=" + EscapeText(kv.second) + L"\r\n";
        }
        FILE *fp = nullptr;
        if (_wfopen_s(&fp, GetStorageFilePath().c_str(), L"wb") != 0 || !fp)
            return;
        if (!content.empty())
        {
            int len = WideCharToMultiByte(CP_UTF8, 0, content.data(), static_cast<int>(content.size()), nullptr, 0, nullptr, nullptr);
            if (len > 0)
            {
                std::string utf8(static_cast<size_t>(len), '\0');
                WideCharToMultiByte(CP_UTF8, 0, content.data(), static_cast<int>(content.size()), &utf8[0], len, nullptr, nullptr);
                fwrite(utf8.data(), 1, utf8.size(), fp);
            }
        }
        fclose(fp);
    }

    bool HasTodayEvents()
    {
        RefreshTodayDate();
        auto it = g_cal.events.find(FormatDateKey(g_cal.todayYear, g_cal.todayMonth, g_cal.todayDay));
        return (it != g_cal.events.end() && !it->second.empty());
    }

    HFONT CreateUiFont(int height, bool bold, bool underline)
    {
        return CreateFontW(
            height, 0, 0, 0,
            bold ? FW_SEMIBOLD : FW_NORMAL,
            FALSE, underline ? TRUE : FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
            L"Segoe UI");
    }

    LRESULT CALLBACK HostEditColorSubclassProc(
        HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uIdSubclass*/, DWORD_PTR /*dwRefData*/)
    {
        if (uMsg == WM_CTLCOLOREDIT && g_cal.hEditCtrl && reinterpret_cast<HWND>(lParam) == g_cal.hEditCtrl)
        {
            HDC hdcEdit = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdcEdit, RGB(238, 240, 246));
            SetBkColor(hdcEdit, RGB(34, 37, 45));
            return reinterpret_cast<LRESULT>(g_cal.hEditBgBrush);
        }
        return DefSubclassProc(hWnd, uMsg, wParam, lParam);
    }

    LRESULT CALLBACK EditKeySubclassProc(
        HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uIdSubclass*/, DWORD_PTR /*dwRefData*/)
    {
        if (uMsg == WM_KEYDOWN && wParam == VK_ESCAPE)
        {
            SaveCurrentEditorAndClose();
            return 0;
        }
        if (uMsg == WM_DESTROY)
        {
            SaveCurrentEditorAndClose(false);
            RemoveWindowSubclass(hWnd, EditKeySubclassProc, 1);
        }
        if (uMsg == WM_KEYDOWN)
        {
            if (wParam == VK_ESCAPE)
            {
                SaveCurrentEditorAndClose(true);
                return 0;
            }
            if (GetKeyState(VK_CONTROL) & 0x8000)
            {
                switch (wParam)
                {
                case 'A': SendMessageW(hWnd, EM_SETSEL, 0, -1); return 0;
                case 'C': DoEditCutOrCopy(hWnd, false); return 0;
                case 'X': DoEditCutOrCopy(hWnd, true); return 0;
                case 'V': DoEditPaste(hWnd); return 0;
                case 'Z': SendMessageW(hWnd, EM_UNDO, 0, 0); return 0;
                default: break;
                }
            }
        }
        if (uMsg == WM_CONTEXTMENU)
        {
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            if (pt.x == -1 && pt.y == -1)
            {
                RECT rc{};
                GetWindowRect(hWnd, &rc);
                pt.x = (rc.left + rc.right) / 2;
                pt.y = (rc.top + rc.bottom) / 2;
            }

            DWORD start = 0, end = 0;
            SendMessageW(hWnd, EM_GETSEL, reinterpret_cast<WPARAM>(&start), reinterpret_cast<LPARAM>(&end));
            bool hasSel = (end > start);
            bool canUndo = (SendMessageW(hWnd, EM_CANUNDO, 0, 0) != 0);
            int textLen = GetWindowTextLengthW(hWnd);
            bool hasPaste = !g_internalClipboard.empty() || IsClipboardFormatAvailable(CF_UNICODETEXT);

            bool isEn = (g_cal.api && g_cal.api->isEnglish);
            HMENU hMenu = CreatePopupMenu();
            AppendMenuW(hMenu, MF_STRING | (canUndo ? 0 : MF_GRAYED), IDM_EDIT_UNDO, isEn ? L"Undo\tCtrl+Z" : L"\x64A4\x9500\tCtrl+Z");
            AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(hMenu, MF_STRING | (hasSel ? 0 : MF_GRAYED), IDM_EDIT_CUT, isEn ? L"Cut\tCtrl+X" : L"\x526A\x5207\tCtrl+X");
            AppendMenuW(hMenu, MF_STRING | (hasSel ? 0 : MF_GRAYED), IDM_EDIT_COPY, isEn ? L"Copy\tCtrl+C" : L"\x590D\x5236\tCtrl+C");
            AppendMenuW(hMenu, MF_STRING | (hasPaste ? 0 : MF_GRAYED), IDM_EDIT_PASTE, isEn ? L"Paste\tCtrl+V" : L"\x7C98\x8D34\tCtrl+V");
            AppendMenuW(hMenu, MF_STRING | (hasSel ? 0 : MF_GRAYED), IDM_EDIT_DELETE, isEn ? L"Delete" : L"\x5220\x9664");
            AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(hMenu, MF_STRING | (textLen > 0 ? 0 : MF_GRAYED), IDM_EDIT_SELECTALL, isEn ? L"Select All\tCtrl+A" : L"\x5168\x9009\tCtrl+A");

            UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, nullptr);
            DestroyMenu(hMenu);

            switch (cmd)
            {
            case IDM_EDIT_UNDO:      SendMessageW(hWnd, EM_UNDO, 0, 0); break;
            case IDM_EDIT_CUT:       DoEditCutOrCopy(hWnd, true); break;
            case IDM_EDIT_COPY:      DoEditCutOrCopy(hWnd, false); break;
            case IDM_EDIT_PASTE:     DoEditPaste(hWnd); break;
            case IDM_EDIT_DELETE:    SendMessageW(hWnd, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(L"")); break;
            case IDM_EDIT_SELECTALL: SendMessageW(hWnd, EM_SETSEL, 0, -1); break;
            default: break;
            }
            return 0;
        }
        return DefSubclassProc(hWnd, uMsg, wParam, lParam);
    }

    void DestroyNativeEditor()
    {
        if (g_cal.hEditCtrl)
        {
            RemoveWindowSubclass(g_cal.hEditCtrl, EditKeySubclassProc, 1);
            DestroyWindow(g_cal.hEditCtrl);
            g_cal.hEditCtrl = nullptr;
            // Restore global hotkeys
            if (g_cal.api && g_cal.api->ResumeHostHotkeys)
                g_cal.api->ResumeHostHotkeys(g_cal.hostCtx);
        }
        if (g_cal.hHostWnd)
        {
            RemoveWindowSubclass(g_cal.hHostWnd, HostEditColorSubclassProc, 1);
            g_cal.hHostWnd = nullptr;
        }
        if (g_cal.hEditFont)
        {
            DeleteObject(g_cal.hEditFont);
            g_cal.hEditFont = nullptr;
        }
        if (g_cal.hEditBgBrush)
        {
            DeleteObject(g_cal.hEditBgBrush);
            g_cal.hEditBgBrush = nullptr;
        }
    }

    void EnsureNativeEditorCreated()
    {
        if (g_cal.viewMode != CalendarViewMode::EventEditor)
            return;
        if (g_cal.hEditCtrl && IsWindow(g_cal.hEditCtrl))
            return;
        if (IsRectEmpty(&g_cal.rcLastCanvas))
            return;

        HWND hParent = GetForegroundWindow();
        if (!hParent)
            hParent = GetActiveWindow();
        if (!hParent)
            return;

        g_cal.hHostWnd = hParent;
        g_cal.hEditBgBrush = CreateSolidBrush(RGB(34, 37, 45));
        SetWindowSubclass(hParent, HostEditColorSubclassProc, 1, 0);

        int editX = g_cal.rcLastCanvas.left + 24;
        int editY = g_cal.rcLastCanvas.top + 56;
        int editW = (g_cal.rcLastCanvas.right - g_cal.rcLastCanvas.left) - 48;
        int editH = (g_cal.rcLastCanvas.bottom - g_cal.rcLastCanvas.top) - 96;

        g_cal.hEditCtrl = CreateWindowExW(
            0, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
            editX, editY, editW, editH,
            hParent, nullptr, nullptr, nullptr);

        if (g_cal.hEditCtrl)
        {
            // Remove global hotkeys temporarily
            if (g_cal.api && g_cal.api->SuspendHostHotkeys)
            g_cal.api->SuspendHostHotkeys(g_cal.hostCtx);
            
            g_cal.hEditFont = CreateUiFont(26, false, false);
            SendMessageW(g_cal.hEditCtrl, WM_SETFONT, reinterpret_cast<WPARAM>(g_cal.hEditFont), TRUE);
            SetWindowSubclass(g_cal.hEditCtrl, EditKeySubclassProc, 1, 0);

            SendMessageW(g_cal.hEditCtrl, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(10, 10));
            std::wstring crlfText = NormalizeToCRLF(g_cal.editorText);
            SetWindowTextW(g_cal.hEditCtrl, crlfText.c_str());
            int len = GetWindowTextLengthW(g_cal.hEditCtrl);
            SendMessageW(g_cal.hEditCtrl, EM_SETSEL, len, len);
            SetFocus(g_cal.hEditCtrl);
        }
    }

    void EnterEditorForDate(int y, int m, int d, bool returnToMonth)
    {
        g_cal.editYear = y;
        g_cal.editMonth = m;
        g_cal.editDay = d;
        g_cal.returnToMonthAfterEdit = returnToMonth;
        g_cal.viewMode = CalendarViewMode::EventEditor;

        auto it = g_cal.events.find(FormatDateKey(y, m, d));
        g_cal.editorText = (it != g_cal.events.end()) ? it->second : L"";

        DestroyNativeEditor();
        EnsureNativeEditorCreated();
    }

    void SaveCurrentEditorAndClose(bool closeEditor)
    {
        if (g_cal.hEditCtrl && IsWindow(g_cal.hEditCtrl))
        {
            int len = GetWindowTextLengthW(g_cal.hEditCtrl);
            std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
            if (len > 0)
                GetWindowTextW(g_cal.hEditCtrl, &buf[0], len + 1);
            buf.resize(static_cast<size_t>(len));

            std::wstring normalized = NormalizeToLF(buf);
            if (normalized != g_cal.editorText)
            {
                g_cal.editorText = normalized;
                std::wstring key = FormatDateKey(g_cal.editYear, g_cal.editMonth, g_cal.editDay);
                if (g_cal.editorText.empty())
                    g_cal.events.erase(key);
                else
                    g_cal.events[key] = g_cal.editorText;
                SaveEventsToDisk();
            }
        }

        // 若仅为 WM_DESTROY 紧急保存，落盘后直接返回，避免递归销毁或操作正在销毁的宿主窗口
        if (!closeEditor)
            return;

        DestroyNativeEditor();

        if (g_cal.api && g_cal.api->InvalidateSlot)
            g_cal.api->InvalidateSlot(g_cal.hostCtx);
        if (g_cal.returnToMonthAfterEdit)
        {
            g_cal.viewMode = CalendarViewMode::MonthGrid;
            if (g_cal.api && g_cal.api->InvalidateCenterCanvas)
                g_cal.api->InvalidateCenterCanvas(g_cal.hostCtx);
        }
        else if (g_cal.api && g_cal.api->ReleaseCenterCanvas)
        {
            g_cal.api->ReleaseCenterCanvas(g_cal.hostCtx);
        }
    }

    bool __cdecl Cal_OnInit(void *hostCtx, const PatternHostAPI *hostApi)
    {
        g_cal.hostCtx = hostCtx;
        g_cal.api = hostApi;
        RefreshTodayDate();
        g_cal.viewYear = g_cal.todayYear;
        g_cal.viewMonth = g_cal.todayMonth;
        LoadEventsFromDisk();
        return true;
    }

    void __cdecl Cal_OnShutdown(void)
    {
        DestroyNativeEditor();
        SaveEventsToDisk();
    }

    WidgetSlotPosition __cdecl Cal_GetPreferredSlot(int *outDesiredWidth, int *outDesiredHeight)
    {
        if (outDesiredWidth)
            *outDesiredWidth = 420;
        if (outDesiredHeight)
            *outDesiredHeight = 44;
        return WIDGET_SLOT_TOP;
    }

    void __cdecl Cal_OnSlotPaint(HDC hdc, const RECT *rcSlot, bool /*isFocused*/, bool isHovered)
    {
        RefreshTodayDate();
        bool hasTodo = HasTodayEvents();
        bool isEn = (g_cal.api && g_cal.api->isEnglish);

        HBRUSH hBg = CreateSolidBrush(RGB(28, 30, 36));
        HPEN hBorder = CreatePen(PS_SOLID, 1, isHovered ? RGB(100, 160, 255) : RGB(62, 66, 78));
        HGDIOBJ oldBr = SelectObject(hdc, hBg);
        HGDIOBJ oldPen = SelectObject(hdc, hBorder);
        Rectangle(hdc, rcSlot->left, rcSlot->top, rcSlot->right, rcSlot->bottom);
        SelectObject(hdc, oldPen);
        SelectObject(hdc, oldBr);
        DeleteObject(hBorder);
        DeleteObject(hBg);

        SetBkMode(hdc, TRANSPARENT);
        std::wstring dateStr = FormatDateKey(g_cal.todayYear, g_cal.todayMonth, g_cal.todayDay);
        std::wstring todoStr = isEn ? L"Today's TODO" : L"\x4ECA\x65E5\x5F85\x529E\x4E8B\x9879";

        HFONT fDate = CreateUiFont(20, true, g_cal.slotHoverPart == 1);
        HFONT fTodo = CreateUiFont(18, false, g_cal.slotHoverPart == 2);

        HGDIOBJ oldFont = SelectObject(hdc, fDate);
        SIZE szDate{};
        GetTextExtentPoint32W(hdc, dateStr.c_str(), static_cast<int>(dateStr.size()), &szDate);

        SIZE szTodo{};
        if (hasTodo)
        {
            SelectObject(hdc, fTodo);
            GetTextExtentPoint32W(hdc, todoStr.c_str(), static_cast<int>(todoStr.size()), &szTodo);
        }

        int slotW = rcSlot->right - rcSlot->left;
        int slotH = rcSlot->bottom - rcSlot->top;
        int gap = hasTodo ? 24 : 0;
        int totalW = szDate.cx + gap + szTodo.cx;
        int startX = rcSlot->left + (slotW - totalW) / 2;
        int dateY = rcSlot->top + (slotH - szDate.cy) / 2;

        g_cal.rcSlotDate = {startX - 6, rcSlot->top + 4, startX + szDate.cx + 6, rcSlot->bottom - 4};
        SelectObject(hdc, fDate);
        SetTextColor(hdc, (g_cal.slotHoverPart == 1) ? RGB(130, 190, 255) : RGB(238, 240, 245));
        TextOutW(hdc, startX, dateY, dateStr.c_str(), static_cast<int>(dateStr.size()));

        if (hasTodo)
        {
            int todoX = startX + szDate.cx + gap;
            int todoY = rcSlot->top + (slotH - szTodo.cy) / 2;
            g_cal.rcSlotTodo = {todoX - 6, rcSlot->top + 4, todoX + szTodo.cx + 6, rcSlot->bottom - 4};

            HPEN hDiv = CreatePen(PS_SOLID, 1, RGB(75, 80, 95));
            HGDIOBJ pOld = SelectObject(hdc, hDiv);
            MoveToEx(hdc, startX + szDate.cx + gap / 2, rcSlot->top + 11, nullptr);
            LineTo(hdc, startX + szDate.cx + gap / 2, rcSlot->bottom - 11);
            SelectObject(hdc, pOld);
            DeleteObject(hDiv);

            SelectObject(hdc, fTodo);
            SetTextColor(hdc, (g_cal.slotHoverPart == 2) ? RGB(255, 215, 110) : RGB(240, 185, 75));
            TextOutW(hdc, todoX, todoY, todoStr.c_str(), static_cast<int>(todoStr.size()));
        }
        else
        {
            g_cal.rcSlotTodo = {};
        }

        SelectObject(hdc, oldFont);
        DeleteObject(fDate);
        DeleteObject(fTodo);
    }

    void __cdecl Cal_OnSlotFocusChanged(bool /*isFocused*/)
    {
        if (g_cal.api && g_cal.api->InvalidateSlot)
            g_cal.api->InvalidateSlot(g_cal.hostCtx);
    }

    bool __cdecl Cal_OnSlotWindowMessage(UINT msg, WPARAM /*wParam*/, LPARAM lParam, const RECT * /*rcSlot*/)
    {
        if (msg == WM_MOUSEMOVE)
        {
            POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
            int part = 0;
            if (PtInRect(&g_cal.rcSlotDate, pt))
                part = 1;
            else if (!IsRectEmpty(&g_cal.rcSlotTodo) && PtInRect(&g_cal.rcSlotTodo, pt))
                part = 2;
            if (part != g_cal.slotHoverPart)
            {
                g_cal.slotHoverPart = part;
                if (g_cal.api && g_cal.api->InvalidateSlot)
                    g_cal.api->InvalidateSlot(g_cal.hostCtx);
            }
            return part != 0;
        }
        if (msg == WM_LBUTTONDOWN)
        {
            POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
            if (PtInRect(&g_cal.rcSlotDate, pt))
            {
                // 若待办编辑器正打开，先自动保存并销毁原生 EDIT 控件，强制切回月历视图
                if (g_cal.viewMode == CalendarViewMode::EventEditor || g_cal.hEditCtrl != nullptr)
                {
                    g_cal.returnToMonthAfterEdit = true;
                    SaveCurrentEditorAndClose(true);
                }

                RefreshTodayDate();
                g_cal.viewYear = g_cal.todayYear;
                g_cal.viewMonth = g_cal.todayMonth;
                g_cal.viewMode = CalendarViewMode::MonthGrid;

                if (g_cal.api && g_cal.api->AcquireCenterCanvas)
                    g_cal.api->AcquireCenterCanvas(g_cal.hostCtx);
                if (g_cal.api && g_cal.api->InvalidateCenterCanvas)
                    g_cal.api->InvalidateCenterCanvas(g_cal.hostCtx);
                return true;
            }
            if (!IsRectEmpty(&g_cal.rcSlotTodo) && PtInRect(&g_cal.rcSlotTodo, pt))
            {
                RefreshTodayDate();
                // 若当前已在编辑其他日期，先自动保存旧编辑内容再打开今日待办
                if (g_cal.viewMode == CalendarViewMode::EventEditor || g_cal.hEditCtrl != nullptr)
                {
                    g_cal.returnToMonthAfterEdit = true;
                    SaveCurrentEditorAndClose(true);
                }
                EnterEditorForDate(g_cal.todayYear, g_cal.todayMonth, g_cal.todayDay, false);
                if (g_cal.api && g_cal.api->AcquireCenterCanvas)
                    g_cal.api->AcquireCenterCanvas(g_cal.hostCtx);
                if (g_cal.api && g_cal.api->InvalidateCenterCanvas)
                    g_cal.api->InvalidateCenterCanvas(g_cal.hostCtx);
                return true;
            }
        }

        return false;
    }

    void PaintCloseButton(HDC hdc, const RECT *rcCanvas)
    {
        int btnSize = 32;
        g_cal.rcCloseBtn = {rcCanvas->right - btnSize - 14, rcCanvas->top + 12, rcCanvas->right - 14, rcCanvas->top + 12 + btnSize};
        HBRUSH hBtn = CreateSolidBrush(RGB(52, 56, 68));
        FillRect(hdc, &g_cal.rcCloseBtn, hBtn);
        DeleteObject(hBtn);

        HPEN hX = CreatePen(PS_SOLID, 2, RGB(230, 234, 242));
        HGDIOBJ oldP = SelectObject(hdc, hX);
        int cx = (g_cal.rcCloseBtn.left + g_cal.rcCloseBtn.right) / 2;
        int cy = (g_cal.rcCloseBtn.top + g_cal.rcCloseBtn.bottom) / 2;
        MoveToEx(hdc, cx - 6, cy - 6, nullptr);
        LineTo(hdc, cx + 7, cy + 7);
        MoveToEx(hdc, cx + 6, cy - 6, nullptr);
        LineTo(hdc, cx - 7, cy + 7);
        SelectObject(hdc, oldP);
        DeleteObject(hX);
    }

    void PaintMonthGrid(HDC hdc, const RECT *rcCanvas)
    {
        bool isEn = (g_cal.api && g_cal.api->isEnglish);
        int w = rcCanvas->right - rcCanvas->left;
        int h = rcCanvas->bottom - rcCanvas->top;

        HFONT fTitle = CreateUiFont(22, true, false);
        HGDIOBJ oldFont = SelectObject(hdc, fTitle);
        SetTextColor(hdc, RGB(242, 245, 250));

        wchar_t title[32]{};
        swprintf_s(title, L"%04d - %02d", g_cal.viewYear, g_cal.viewMonth);
        RECT rcTitle{rcCanvas->left + 60, rcCanvas->top + 12, rcCanvas->right - 60, rcCanvas->top + 46};
        DrawTextW(hdc, title, -1, &rcTitle, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        g_cal.rcPrevMonthBtn = {rcCanvas->left + 20, rcCanvas->top + 14, rcCanvas->left + 54, rcCanvas->top + 44};
        g_cal.rcNextMonthBtn = {rcCanvas->right - 92, rcCanvas->top + 14, rcCanvas->right - 58, rcCanvas->top + 44};
        DrawTextW(hdc, L"<", -1, &g_cal.rcPrevMonthBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DrawTextW(hdc, L">", -1, &g_cal.rcNextMonthBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        static const wchar_t *kWeekEn[7] = {L"Sun", L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat"};
        static const wchar_t *kWeekZh[7] = {L"\x65E5", L"\x4E00", L"\x4E8C", L"\x4E09", L"\x56DB", L"\x4E94", L"\x516D"};

        HFONT fWeek = CreateUiFont(15, true, false);
        SelectObject(hdc, fWeek);
        SetTextColor(hdc, RGB(150, 158, 175));

        int gridLeft = rcCanvas->left + 20;
        int gridTop = rcCanvas->top + 54;
        int cellW = (w - 40) / 7;
        int weekHeaderH = 26;

        for (int col = 0; col < 7; ++col)
        {
            RECT rcW{gridLeft + col * cellW, gridTop, gridLeft + (col + 1) * cellW, gridTop + weekHeaderH};
            DrawTextW(hdc, isEn ? kWeekEn[col] : kWeekZh[col], -1, &rcW, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        int cellsTop = gridTop + weekHeaderH + 4;
        int cellH = (h - (cellsTop - rcCanvas->top) - 34) / 6;
        int firstDow = GetFirstWeekdayOfMonth(g_cal.viewYear, g_cal.viewMonth);
        int totalDays = GetDaysInMonth(g_cal.viewYear, g_cal.viewMonth);

        HFONT fDay = CreateUiFont(18, false, false);
        SelectObject(hdc, fDay);

        for (int idx = 0; idx < 42; ++idx)
        {
            int r = idx / 7, c = idx % 7;
            RECT rcCell{gridLeft + c * cellW + 3, cellsTop + r * cellH + 3, gridLeft + (c + 1) * cellW - 3, cellsTop + (r + 1) * cellH - 3};
            g_cal.rcDayCells[idx] = rcCell;

            int dayNum = idx - firstDow + 1;
            if (dayNum < 1 || dayNum > totalDays)
            {
                g_cal.dayCellNumbers[idx] = 0;
                continue;
            }
            g_cal.dayCellNumbers[idx] = dayNum;

            bool past = IsPastDate(g_cal.viewYear, g_cal.viewMonth, dayNum);
            bool isToday = (g_cal.viewYear == g_cal.todayYear && g_cal.viewMonth == g_cal.todayMonth && dayNum == g_cal.todayDay);
            bool isHoverFuture = (!past && !isToday && idx == g_cal.hoverDayCell);
            bool highlightBorder = (isToday || isHoverFuture);
            bool hasEvent = (g_cal.events.find(FormatDateKey(g_cal.viewYear, g_cal.viewMonth, dayNum)) != g_cal.events.end());

            HBRUSH hCellBr = CreateSolidBrush(past ? RGB(30, 32, 38) : RGB(42, 46, 56));
            HPEN hCellPen = CreatePen(PS_SOLID, highlightBorder ? 2 : 1, highlightBorder ? RGB(100, 175, 255) : RGB(58, 62, 74));
            HGDIOBJ oB = SelectObject(hdc, hCellBr);
            HGDIOBJ oP = SelectObject(hdc, hCellPen);
            RoundRect(hdc, rcCell.left, rcCell.top, rcCell.right, rcCell.bottom, 8, 8);
            SelectObject(hdc, oP);
            SelectObject(hdc, oB);
            DeleteObject(hCellPen);
            DeleteObject(hCellBr);
            wchar_t numBuf[8]{};
            swprintf_s(numBuf, L"%d", dayNum);
            SetTextColor(hdc, past ? RGB(105, 110, 122) : RGB(238, 242, 248));
            DrawTextW(hdc, numBuf, -1, &rcCell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            if (hasEvent)
            {
                HBRUSH hDot = CreateSolidBrush(RGB(245, 190, 70));
                HGDIOBJ oldDot = SelectObject(hdc, hDot);
                int dotX = (rcCell.left + rcCell.right) / 2, dotY = rcCell.bottom - 7;
                Ellipse(hdc, dotX - 3, dotY - 3, dotX + 4, dotY + 4);
                SelectObject(hdc, oldDot);
                DeleteObject(hDot);
            }
        }
        HFONT fHint = CreateUiFont(17, false, false);
        SelectObject(hdc, fHint);
        SetTextColor(hdc, RGB(145, 152, 168));
        RECT rcHint{rcCanvas->left + 20, rcCanvas->bottom - 28, rcCanvas->right - 20, rcCanvas->bottom - 6};
        const wchar_t *hint = isEn ? L"Double-click today or a future date to edit TODO" : L"\x53CC\x51FB\x4ECA\x5929\x6216\x672A\x6765\x65E5\x671F\x7F16\x8F91\x5F85\x529E\xFF08\x8FC7\x53BB\x65E5\x671F\x4E0D\x53EF\x7F16\x8F91\xFF09";
        DrawTextW(hdc, hint, -1, &rcHint, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, oldFont);
        DeleteObject(fTitle);
        DeleteObject(fWeek);
        DeleteObject(fDay);
        DeleteObject(fHint);
    }

    void PaintEventEditor(HDC hdc, const RECT *rcCanvas)
    {
        EnsureNativeEditorCreated();

        bool isEn = (g_cal.api && g_cal.api->isEnglish);
        HFONT fTitle = CreateUiFont(20, true, false);
        HGDIOBJ oldFont = SelectObject(hdc, fTitle);
        SetTextColor(hdc, RGB(240, 244, 250));

        wchar_t header[64]{};
        swprintf_s(header, isEn ? L"TODO for %04d-%02d-%02d" : L"%04d-%02d-%02d \x5F85\x529E\x4E8B\x9879", g_cal.editYear, g_cal.editMonth, g_cal.editDay);
        RECT rcHdr{rcCanvas->left + 24, rcCanvas->top + 14, rcCanvas->right - 60, rcCanvas->top + 46};
        DrawTextW(hdc, header, -1, &rcHdr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        RECT rcBox{rcCanvas->left + 22, rcCanvas->top + 54, rcCanvas->right - 22, rcCanvas->bottom - 38};
        HBRUSH hBoxBg = CreateSolidBrush(RGB(34, 37, 45));
        HPEN hBoxPen = CreatePen(PS_SOLID, 1, RGB(78, 84, 100));
        HGDIOBJ oB = SelectObject(hdc, hBoxBg);
        HGDIOBJ oP = SelectObject(hdc, hBoxPen);
        Rectangle(hdc, rcBox.left, rcBox.top, rcBox.right, rcBox.bottom);
        SelectObject(hdc, oP);
        SelectObject(hdc, oB);
        DeleteObject(hBoxPen);
        DeleteObject(hBoxBg);

        HFONT fHint = CreateUiFont(17, false, false);
        SelectObject(hdc, fHint);
        SetTextColor(hdc, RGB(145, 152, 168));
        RECT rcHint{rcCanvas->left + 20, rcCanvas->bottom - 30, rcCanvas->right - 20, rcCanvas->bottom - 6};
        const wchar_t *hint = isEn ? L"Full editor active | Press ESC or [X] to save & exit"
                                   : L"\x652F\x6301\x5149\x6807\x79FB\x52A8\x4E0E\x9009\x4E2D\x5220\x9664 | \x6309 ESC \x6216 [X] \x81EA\x52A8\x4FDD\x5B58";
        DrawTextW(hdc, hint, -1, &rcHint, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, oldFont);
        DeleteObject(fTitle);
        DeleteObject(fHint);
    }

    void __cdecl Cal_OnCanvasEnter(const RECT *rcCanvas)
    {
        if (rcCanvas)
            g_cal.rcLastCanvas = *rcCanvas;
        EnsureNativeEditorCreated();
    }

    void __cdecl Cal_OnCanvasPaint(HDC hdc, const RECT *rcCanvas)
    {
        if (rcCanvas)
            g_cal.rcLastCanvas = *rcCanvas;

        HBRUSH hBg = CreateSolidBrush(RGB(22, 24, 30));
        HPEN hBorder = CreatePen(PS_SOLID, 1, RGB(70, 76, 92));
        HGDIOBJ oB = SelectObject(hdc, hBg);
        HGDIOBJ oP = SelectObject(hdc, hBorder);
        RoundRect(hdc, rcCanvas->left, rcCanvas->top, rcCanvas->right, rcCanvas->bottom, 16, 16);
        SelectObject(hdc, oP);
        SelectObject(hdc, oB);
        DeleteObject(hBorder);
        DeleteObject(hBg);
        SetBkMode(hdc, TRANSPARENT);

        PaintCloseButton(hdc, rcCanvas);
        if (g_cal.viewMode == CalendarViewMode::MonthGrid)
            PaintMonthGrid(hdc, rcCanvas);
        else
            PaintEventEditor(hdc, rcCanvas);
    }

    LRESULT __cdecl Cal_OnCanvasWindowMessage(UINT msg, WPARAM wParam, LPARAM lParam, const RECT *rcCanvas, bool *outHandled)
    {
        if (rcCanvas)
            g_cal.rcLastCanvas = *rcCanvas;
        if (outHandled)
            *outHandled = true;

        // 如果当前焦点在原生 EDIT 控件上，放行所有键盘与输入法消息给 EDIT 自己处理
        if (g_cal.viewMode == CalendarViewMode::EventEditor && g_cal.hEditCtrl && GetFocus() == g_cal.hEditCtrl)
        {
            if ((msg >= WM_KEYFIRST && msg <= WM_KEYLAST) ||
                msg == WM_IME_STARTCOMPOSITION || msg == WM_IME_COMPOSITION ||
                msg == WM_IME_ENDCOMPOSITION || msg == WM_IME_CHAR || msg == WM_IME_NOTIFY)
            {
                if (outHandled)
                    *outHandled = false;
                return 0;
            }
        }

        if (msg == WM_LBUTTONDOWN)
        {
            POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
            if (PtInRect(&g_cal.rcCloseBtn, pt))
            {
                if (g_cal.viewMode == CalendarViewMode::EventEditor)
                    SaveCurrentEditorAndClose();
                else if (g_cal.api && g_cal.api->ReleaseCenterCanvas)
                    g_cal.api->ReleaseCenterCanvas(g_cal.hostCtx);
                return 0;
            }
            if (g_cal.viewMode == CalendarViewMode::MonthGrid)
            {
                if (PtInRect(&g_cal.rcPrevMonthBtn, pt))
                {
                    if (--g_cal.viewMonth < 1)
                    {
                        g_cal.viewMonth = 12;
                        --g_cal.viewYear;
                    }
                    g_cal.api->InvalidateCenterCanvas(g_cal.hostCtx);
                    return 0;
                }
                if (PtInRect(&g_cal.rcNextMonthBtn, pt))
                {
                    if (++g_cal.viewMonth > 12)
                    {
                        g_cal.viewMonth = 1;
                        ++g_cal.viewYear;
                    }
                    g_cal.api->InvalidateCenterCanvas(g_cal.hostCtx);
                    return 0;
                }
            }
        }

        if (msg == WM_MOUSEMOVE && g_cal.viewMode == CalendarViewMode::MonthGrid)
        {
            POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
            int newHover = -1;
            for (int i = 0; i < 42; ++i)
            {
                int dayNum = g_cal.dayCellNumbers[i];
                if (dayNum <= 0)
                    continue;
                bool past = IsPastDate(g_cal.viewYear, g_cal.viewMonth, dayNum);
                bool isToday = (g_cal.viewYear == g_cal.todayYear && g_cal.viewMonth == g_cal.todayMonth && dayNum == g_cal.todayDay);
                if (!past && !isToday && PtInRect(&g_cal.rcDayCells[i], pt))
                {
                    newHover = i;
                    break;
                }
            }
            if (newHover != g_cal.hoverDayCell)
            {
                g_cal.hoverDayCell = newHover;
                g_cal.api->InvalidateCenterCanvas(g_cal.hostCtx);
            }
            return 0;
        }

        if (msg == WM_LBUTTONDBLCLK && g_cal.viewMode == CalendarViewMode::MonthGrid)
        {
            POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
            for (int i = 0; i < 42; ++i)
            {
                if (g_cal.dayCellNumbers[i] > 0 && PtInRect(&g_cal.rcDayCells[i], pt))
                {
                    if (!IsPastDate(g_cal.viewYear, g_cal.viewMonth, g_cal.dayCellNumbers[i]))
                    {
                        EnterEditorForDate(g_cal.viewYear, g_cal.viewMonth, g_cal.dayCellNumbers[i], true);
                        g_cal.api->InvalidateCenterCanvas(g_cal.hostCtx);
                    }
                    return 0;
                }
            }
        }

        if (msg == WM_CHAR && g_cal.viewMode == CalendarViewMode::EventEditor && g_cal.hEditCtrl && IsWindow(g_cal.hEditCtrl))
        {
            wchar_t ch = static_cast<wchar_t>(wParam);
            if (ch == VK_RETURN)
            {
                SendMessageW(g_cal.hEditCtrl, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(L"\r\n"));
            }
            else if (ch == L' ')
            {
                SendMessageW(g_cal.hEditCtrl, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(L" "));
            }
            return 0;
        }

        if (msg == WM_KEYDOWN && wParam == VK_ESCAPE)
        {
            if (g_cal.viewMode == CalendarViewMode::EventEditor)
                SaveCurrentEditorAndClose();
            else if (g_cal.api && g_cal.api->ReleaseCenterCanvas)
                g_cal.api->ReleaseCenterCanvas(g_cal.hostCtx);
            return 0;
        }
        return 0;
    }

    void __cdecl Cal_OnCanvasLeave(void)
    {
        if (g_cal.viewMode == CalendarViewMode::EventEditor)
        {
            SaveCurrentEditorAndClose();
        }
        else
        {
            DestroyNativeEditor();
        }
    }

    const PatternWidgetPlugin g_calendarPlugin = {
        sizeof(PatternWidgetPlugin), PATTERN_WIDGET_SDK_VERSION,
        L"builtin.calendar", L"Calendar & TODO",
        &Cal_OnInit, &Cal_OnShutdown, &Cal_GetPreferredSlot,
        &Cal_OnSlotPaint, &Cal_OnSlotFocusChanged, &Cal_OnSlotWindowMessage,
        &Cal_OnCanvasEnter, &Cal_OnCanvasPaint, &Cal_OnCanvasWindowMessage, &Cal_OnCanvasLeave};
} // namespace

extern "C" __declspec(dllexport) const PatternWidgetPlugin *__cdecl GetPatternWidgetPlugin(void)
{
    return &g_calendarPlugin;
}