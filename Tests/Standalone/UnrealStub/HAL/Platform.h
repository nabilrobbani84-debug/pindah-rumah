// Tiruan kecil HAL/Platform.h: di UBT, PRSIMCORE_API berisi DLLEXPORT, dan makro itu hanya dikenal lewat header ini.
#pragma once

#if defined(_MSC_VER)
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT __attribute__((visibility("default")))
#endif
