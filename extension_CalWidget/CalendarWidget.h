#pragma once
#include "PatternWidgetSDK.h"

#ifdef __cplusplus
extern "C" {
#endif

// Returns the vtable for the built-in / sample Calendar & Todo widget.
// Can be linked directly into the host or exported from CalendarWidget.dll.
__declspec(dllexport) const PatternWidgetPlugin* __cdecl GetPatternWidgetPlugin(void);

#ifdef __cplusplus
}
#endif
