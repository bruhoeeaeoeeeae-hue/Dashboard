#include "ui/SectionsView.h"

#include <windowsx.h>

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "shell/IconLoader.h"
#include "ui/NavIcon.h"

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardSectionsView";

constexpr int kIconOnlyWidth = 72;
constexpr int kIconOnlyHeight = 72;
constexpr int kLabelWidth = 120;
constexpr int kLabelHeight = 104;

constexpr int kGap = 12;
constexpr int kMargin = 16;
constexpr int kHeaderHeight = 22;
constexpr int kHeaderGap = 8;
constexpr int kSectionGap = 24;
constexpr int kPencilSize = 14;
constexpr int kPencilGap = 8;
constexpr int kDragThreshold = 5;

constexpr COLORREF kSectionPanel = RGB(0xEF, 0xF3, 0xF9);
constexpr COLORREF kTileFill = RGB(0xFF, 0xFF, 0xFF);
constexpr COLORREF kTileFillHover = RGB(0xF7, 0xF9, 0xFC);
constexpr COLORREF kTileFillPressed = RGB(0xE4, 0xEA, 0xF2);
constexpr COLORREF kTileBorder = RGB(0xD8, 0xDF, 0xEA);
constexpr COLORREF kTileBorderHover = RGB(0x9A, 0x9A, 0x9A);
constexpr COLORREF kDeleteBorder = RGB(0xD0, 0x4A, 0x4A);
constexpr COLORREF kDeleteMark = RGB(0xC0, 0x30, 0x30);
constexpr COLORREF kDropMark = RGB(0x3B, 0x7D, 0xD0);
constexpr COLORREF kGlyphColor = RGB(0x8A, 0x8A, 0x8A);
constexpr COLORREF kLabelColor = RGB(0x33, 0x33, 0x33);
constexpr COLORREF kHeaderColor = RGB(0x33, 0x33, 0x33);
constexpr COLORREF kPencilColor = RGB(0xA8, 0xA8, 0xA8);
constexpr COLORREF kPencilColorHover = RGB(0x44, 0x44, 0x44);

void DrawBox(HDC device, const RECT& box, bool hovered, bool pressed, bool deleting, bool renaming)
{
    const COLORREF fill = pressed ? kTileFillPressed : (hovered ? kTileFillHover : kTileFill);

    HBRUSH fillBrush = CreateSolidBrush(fill);
    FillRect(device, &box, fillBrush);
    DeleteObject(fillBrush);

    COLORREF borderColor = hovered ? kTileBorderHover : kTileBorder;
    if (deleting) {
        borderColor = kDeleteBorder;
    } else if (renaming) {
        borderColor = kDropMark;
    }

    HPEN border = CreatePen(PS_SOLID, 1, borderColor);
    HGDIOBJ oldPen = SelectObject(device, border);
    HGDIOBJ oldBrush = SelectObject(device, GetStockObject(NULL_BRUSH));
    RoundRect(device, box.left, box.top, box.right - 1, box.bottom - 1, 10, 10);
    SelectObject(device, oldBrush);
    SelectObject(device, oldPen);
    DeleteObject(border);
}

void FillPanel(HDC device, const RECT& box, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ oldBrush = SelectObject(device, brush);
    HGDIOBJ oldPen = SelectObject(device, GetStockObject(NULL_PEN));
    RoundRect(device, box.left, box.top, box.right, box.bottom, 14, 14);
    SelectObject(device, oldPen);
    SelectObject(device, oldBrush);
    DeleteObject(brush);
}

void DrawCross(HDC device, int left, int top, int size)
{
    HPEN pen = CreatePen(PS_SOLID, 2, kDeleteMark);
    HGDIOBJ oldPen = SelectObject(device, pen);

    MoveToEx(device, left, top, nullptr);
    LineTo(device, left + size, top + size);
    MoveToEx(device, left + size, top, nullptr);
    LineTo(device, left, top + size);

    SelectObject(device, oldPen);
    DeleteObject(pen);
}

void DrawDeleteBadge(HDC device, const RECT& box)
{
    const int size = 9;
    DrawCross(device, box.right - 9 - size, box.top + 9, size);
}

