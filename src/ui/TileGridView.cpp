#include "ui/TileGridView.h"

#include <windowsx.h>

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "shell/IconLoader.h"
#include "ui/NavIcon.h"

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardTileGrid";

constexpr int kIconOnlyWidth = 72;
constexpr int kIconOnlyHeight = 72;
constexpr int kLabelWidth = 120;
constexpr int kLabelHeight = 104;

constexpr int kGap = 12;
constexpr int kMargin = 16;
constexpr int kDragThreshold = 5;

constexpr COLORREF kTileFill = RGB(0xF7, 0xF7, 0xF7);
constexpr COLORREF kTileFillHover = RGB(0xEE, 0xEE, 0xEE);
constexpr COLORREF kTileFillPressed = RGB(0xE0, 0xE0, 0xE0);
constexpr COLORREF kTileBorder = RGB(0xD2, 0xD2, 0xD2);
constexpr COLORREF kTileBorderHover = RGB(0x9A, 0x9A, 0x9A);
constexpr COLORREF kDeleteBorder = RGB(0xD0, 0x4A, 0x4A);
constexpr COLORREF kDeleteMark = RGB(0xC0, 0x30, 0x30);
constexpr COLORREF kDropMark = RGB(0x3B, 0x7D, 0xD0);
constexpr COLORREF kGlyphColor = RGB(0x8A, 0x8A, 0x8A);
constexpr COLORREF kLabelColor = RGB(0x33, 0x33, 0x33);

void DrawBox(HDC device, const RECT& box, bool hovered, bool pressed, bool deleting)
{
    const COLORREF fill = pressed ? kTileFillPressed : (hovered ? kTileFillHover : kTileFill);

    HBRUSH fillBrush = CreateSolidBrush(fill);
    FillRect(device, &box, fillBrush);
    DeleteObject(fillBrush);

    COLORREF borderColor = hovered ? kTileBorderHover : kTileBorder;
    if (deleting) {
        borderColor = kDeleteBorder;
    }

    HPEN border = CreatePen(PS_SOLID, 1, borderColor);
    HGDIOBJ oldPen = SelectObject(device, border);
    HGDIOBJ oldBrush = SelectObject(device, GetStockObject(NULL_BRUSH));
    RoundRect(device, box.left, box.top, box.right - 1, box.bottom - 1, 10, 10);
    SelectObject(device, oldBrush);
    SelectObject(device, oldPen);
    DeleteObject(border);
}

void DrawDeleteBadge(HDC device, const RECT& box)
{
    const int size = 9;
    const int left = box.right - 9 - size;
    const int top = box.top + 9;

    HPEN pen = CreatePen(PS_SOLID, 2, kDeleteMark);
    HGDIOBJ oldPen = SelectObject(device, pen);

    MoveToEx(device, left, top, nullptr);
    LineTo(device, left + size, top + size);
    MoveToEx(device, left + size, top, nullptr);
    LineTo(device, left, top + size);

    SelectObject(device, oldPen);
    DeleteObject(pen);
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

void DrawGlyph(HDC device, const Tile& tile, int left, int top, int size)
{
    if (tile.icon != nullptr) {
        DrawIconEx(device, left, top, tile.icon, size, size, 0, nullptr, DI_NORMAL);
        return;
    }

    RECT area{left, top, left + size, top + size};
    NavIcon::DrawFolder(device, area, kGlyphColor);
}

} // namespace

TileGridView::~TileGridView()
{
    ReleaseTiles();
}

