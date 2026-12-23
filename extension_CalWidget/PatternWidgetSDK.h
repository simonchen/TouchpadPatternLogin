#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PATTERN_WIDGET_SDK_VERSION 1

// Four peripheral dock positions around the central pattern canvas.
// Protected by screen safe-zone buffers to avoid overlapping native LogonUI controls.
typedef enum {
    WIDGET_SLOT_TOP    = 0,
    WIDGET_SLOT_BOTTOM = 1,
    WIDGET_SLOT_LEFT   = 2,
    WIDGET_SLOT_RIGHT  = 3,
    WIDGET_SLOT_COUNT  = 4
} WidgetSlotPosition;

// Host service table provided to the plugin during OnInit().
typedef struct {
    uint32_t       structSize;
    bool           isEnglish;       // Current UI language flag (true = English, false = Chinese)
    const wchar_t* dataDir;         // Shared local directory for plugin data (e.g., C:\ProgramData\TouchpadPatternLogin\widgets)

    // 1. Request a repaint of this plugin's peripheral dock slot.
    void (*InvalidateSlot)(void* hostCtx);

    // 2. Request exclusive takeover of the central pattern canvas.
    //    When granted, the host completely hides the 3x3 pattern grid and routes
    //    all central canvas painting and window messages exclusively to this plugin.
    bool (*AcquireCenterCanvas)(void* hostCtx);

    // 3. Request a repaint of the central canvas (effective only while holding exclusive control).
    void (*InvalidateCenterCanvas)(void* hostCtx);

    // 4. Release exclusive control of the central canvas and immediately restore the 3x3 pattern grid.
    void (*ReleaseCenterCanvas)(void* hostCtx);

    // 5. Suspend Host Hotkeys
    void (__cdecl *SuspendHostHotkeys)(void* hostCtx);

    // 6. Resume Host Hotkeys
    void (__cdecl *ResumeHostHotkeys)(void* hostCtx);
} PatternHostAPI;

// Callback vtable implemented and returned by each widget plugin.
typedef struct {
    uint32_t       structSize;
    uint32_t       sdkVersion;
    const wchar_t* pluginId;        // Unique identifier (e.g., L"builtin.calendar")
    const wchar_t* displayName;     // Human-readable widget title

    // Lifecycle callbacks
    bool (*OnInit)(void* hostCtx, const PatternHostAPI* hostApi);
    void (*OnShutdown)(void);

    // Declare preferred dock slot and desired width/height in pixels (subject to screen safe buffers).
    WidgetSlotPosition (*GetPreferredSlot)(int* outDesiredWidth, int* outDesiredHeight);

    // ================= Phase A: Peripheral Dock Slot Mode =================
    void (*OnSlotPaint)(HDC hdc, const RECT* rcSlot, bool isFocused, bool isHovered);
    void (*OnSlotFocusChanged)(bool isFocused);
    // Handle mouse, keyboard, or touch events inside the dock slot. Return true if handled.
    bool (*OnSlotWindowMessage)(UINT msg, WPARAM wParam, LPARAM lParam, const RECT* rcSlot);

    // ================= Phase B: Exclusive Central Canvas Mode =================
    // Invoked when AcquireCenterCanvas() succeeds. Initialize custom view state here.
    void (*OnCanvasEnter)(const RECT* rcCanvas);
    // Render the entire central canvas area (the 3x3 pattern grid is completely hidden).
    void (*OnCanvasPaint)(HDC hdc, const RECT* rcCanvas);
    // Handle all window messages (mouse, wheel, keyboard, touch) while holding the central canvas.
    // The plugin must draw its own close button (e.g., top-right [X]) and call ReleaseCenterCanvas() to exit.
    LRESULT (*OnCanvasWindowMessage)(UINT msg, WPARAM wParam, LPARAM lParam, const RECT* rcCanvas, bool* outHandled);
    // Invoked when the host forcibly reclaims the central canvas (e.g., global reset hotkey or overlay close).
    void (*OnCanvasLeave)(void);
} PatternWidgetPlugin;

// The sole C export required from an external widget plugin DLL.
typedef const PatternWidgetPlugin* (__cdecl *PFN_GetPatternWidgetPlugin)(void);

#ifdef __cplusplus
}
#endif