void DrawPlus(HDC device, const RECT& box)
{
    const int width = box.right - box.left;
    const int height = box.bottom - box.top;
    const int arm = width / 6;
    const int centerX = box.left + width / 2;
    const int centerY = box.top + height / 2;

    HBRUSH brush = CreateSolidBrush(RGB(0x60, 0x60, 0x60));

    RECT horizontal{centerX - arm, centerY - 1, centerX + arm, centerY + 2};
    FillRect(device, &horizontal, brush);

    RECT vertical{centerX - 1, centerY - arm, centerX + 2, centerY + arm};
    FillRect(device, &vertical, brush);

    DeleteObject(brush);
}

void DrawGlyph(HDC device, const SectionTile& tile, int left, int top, int size)
{
    if (tile.icon != nullptr) {
        DrawIconEx(device, left, top, tile.icon, size, size, 0, nullptr, DI_NORMAL);
        return;
    }

    RECT area{left, top, left + size, top + size};
    NavIcon::DrawFolder(device, area, kGlyphColor);
}

} // namespace

SectionsView::~SectionsView()
{
    ReleaseSections();
    if (titleFont_ != nullptr) {
        DeleteObject(titleFont_);
    }
}

bool SectionsView::Create(HWND parent, HINSTANCE instance, bool showLabels)
{
    instance_ = instance;
    showLabels_ = showLabels;

    titleFont_ = CreateFontW(
        -13,
        0,
        0,
        0,
        FW_SEMIBOLD,
        FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        L"Segoe UI");

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &SectionsView::WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = kWindowClass;

    if (RegisterClassExW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    window_ = CreateWindowExW(
        0,
        kWindowClass,
        nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL,
        0,
        0,
        0,
        0,
        parent,
        nullptr,
        instance,
        this);

    return window_ != nullptr;
}

void SectionsView::SetSections(std::vector<SectionTiles> sections)
{
    ReleaseSections();
    sections_ = std::move(sections);

    hoverSection_ = -1;
    hoverIndex_ = -1;
    hoverPencil_ = -1;
    CancelInteraction();

    UpdateLayout();
    InvalidateRect(window_, nullptr, TRUE);
}

void SectionsView::SetDeleteMode(bool enabled)
{
    if (deleteMode_ == enabled) {
        return;
    }

    deleteMode_ = enabled;
    InvalidateRect(window_, nullptr, TRUE);
}

void SectionsView::SetRenameMode(bool enabled)
{
    if (renameMode_ == enabled) {
        return;
    }

    renameMode_ = enabled;
    InvalidateRect(window_, nullptr, TRUE);
}

void SectionsView::ScrollToEnd()
{
    ScrollTo(ContentHeight());
}

void SectionsView::ReleaseSections()
{
    for (SectionTiles& section : sections_) {
        for (SectionTile& tile : section.tiles) {
            if (tile.icon != nullptr) {
                DestroyIcon(tile.icon);
                tile.icon = nullptr;
            }
        }
    }

    sections_.clear();
    layouts_.clear();
}

int SectionsView::TileWidth() const
{
    return showLabels_ ? kLabelWidth : kIconOnlyWidth;
}

int SectionsView::TileHeight() const
{
    return showLabels_ ? kLabelHeight : kIconOnlyHeight;
}

void SectionsView::UpdateLayout()
{
    layouts_.clear();

    const int columns = std::max(1, (clientWidth_ - 2 * kMargin + kGap) / (TileWidth() + kGap));

    HDC screen = GetDC(window_);
    HGDIOBJ oldFont = SelectObject(
        screen,
        titleFont_ != nullptr ? titleFont_ : GetStockObject(DEFAULT_GUI_FONT));

    int y = kMargin;
    for (const SectionTiles& section : sections_) {
        SectionLayout layout;
        layout.headerTop = y;
        layout.rowsTop = y + kHeaderHeight + kHeaderGap;
        layout.columns = columns;
        layout.itemCount = static_cast<int>(section.tiles.size());

        const int slots = layout.itemCount + 1;
        layout.rows = std::max(1, (slots + columns - 1) / columns);

        SIZE textSize{};
        if (!section.name.empty()) {
            GetTextExtentPoint32W(
                screen,
                section.name.c_str(),
                static_cast<int>(section.name.size()),
                &textSize);
        }
        layout.pencilLeft = kMargin + textSize.cx + kPencilGap;

        y = layout.rowsTop + layout.rows * (TileHeight() + kGap) - kGap + kSectionGap;
        layouts_.push_back(layout);
    }

    SelectObject(screen, oldFont);
    ReleaseDC(window_, screen);

    UpdateScrollBar();
}

RECT SectionsView::TileRect(const SectionLayout& layout, int index) const
{
    const int row = index / layout.columns;
    const int column = index % layout.columns;

    const int left = kMargin + column * (TileWidth() + kGap);
    const int top = layout.rowsTop + row * (TileHeight() + kGap) - scrollY_;

    return RECT{left, top, left + TileWidth(), top + TileHeight()};
}

RECT SectionsView::HeaderRect(const SectionLayout& layout) const
{
    const int top = layout.headerTop - scrollY_;
    return RECT{kMargin, top, std::max(kMargin, clientWidth_ - kMargin), top + kHeaderHeight};
}

RECT SectionsView::PencilRect(const SectionLayout& layout) const
{
    const int top = layout.headerTop - scrollY_ + (kHeaderHeight - kPencilSize) / 2;
    return RECT{layout.pencilLeft, top, layout.pencilLeft + kPencilSize, top + kPencilSize};
}

SectionsView::TileRef SectionsView::HitTest(int x, int y) const
{
    for (std::size_t section = 0; section < layouts_.size(); ++section) {
        const SectionLayout& layout = layouts_[section];
        for (int index = 0; index <= layout.itemCount; ++index) {
            const RECT box = TileRect(layout, index);
            if (x >= box.left && x < box.right && y >= box.top && y < box.bottom) {
                return TileRef{static_cast<int>(section), index};
            }
        }
    }

    return TileRef{};
}

int SectionsView::PencilAt(int x, int y) const
{
    for (std::size_t section = 0; section < layouts_.size(); ++section) {
        RECT box = PencilRect(layouts_[section]);
        InflateRect(&box, 4, 4);
        if (x >= box.left && x < box.right && y >= box.top && y < box.bottom) {
            return static_cast<int>(section);
        }
    }

    return -1;
}

int SectionsView::HeaderAt(int x, int y) const
{
    for (std::size_t section = 0; section < layouts_.size(); ++section) {
        const RECT box = HeaderRect(layouts_[section]);
        if (x >= box.left && x < box.right && y >= box.top && y < box.bottom) {
            return static_cast<int>(section);
        }
    }

    return -1;
}

int SectionsView::SectionAt(int y) const
{
    if (layouts_.empty()) {
        return -1;
    }

    for (std::size_t section = 0; section < layouts_.size(); ++section) {
        const SectionLayout& layout = layouts_[section];
        const int top = layout.headerTop - scrollY_;
        const int bottom = layout.rowsTop - scrollY_ + layout.rows * (TileHeight() + kGap);
        if (y >= top && y < bottom) {
            return static_cast<int>(section);
        }
    }

    if (y < layouts_.front().headerTop - scrollY_) {
        return 0;
    }

    return static_cast<int>(layouts_.size()) - 1;
}

int SectionsView::SlotAt(int section, int x, int y) const
{
    if (section < 0 || section >= static_cast<int>(layouts_.size())) {
        return -1;
    }

    const SectionLayout& layout = layouts_[static_cast<std::size_t>(section)];
    const int tops = layout.rowsTop - scrollY_;

    int row = (y - tops) / (TileHeight() + kGap);
    row = std::clamp(row, 0, layout.rows - 1);

    int column = (x - kMargin) / (TileWidth() + kGap);
    column = std::clamp(column, 0, layout.columns);

    const int slot = row * layout.columns + column;
    return std::clamp(slot, 0, layout.itemCount);
}

int SectionsView::ContentHeight() const
{
    if (layouts_.empty()) {
        return 0;
    }

    const SectionLayout& last = layouts_.back();
    return last.rowsTop + last.rows * (TileHeight() + kGap) - kGap + kMargin;
}

void SectionsView::UpdateScrollBar()
{
    const int contentHeight = ContentHeight();
    const int maxScroll = std::max(0, contentHeight - clientHeight_);
    scrollY_ = std::clamp(scrollY_, 0, maxScroll);

    SCROLLINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    info.nMin = 0;
    info.nMax = std::max(0, contentHeight - 1);
    info.nPage = static_cast<UINT>(std::max(0, clientHeight_));
    info.nPos = scrollY_;
    SetScrollInfo(window_, SB_VERT, &info, TRUE);
}

void SectionsView::ScrollTo(int position)
{
    const int maxScroll = std::max(0, ContentHeight() - clientHeight_);
    scrollY_ = std::clamp(position, 0, maxScroll);
    UpdateScrollBar();
    InvalidateRect(window_, nullptr, TRUE);
}

void SectionsView::Paint(HDC target)
{
    RECT client{};
    GetClientRect(window_, &client);
    if (client.right <= 0 || client.bottom <= 0) {
        return;
    }

    HDC buffer = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, client.right, client.bottom);
    HGDIOBJ oldBitmap = SelectObject(buffer, bitmap);

    HBRUSH background = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
    FillRect(buffer, &client, background);
    DeleteObject(background);

    for (std::size_t section = 0; section < sections_.size(); ++section) {
        DrawSection(buffer, section);
    }

    if (sectionDragging_) {
        DrawSectionMarker(buffer);
        DrawSectionGhost(buffer);
    }

    if (dragging_) {
        DrawDropMarker(buffer);
        DrawGhost(buffer);
    }

    BitBlt(target, 0, 0, client.right, client.bottom, buffer, 0, 0, SRCCOPY);

    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}

