#include "ui/NavIcon.h"

void NavIcon::DrawApplications(HDC device, const RECT& area, COLORREF color)
{
    const int width = area.right - area.left;
    const int height = area.bottom - area.top;
    const int size = (width < height) ? width : height;
    if (size <= 4) {
        return;
    }

    const int gap = size / 5;
    const int cell = (size - gap) / 2;
    const int left = area.left + (width - size) / 2;
    const int top = area.top + (height - size) / 2;

    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ oldBrush = SelectObject(device, brush);
    HGDIOBJ oldPen = SelectObject(device, GetStockObject(NULL_PEN));

    RoundRect(device, left, top, left + cell, top + cell, 4, 4);
    RoundRect(device, left + cell + gap, top, left + size, top + cell, 4, 4);
    RoundRect(device, left, top + cell + gap, left + cell, top + size, 4, 4);
    RoundRect(device, left + cell + gap, top + cell + gap, left + size, top + size, 4, 4);

    SelectObject(device, oldPen);
    SelectObject(device, oldBrush);
    DeleteObject(brush);
}

void NavIcon::DrawFolder(HDC device, const RECT& area, COLORREF color)
{
    const int width = area.right - area.left;
    const int height = area.bottom - area.top;
    if (width <= 4 || height <= 4) {
        return;
    }

    const int tabRight = area.left + width * 45 / 100;
    const int tabTop = area.top + height / 6;
    const int bodyTop = area.top + height / 4;

    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ oldBrush = SelectObject(device, brush);
    HGDIOBJ oldPen = SelectObject(device, GetStockObject(NULL_PEN));

    RECT tab{area.left, tabTop, tabRight, bodyTop};
    FillRect(device, &tab, brush);
    RoundRect(device, area.left, bodyTop, area.right, area.bottom, 6, 6);

    SelectObject(device, oldPen);
    SelectObject(device, oldBrush);
    DeleteObject(brush);
}