bool TileGridView::Create(HWND parent, HINSTANCE instance, bool showLabels, const std::wstring& emptyHint)
{
    instance_ = instance;
    showLabels_ = showLabels;
    emptyHint_ = emptyHint;

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &TileGridView::WindowProc;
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
        WS_CHILD | WS_VISIBLE | WS_HSCROLL,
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

void TileGridView::SetTiles(std::vector<Tile> tiles)
{
    ReleaseTiles();
    tiles_ = std::move(tiles);
    hoverIndex_ = -1;
    CancelInteraction();
    UpdateScrollBar();
    InvalidateRect(window_, nullptr, TRUE);
}

void TileGridView::SetDeleteMode(bool enabled)
{
    if (deleteMode_ == enabled) {
        return;
    }

    deleteMode_ = enabled;
    InvalidateRect(window_, nullptr, TRUE);
}

void TileGridView::ReleaseTiles()
{
    for (Tile& tile : tiles_) {
        if (tile.icon != nullptr) {
            DestroyIcon(tile.icon);
            tile.icon = nullptr;
        }
    }
    tiles_.clear();
}

int TileGridView::TileWidth() const
{
    return showLabels_ ? kLabelWidth : kIconOnlyWidth;
}

int TileGridView::TileHeight() const
{
    return showLabels_ ? kLabelHeight : kIconOnlyHeight;
}

int TileGridView::TileLeft(int index) const
{
    return kMargin + index * (TileWidth() + kGap) - scrollX_;
}

int TileGridView::ContentWidth() const
{
    return kMargin * 2
        + static_cast<int>(tiles_.size()) * (TileWidth() + kGap)
        + TileWidth();
}

void TileGridView::UpdateScrollBar()
{
    const int contentWidth = ContentWidth();
    const int maxScroll = std::max(0, contentWidth - clientWidth_);
    scrollX_ = std::clamp(scrollX_, 0, maxScroll);

    SCROLLINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    info.nMin = 0;
    info.nMax = std::max(0, contentWidth - 1);
    info.nPage = static_cast<UINT>(std::max(0, clientWidth_));
    info.nPos = scrollX_;
    SetScrollInfo(window_, SB_HORZ, &info, TRUE);
}

void TileGridView::ScrollTo(int position)
{
    const int maxScroll = std::max(0, ContentWidth() - clientWidth_);
    scrollX_ = std::clamp(position, 0, maxScroll);
    UpdateScrollBar();
    InvalidateRect(window_, nullptr, TRUE);
}

int TileGridView::HitTest(int x, int y) const
{
    if (y < kMargin || y >= kMargin + TileHeight()) {
        return -1;
    }

    const int count = static_cast<int>(tiles_.size());
    for (int index = 0; index <= count; ++index) {
        const int left = TileLeft(index);
        if (x >= left && x < left + TileWidth()) {
            return index;
        }
    }

    return -1;
}

int TileGridView::DropIndexAt(int x) const
{
    const int count = static_cast<int>(tiles_.size());
    if (count <= 0) {
        return -1;
    }

    int slot = (x - kMargin + scrollX_) / (TileWidth() + kGap);
    slot = std::clamp(slot, 0, count - 1);
    return slot;
}

void TileGridView::Paint(HDC target)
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

    if (tiles_.empty()) {
        DrawEmptyHint(buffer);
    }

    for (std::size_t index = 0; index < tiles_.size(); ++index) {
        const int position = static_cast<int>(index);
        DrawTile(
            buffer,
            index,
            hoverIndex_ == position,
            pressedIndex_ == position && !dragging_);
    }

    DrawAddTile(
        buffer,
        hoverIndex_ == static_cast<int>(tiles_.size()),
        pressedIndex_ == static_cast<int>(tiles_.size()) && !dragging_);

    if (dragging_) {
        DrawDropMarker(buffer);
        DrawGhost(buffer);
    }

    BitBlt(target, 0, 0, client.right, client.bottom, buffer, 0, 0, SRCCOPY);

    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}