void SectionsView::DrawSection(HDC device, std::size_t sectionIndex)
{
    const SectionLayout& layout = layouts_[sectionIndex];

    RECT panel{
        kMargin - 8,
        layout.headerTop - scrollY_ - 8,
        std::max(kMargin, clientWidth_ - 8),
        layout.rowsTop - scrollY_ + layout.rows * (TileHeight() + kGap) - kGap + 8};
    FillPanel(device, panel, kSectionPanel);

    DrawHeader(device, sectionIndex);

    const SectionTiles& section = sections_[sectionIndex];

    for (int index = 0; index < layout.itemCount; ++index) {
        const RECT box = TileRect(layout, index);
        const int sectionValue = static_cast<int>(sectionIndex);
        const bool hovered = hoverSection_ == sectionValue && hoverIndex_ == index;
        const bool pressed = pressed_ && pressedSection_ == sectionValue
            && pressedIndex_ == index && !dragging_;

        DrawTile(device, section.tiles[static_cast<std::size_t>(index)], box, hovered, pressed);
    }

    const int sectionValue = static_cast<int>(sectionIndex);
    const RECT plusBox = TileRect(layout, layout.itemCount);
    DrawAddTile(
        device,
        plusBox,
        hoverSection_ == sectionValue && hoverIndex_ == layout.itemCount,
        pressed_ && pressedSection_ == sectionValue && pressedIndex_ == layout.itemCount && !dragging_);
}

