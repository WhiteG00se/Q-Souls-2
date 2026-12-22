#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
// Redirect upstream hook discovery to the test's writable PE copy.
inline HMODULE scholarImage;
inline HMODULE testModule(LPCWSTR name) {
    return name ? GetModuleHandleW(name) : scholarImage;
}
#define GetModuleHandleW testModule
