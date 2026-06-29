#pragma once

#include <windows.h>

constexpr UINT SCI_GETTEXT = 2182;
constexpr UINT SCI_GETTEXTLENGTH = 2183;
constexpr UINT SCI_SETTEXT = 2181;
constexpr UINT SCI_GETSELECTIONSTART = 2143;
constexpr UINT SCI_GETSELECTIONEND = 2145;
constexpr UINT SCI_REPLACESEL = 2170;
constexpr UINT SCI_GETTEXTRANGE = 2162;
constexpr UINT SCI_GOTOPOS = 2025;
constexpr UINT SCI_SETSEL = 2160;

struct Sci_CharacterRange {
    intptr_t cpMin;
    intptr_t cpMax;
};

struct Sci_TextRange {
    Sci_CharacterRange chrg;
    char* lpstrText;
};