void SectionsView::DrawHeader(HDC device, std::size_t sectionIndex)
{
    const SectionLayout& layout = layouts_[sectionIndex];
    RECT header = HeaderRect(layout);
    const bool deletable = deleteMode_ && sections_.size() > 1;

    SetBkMode(device, TRANSPARENT);
    SetTextColor(device, deletable ? kDeleteMark : kHeaderColor);

    HGDIOBJ oldFont = SelectObject(
        device,
        titleFont_ != nullptr ? titleFont_ : GetStockObject(DEFAULT_GUI_FONT));

    RECT textArea = header;
    textArea.right = layout.pencilLeft;
    DrawTextW(
        device,
        sections_[sectionIndex].name.c_str(),
        -1,
        &textArea,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    SelectObject(device, oldFont);

    const RECT pencil = PencilRect(layout);
    DrawPencil(
        device,
        pencil,
        hoverPencil_ == static_cast<int>(sectionIndex) ? kPencilColorHover : kPencilColor);

    if (deletable) {
        const int size = 9;
        int left = layout.pencilLeft + kPencilSize + 10;
        if (left + size > clientWidth_ - kMargin) {
            left = clientWidth_ - kMargin - size;
        }

        const int top = layout.headerTop - scrollY_ + (kHeaderHeight - size) / 2;
        DrawCross(device, left, top, size);
    }
}

void SectionsView::DrawTile(HDC device, const SectionTile& tile, const RECT& box, bool hovered, bool pressed)
{
    DrawBox(device, box, hovered, pressed, deleteMode_, renameMode_);
    if (deleteMode_) {
        DrawDeleteBadge(device, box);
    }

    if (!showLabels_) {
        const int iconLeft = box.left + (TileWidth() - 32) / 2;
        const int iconTop = box.top + (TileHeight() - 32) / 2;
        DrawGlyph(device, tile, iconLeft, iconTop, 32);
        return;
    }

    const int iconLeft = box.left + (TileWidth() - 32) / 2;
    DrawGlyph(device, tile, iconLeft, box.top + 14, 32);

    RECT labelArea{box.left + 6, box.top + 54, box.right - 6, box.bottom - 6};
    SetBkMode(device, TRANSPARENT);
    SetTextColor(device, kLabelColor);
    HGDIOBJ oldFont = SelectObject(device, GetStockObject(DEFAULT_GUI_FONT));
    DrawTextW(
        device,
        tile.label.c_str(),
        -1,
        &labelArea,
        DT_CENTER | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(device, oldFont);
}

void SectionsView::DrawAddTile(HDC device, const RECT& box, bool hovered, bool pressed)
{
    DrawBox(device, box, hovered, pressed, false, false);
    DrawPlus(device, box);
}

void SectionsView::DrawPencil(HDC device, const RECT& box, COLORREF color)
{
    HPEN pen = CreatePen(PS_SOLID, 2, color);
    HGDIOBJ oldPen = SelectObject(device, pen);

    MoveToEx(device, box.left + 1, box.bottom - 2, nullptr);
    LineTo(device, box.right - 2, box.top + 1);

    SelectObject(device, oldPen);
    DeleteObject(pen);

    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ oldBrush = SelectObject(device, brush);

    POINT tip[3] = {
        {box.left + 1, box.bottom - 1},
        {box.left + 1, box.bottom - 6},
        {box.left + 6, box.bottom - 1}};
    Polygon(device, tip, 3);

    SelectObject(device, oldBrush);
    DeleteObject(brush);
}

void SectionsView::DrawDropMarker(HDC device)
{
    if (dropSection_ < 0 || dropSection_ >= static_cast<int>(layouts_.size())) {
        return;
    }

    const SectionLayout& layout = layouts_[static_cast<std::size_t>(dropSection_)];
    const int count = layout.itemCount;

    int left = kMargin;
    int top = layout.rowsTop - scrollY_;

    if (count == 0) {
        left = kMargin;
    } else if (dropIndex_ >= count) {
        const RECT last = TileRect(layout, count - 1);
        left = last.right + kGap / 2;
        top = last.top;
    } else {
        const RECT target = TileRect(layout, dropIndex_);
        left = target.left - kGap / 2;
        top = target.top;
    }

    RECT marker{left - 1, top, left + 2, top + TileHeight()};

    HBRUSH brush = CreateSolidBrush(kDropMark);
    FillRect(device, &marker, brush);
    DeleteObject(brush);
}

void SectionsView::DrawGhost(HDC device)
{
    if (dragSection_ < 0 || dragSection_ >= static_cast<int>(sections_.size())) {
        return;
    }

    const SectionTiles& section = sections_[static_cast<std::size_t>(dragSection_)];
    if (dragIndex_ < 0 || dragIndex_ >= static_cast<int>(section.tiles.size())) {
        return;
    }

    const int size = 44;
    RECT box{
        dragPoint_.x - size / 2,
        dragPoint_.y - size / 2,
        dragPoint_.x + size / 2,
        dragPoint_.y + size / 2};

    HBRUSH fill = CreateSolidBrush(RGB(0xFF, 0xFF, 0xFF));
    FillRect(device, &box, fill);
    DeleteObject(fill);

    HPEN border = CreatePen(PS_SOLID, 1, kTileBorderHover);
    HGDIOBJ oldPen = SelectObject(device, border);
    HGDIOBJ oldBrush = SelectObject(device, GetStockObject(NULL_BRUSH));
    RoundRect(device, box.left, box.top, box.right - 1, box.bottom - 1, 8, 8);
    SelectObject(device, oldBrush);
    SelectObject(device, oldPen);
    DeleteObject(border);

    DrawGlyph(device, section.tiles[static_cast<std::size_t>(dragIndex_)], box.left + 6, box.top + 6, 32);
}

int SectionsView::PanelAt(int x, int y) const
{
    const int left = kMargin - 8;
    const int right = std::max(kMargin, clientWidth_ - 8);
    if (x < left || x > right) {
        return -1;
    }

    for (std::size_t index = 0; index < layouts_.size(); ++index) {
        const SectionLayout& layout = layouts_[index];
        const int top = layout.headerTop - scrollY_ - 8;
        const int bottom = layout.rowsTop - scrollY_ + layout.rows * (TileHeight() + kGap) - kGap + 8;

        if (y >= top && y <= bottom) {
            return static_cast<int>(index);
        }
    }

    return -1;
}

int SectionsView::SectionSlotAt(int y) const
{
    const int count = static_cast<int>(layouts_.size());
    if (count == 0) {
        return 0;
    }

    for (int index = 0; index < count; ++index) {
        const SectionLayout& layout = layouts_[static_cast<std::size_t>(index)];
        const int top = layout.headerTop - scrollY_;
        const int bottom = layout.rowsTop - scrollY_ + layout.rows * (TileHeight() + kGap);

        if (y < top) {
            return index;
        }

        if (y <= bottom) {
            const int middle = top + (bottom - top) / 2;
            return (y < middle) ? index : index + 1;
        }
    }

    return count;
}

void SectionsView::DrawSectionMarker(HDC device)
{
    if (sectionDropSlot_ < 0 || layouts_.empty()) {
        return;
    }

    const int count = static_cast<int>(layouts_.size());
    int y = 0;

    if (sectionDropSlot_ >= count) {
        const SectionLayout& last = layouts_.back();
        y = last.rowsTop - scrollY_ + last.rows * (TileHeight() + kGap) - kGap + 10;
    } else {
        y = layouts_[static_cast<std::size_t>(sectionDropSlot_)].headerTop - scrollY_ - 10;
    }

    RECT marker{kMargin, y - 1, std::max(kMargin, clientWidth_ - kMargin), y + 2};

    HBRUSH brush = CreateSolidBrush(kDropMark);
    FillRect(device, &marker, brush);
    DeleteObject(brush);
}

void SectionsView::DrawSectionGhost(HDC device)
{
    if (sectionDragIndex_ < 0 || sectionDragIndex_ >= static_cast<int>(sections_.size())) {
        return;
    }

    const std::wstring& name = sections_[static_cast<std::size_t>(sectionDragIndex_)].name;

    HGDIOBJ oldFont = SelectObject(
        device,
        titleFont_ != nullptr ? titleFont_ : GetStockObject(DEFAULT_GUI_FONT));

    SIZE textSize{};
    GetTextExtentPoint32W(device, name.c_str(), static_cast<int>(name.size()), &textSize);

    const int width = textSize.cx + 24;
    const int height = 24;
    RECT box{
        dragPoint_.x - width / 2,
        dragPoint_.y - height / 2,
        dragPoint_.x + width / 2,
        dragPoint_.y + height / 2};

    HBRUSH fill = CreateSolidBrush(RGB(0xFF, 0xFF, 0xFF));
    FillRect(device, &box, fill);
    DeleteObject(fill);

    HPEN border = CreatePen(PS_SOLID, 1, kTileBorderHover);
    HGDIOBJ oldPen = SelectObject(device, border);
    HGDIOBJ oldBrush = SelectObject(device, GetStockObject(NULL_BRUSH));
    RoundRect(device, box.left, box.top, box.right - 1, box.bottom - 1, 8, 8);
    SelectObject(device, oldBrush);
    SelectObject(device, oldPen);
    DeleteObject(border);

    SetBkMode(device, TRANSPARENT);
    SetTextColor(device, kHeaderColor);
    DrawTextW(device, name.c_str(), -1, &box, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    SelectObject(device, oldFont);
}

void SectionsView::OnMouseMove(int x, int y)
{
    if (!trackingLeave_) {
        TRACKMOUSEEVENT track{};
        track.cbSize = sizeof(track);
        track.dwFlags = TME_LEAVE;
        track.hwndTrack = window_;
        TrackMouseEvent(&track);
        trackingLeave_ = true;
    }

    if (pressed_) {
        if (!sectionDragging_ && pressedHeader_ >= 0 && !deleteMode_) {
            if (std::abs(x - pressPoint_.x) >= kDragThreshold
                || std::abs(y - pressPoint_.y) >= kDragThreshold) {
                sectionDragging_ = true;
                sectionDragIndex_ = pressedHeader_;
                sectionDropSlot_ = SectionSlotAt(y);
                SetCursor(LoadCursorW(nullptr, IDC_SIZENS));
            }
        }

        if (sectionDragging_) {
            dragPoint_ = POINT{x, y};
            sectionDropSlot_ = SectionSlotAt(y);
            InvalidateRect(window_, nullptr, FALSE);
            return;
        }

        if (!dragging_ && pressedSection_ >= 0 && pressedSection_ < static_cast<int>(layouts_.size())
            && pressedIndex_ >= 0
            && pressedIndex_ < layouts_[static_cast<std::size_t>(pressedSection_)].itemCount) {
            if (std::abs(x - pressPoint_.x) >= kDragThreshold
                || std::abs(y - pressPoint_.y) >= kDragThreshold) {
                dragging_ = true;
                dragSection_ = pressedSection_;
                dragIndex_ = pressedIndex_;
                SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
            }
        }

        if (dragging_) {
            dragPoint_ = POINT{x, y};
            dropSection_ = SectionAt(y);
            dropIndex_ = SlotAt(dropSection_, x, y);
            InvalidateRect(window_, nullptr, FALSE);
        }
        return;
    }

    const TileRef hover = HitTest(x, y);
    const int pencil = PencilAt(x, y);

    if (hover.section != hoverSection_ || hover.index != hoverIndex_ || pencil != hoverPencil_) {
        hoverSection_ = hover.section;
        hoverIndex_ = hover.index;
        hoverPencil_ = pencil;
        InvalidateRect(window_, nullptr, FALSE);
    }
}

void SectionsView::OnLeftButtonDown(int x, int y)
{
    SetFocus(window_);

    pressed_ = true;
    pressPoint_ = POINT{x, y};

    pressedPencil_ = PencilAt(x, y);
    if (pressedPencil_ >= 0) {
        pressedSection_ = -1;
        pressedIndex_ = -1;
    } else {
        pressedHeader_ = HeaderAt(x, y);
        if (pressedHeader_ >= 0) {
            pressedSection_ = -1;
            pressedIndex_ = -1;
        } else {
            const TileRef hit = HitTest(x, y);
            pressedSection_ = hit.section;
            pressedIndex_ = hit.index;

            if (pressedSection_ < 0 && !deleteMode_) {
                const int panel = PanelAt(x, y);
                if (panel >= 0) {
                    pressedHeader_ = panel;
                }
            }
        }
    }

    SetCapture(window_);
    InvalidateRect(window_, nullptr, FALSE);
}

void SectionsView::OnLeftButtonUp(int x, int y)
{
    const bool wasDragging = dragging_;
    const int dragSection = dragSection_;
    const int dragIndex = dragIndex_;
    const int dropSection = dropSection_;
    const int dropIndex = dropIndex_;

    const int pressedSection = pressedSection_;
    const int pressedIndex = pressedIndex_;
    const int pressedPencil = pressedPencil_;
    const int pressedHeader = pressedHeader_;
    const bool wasSectionDragging = sectionDragging_;
    const int sectionFrom = sectionDragIndex_;
    const int sectionSlot = sectionDropSlot_;

    const TileRef hit = HitTest(x, y);
    const int pencil = PencilAt(x, y);
    const int header = HeaderAt(x, y);
    const bool deleting = deleteMode_;
    const bool renaming = renameMode_ && !deleteMode_;
    const bool canDeleteSection = sections_.size() > 1;

    CancelInteraction();

    if (wasSectionDragging) {
        const int count = static_cast<int>(sections_.size());
        if (sectionFrom >= 0 && sectionFrom < count && sectionSlot >= 0 && sectionSlot <= count) {
            if (sectionSlot != sectionFrom && sectionSlot != sectionFrom + 1 && OnSectionMoved) {
                OnSectionMoved(
                    static_cast<std::size_t>(sectionFrom),
                    static_cast<std::size_t>(sectionSlot));
            }
        }
        return;
    }

    if (wasDragging) {
        if (dragSection >= 0 && dropSection >= 0 && dragIndex >= 0 && dropIndex >= 0) {
            if (dragSection != dropSection || dragIndex != dropIndex) {
                if (OnItemMoved) {
                    OnItemMoved(
                        static_cast<std::size_t>(dragSection),
                        static_cast<std::size_t>(dragIndex),
                        static_cast<std::size_t>(dropSection),
                        static_cast<std::size_t>(dropIndex));
                }
            }
        }
        return;
    }

    if (pressedPencil >= 0 && pencil == pressedPencil) {
        if (OnRenameSection) {
            OnRenameSection(static_cast<std::size_t>(pressedPencil));
        }
        return;
    }

    if (deleting && canDeleteSection && pressedHeader >= 0 && header == pressedHeader) {
        if (OnDeleteSection) {
            OnDeleteSection(static_cast<std::size_t>(pressedHeader));
        }
        return;
    }

    if (pressedSection < 0 || hit.section != pressedSection || hit.index != pressedIndex) {
        return;
    }

    const int itemCount = layouts_[static_cast<std::size_t>(pressedSection)].itemCount;

    if (pressedIndex >= itemCount) {
        if (OnAddItem) {
            OnAddItem(static_cast<std::size_t>(pressedSection));
        }
        return;
    }

    if (deleting) {
        if (OnItemDelete) {
            OnItemDelete(
                static_cast<std::size_t>(pressedSection),
                static_cast<std::size_t>(pressedIndex));
        }
    } else if (renaming) {
        if (OnItemRenamed) {
            OnItemRenamed(
                static_cast<std::size_t>(pressedSection),
                static_cast<std::size_t>(pressedIndex));
        }
    } else if (OnItemActivated) {
        OnItemActivated(
            static_cast<std::size_t>(pressedSection),
            static_cast<std::size_t>(pressedIndex));
    }
}

void SectionsView::CancelInteraction()
{
    if (GetCapture() == window_) {
        ReleaseCapture();
    }

    pressed_ = false;
    pressedSection_ = -1;
    pressedIndex_ = -1;
    pressedPencil_ = -1;
    pressedHeader_ = -1;
    sectionDragging_ = false;
    sectionDragIndex_ = -1;
    sectionDropSlot_ = -1;
    dragging_ = false;
    dragSection_ = -1;
    dragIndex_ = -1;
    dropSection_ = -1;
    dropIndex_ = -1;
    InvalidateRect(window_, nullptr, FALSE);
}

LRESULT CALLBACK SectionsView::WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    SectionsView* self = reinterpret_cast<SectionsView*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<SectionsView*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->window_ = window;
    }

    if (self != nullptr) {
        return self->HandleMessage(window, message, wParam, lParam);
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT SectionsView::HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_SIZE:
        clientWidth_ = LOWORD(lParam);
        clientHeight_ = HIWORD(lParam);
        UpdateLayout();
        InvalidateRect(window, nullptr, TRUE);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC device = BeginPaint(window, &paint);
        Paint(device);
        EndPaint(window, &paint);
        return 0;
    }

    case WM_MOUSEMOVE:
        OnMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_MOUSELEAVE:
        trackingLeave_ = false;
        if (hoverSection_ != -1 || hoverPencil_ != -1) {
            hoverSection_ = -1;
            hoverIndex_ = -1;
            hoverPencil_ = -1;
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN:
        OnLeftButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_LBUTTONUP:
        OnLeftButtonUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_CAPTURECHANGED:
        if (pressed_) {
            pressed_ = false;
            pressedSection_ = -1;
            pressedIndex_ = -1;
            pressedPencil_ = -1;
            pressedHeader_ = -1;
            sectionDragging_ = false;
            sectionDragIndex_ = -1;
            sectionDropSlot_ = -1;
            dragging_ = false;
            dragSection_ = -1;
            dragIndex_ = -1;
            dropSection_ = -1;
            dropIndex_ = -1;
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT && dragging_) {
            SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
            return TRUE;
        }
        return DefWindowProcW(window, message, wParam, lParam);

    case WM_VSCROLL: {
        SCROLLINFO info{};
        info.cbSize = sizeof(info);
        info.fMask = SIF_TRACKPOS;
        GetScrollInfo(window, SB_VERT, &info);

        int position = scrollY_;
        switch (LOWORD(wParam)) {
        case SB_LINEUP:
            position -= TileHeight() + kGap;
            break;
        case SB_LINEDOWN:
            position += TileHeight() + kGap;
            break;
        case SB_PAGEUP:
            position -= clientHeight_;
            break;
        case SB_PAGEDOWN:
            position += clientHeight_;
            break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            position = info.nTrackPos;
            break;
        case SB_TOP:
            position = 0;
            break;
        case SB_BOTTOM:
            position = ContentHeight();
            break;
        default:
            return 0;
        }

        ScrollTo(position);
        return 0;
    }

    case WM_MOUSEWHEEL: {
        const int steps = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
        ScrollTo(scrollY_ - steps * (TileHeight() + kGap));
        return 0;
    }

    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}