void TileGridView::DrawTile(HDC device, std::size_t index, bool hovered, bool pressed)
{
    const int position = static_cast<int>(index);
    RECT box{
        TileLeft(position),
        kMargin,
        TileLeft(position) + TileWidth(),
        kMargin + TileHeight()};

    DrawBox(device, box, hovered, pressed, deleteMode_);
    if (deleteMode_) {
        DrawDeleteBadge(device, box);
    }

    const Tile& tile = tiles_[index];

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

void TileGridView::DrawAddTile(HDC device, bool hovered, bool pressed)
{
    RECT box{
        TileLeft(static_cast<int>(tiles_.size())),
        kMargin,
        TileLeft(static_cast<int>(tiles_.size())) + TileWidth(),
        kMargin + TileHeight()};

    DrawBox(device, box, hovered, pressed, false);
    DrawPlus(device, box);
}

void TileGridView::DrawDropMarker(HDC device)
{
    if (dropIndex_ < 0) {
        return;
    }

    const int left = TileLeft(dropIndex_) - kGap / 2;
    RECT marker{left - 1, kMargin, left + 2, kMargin + TileHeight()};

    HBRUSH brush = CreateSolidBrush(kDropMark);
    FillRect(device, &marker, brush);
    DeleteObject(brush);
}

void TileGridView::DrawGhost(HDC device)
{
    if (dragIndex_ < 0 || static_cast<std::size_t>(dragIndex_) >= tiles_.size()) {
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

    DrawGlyph(device, tiles_[static_cast<std::size_t>(dragIndex_)], box.left + 6, box.top + 6, 32);
}

void TileGridView::DrawEmptyHint(HDC device)
{
    if (emptyHint_.empty()) {
        return;
    }

    RECT area{};
    GetClientRect(window_, &area);

    SetBkMode(device, TRANSPARENT);
    SetTextColor(device, GetSysColor(COLOR_GRAYTEXT));
    DrawTextW(device, emptyHint_.c_str(), -1, &area, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void TileGridView::OnMouseMove(int x, int y)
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
        if (!dragging_ && pressedIndex_ >= 0 && pressedIndex_ < static_cast<int>(tiles_.size())) {
            if (std::abs(x - pressPoint_.x) >= kDragThreshold) {
                dragging_ = true;
                dragIndex_ = pressedIndex_;
                dropIndex_ = pressedIndex_;
                SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
            }
        }

        if (dragging_) {
            dragPoint_ = POINT{x, y};
            const int target = DropIndexAt(x);
            dropIndex_ = target;
            InvalidateRect(window_, nullptr, FALSE);
        }
        return;
    }

    const int hover = HitTest(x, y);
    if (hover != hoverIndex_) {
        hoverIndex_ = hover;
        InvalidateRect(window_, nullptr, FALSE);
    }
}

void TileGridView::OnLeftButtonDown(int x, int y)
{
    SetFocus(window_);
    pressed_ = true;
    pressedIndex_ = HitTest(x, y);
    pressPoint_ = POINT{x, y};
    dragPoint_ = pressPoint_;
    SetCapture(window_);
    InvalidateRect(window_, nullptr, FALSE);
}

void TileGridView::OnLeftButtonUp(int x, int y)
{
    const bool wasDragging = dragging_;
    const int dragFrom = dragIndex_;
    const int dropAt = dropIndex_;
    const int pressed = pressedIndex_;
    const int hit = HitTest(x, y);
    const bool deleting = deleteMode_;

    CancelInteraction();

    if (wasDragging) {
        if (dragFrom >= 0 && dropAt >= 0 && dropAt != dragFrom && OnTileMoved) {
            OnTileMoved(static_cast<std::size_t>(dragFrom), static_cast<std::size_t>(dropAt));
        }
        return;
    }

    if (pressed < 0 || hit != pressed) {
        return;
    }

    if (pressed < static_cast<int>(tiles_.size())) {
        const std::size_t index = static_cast<std::size_t>(pressed);
        if (deleting) {
            if (OnDeleteRequested) {
                OnDeleteRequested(index);
            }
        } else if (OnTileActivated) {
            OnTileActivated(index);
        }
        return;
    }

    if (OnAddRequested) {
        OnAddRequested();
    }
}

void TileGridView::CancelInteraction()
{
    if (GetCapture() == window_) {
        ReleaseCapture();
    }

    pressed_ = false;
    pressedIndex_ = -1;
    dragging_ = false;
    dragIndex_ = -1;
    dropIndex_ = -1;
    InvalidateRect(window_, nullptr, FALSE);
}

LRESULT CALLBACK TileGridView::WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    TileGridView* self = reinterpret_cast<TileGridView*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<TileGridView*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->window_ = window;
    }

    if (self != nullptr) {
        return self->HandleMessage(window, message, wParam, lParam);
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT TileGridView::HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_SIZE:
        clientWidth_ = LOWORD(lParam);
        clientHeight_ = HIWORD(lParam);
        UpdateScrollBar();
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
        if (hoverIndex_ != -1) {
            hoverIndex_ = -1;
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
            pressedIndex_ = -1;
            dragging_ = false;
            dragIndex_ = -1;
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

    case WM_HSCROLL: {
        SCROLLINFO info{};
        info.cbSize = sizeof(info);
        info.fMask = SIF_TRACKPOS;
        GetScrollInfo(window, SB_HORZ, &info);

        int position = scrollX_;
        switch (LOWORD(wParam)) {
        case SB_LINELEFT:
            position -= kGap;
            break;
        case SB_LINERIGHT:
            position += kGap;
            break;
        case SB_PAGELEFT:
            position -= clientWidth_;
            break;
        case SB_PAGERIGHT:
            position += clientWidth_;
            break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            position = info.nTrackPos;
            break;
        case SB_LEFT:
            position = 0;
            break;
        case SB_RIGHT:
            position = ContentWidth();
            break;
        default:
            return 0;
        }

        ScrollTo(position);
        return 0;
    }

    case WM_MOUSEWHEEL: {
        const int steps = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
        ScrollTo(scrollX_ - steps * (TileWidth() + kGap));
        return 0;
    }

    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}
