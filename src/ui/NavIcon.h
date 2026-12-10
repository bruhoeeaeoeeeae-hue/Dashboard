#pragma once

#include <windows.h>

#include <string>

// Draws the small pictograms used by the app. No image files are needed.
class NavIcon {
public:
    // A 2x2 grid of squares: the applications page.
    static void DrawApplications(HDC device, const RECT& area, COLORREF color);

    // A folder shape: the places page.
    static void DrawFolder(HDC device, const RECT& area, COLORREF color);
};
