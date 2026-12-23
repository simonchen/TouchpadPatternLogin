# Calendar & TODO Lock-Screen Widget

An official open-source reference plugin for **TouchpadPatternLogin**, built on the pure-C **`PatternWidgetSDK.h`** ABI contract.
<img width="280" height="270" alt="{80764D72-319E-4E06-BC4C-A617F761E2A8}" src="https://github.com/user-attachments/assets/0d6e9312-ba3f-4cb0-b46f-017e1f125aa9" />    <img width="280" height="267" alt="{EDBE038E-F0C0-46DA-842C-9FD5CC751F59}" src="https://github.com/user-attachments/assets/281933d4-dd8a-4ac7-9838-4dcb2d28d789" />

## Features

- **Lock-Screen Summary Slot**: Displays the current date and today's TODO headline above the 3×3 pattern grid.
- **Interactive Monthly Calendar**: Click the top slot to expand a monthly view with month navigation and task indicators.
- **Native Multiline TODO Editor**: Double-click today or any future date to edit notes in a native Win32 `EDIT` control with full Windows IME support (such as Microsoft Pinyin) via host hotkey suspension.
- **Auto-Save Protection**: Saves TODO entries to `%ProgramData%\TouchpadPatternLogin\widgets\calendar_events.dat` on `ESC`, `[X]`, or overlay destruction.
- **Bilingual UI**: Switches between English and Simplified Chinese based on `PatternHostAPI::isEnglish`.

## Directory Contents

- `plugins/CalendarWidget.dll` — Prebuilt x64 plugin binary ready for immediate deployment.
- `PatternWidgetSDK.h` — Host/plugin pure-C ABI header (`PATTERN_WIDGET_SDK_VERSION = 2`).
- `CalendarWidget.h` / `CalendarWidget.cpp` — Complete plugin source code.
- `CMakeLists.txt` — Standalone CMake build configuration.

## Quick Installation (Prebuilt Binary)

1. Copy the `plugins/` folder (containing `CalendarWidget.dll`) into the same directory as `TouchpadPatternConfig.exe`.
2. Run `TouchpadPatternConfig.exe` as Administrator and click **Install Plugin** to deploy `plugins/*.dll` to `%ProgramData%\TouchpadPatternLogin\plugins\`.
3. Press `Win + L` to view the widget on the lock screen.

## Building from Source

```bash
cmake -B build -A x64
cmake --build build --config Release
```

The compiled DLL will be output to `build/Release/plugins/CalendarWidget.dll`. For custom widget development details, refer to the [Widget Plugin Development Guide](https://github.com/simonchen/TouchpadPatternLogin/wiki).

