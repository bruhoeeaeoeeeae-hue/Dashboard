#include "TileGridView.h"

#include <windowsx.h>

#include <algorithm>
#include <utility>

#include "IconLoader.h"
#include "NavIcon.h"

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardTileGrid";
constexpr wchar_t kAddButtonText[] = L"+";

constexpr int kIconOnlyWidth = 72;
constexpr int kIconOnlyHeight = 72;
constexpr int kLabelWidth = 120;
constexpr int kLabelHeight = 104;

constexpr int kGap = 12;
constexpr int kMargin = 16;

constexpr int kAddButtonId = 1;
constexpr int kFirstTileId = 100;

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
        WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_CLIPCHILDREN,
        0,
        0,
        0,
        0,
        parent,
        nullptr,
        instance,
        this);

    if (window_ == nullptr) {
        return false;
    }

    addButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        kAddButtonText,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0,
        0,
        0,
        0,
        window_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAddButtonId)),
        instance,
        nullptr);

    return addButton_ != nullptr;
}

void TileGridView::SetTiles(std::vector<Tile> tiles)
{
    ReleaseTiles();
    tiles_ = std::move(tiles);

    RebuildButtons();
    UpdateScrollBar();
    LayoutButtons();
    InvalidateRect(window_, nullptr, TRUE);
}

void TileGridView::Resize(int width, int height)
{
    clientWidth_ = width;
    clientHeight_ = height;
    UpdateScrollBar();
    LayoutButtons();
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

void TileGridView::RebuildButtons()
{
    for (HWND button : buttons_) {
        DestroyWindow(button);
    }
    buttons_.clear();

    for (std::size_t index = 0; index < tiles_.size(); ++index) {
        const int id = kFirstTileId + static_cast<int>(index);
        HWND button = CreateWindowExW(
            0,
            L"BUTTON",
            nullptr,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0,
            0,
            0,
            0,
            window_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            instance_,
            nullptr);

        if (button != nullptr) {
            buttons_.push_back(button);
        }
    }
}

void TileGridView::LayoutButtons()
{
    if (window_ == nullptr) {
        return;
    }

    int x = kMargin - scrollX_;
    for (HWND button : buttons_) {
        MoveWindow(button, x, kMargin, TileWidth(), TileHeight(), TRUE);
        x += TileWidth() + kGap;
    }

    if (addButton_ != nullptr) {
        MoveWindow(addButton_, x, kMargin, TileWidth(), TileHeight(), TRUE);
    }
}

int TileGridView::TileWidth() const
{
    return showLabels_ ? kLabelWidth : kIconOnlyWidth;
}

int TileGridView::TileHeight() const
{
    return showLabels_ ? kLabelHeight : kIconOnlyHeight;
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
    LayoutButtons();
}

void TileGridView::DrawTile(const DRAWITEMSTRUCT& item) const
{
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    HBRUSH background = CreateSolidBrush(pressed ? RGB(0xE6, 0xE6, 0xE6) : RGB(0xF7, 0xF7, 0xF7));
    FillRect(item.hDC, &item.rcItem, background);
    DeleteObject(background);

    HPEN border = CreatePen(PS_SOLID, 1, RGB(0xD2, 0xD2, 0xD2));
    HGDIOBJ oldPen = SelectObject(item.hDC, border);
    HGDIOBJ oldBrush = SelectObject(item.hDC, GetStockObject(NULL_BRUSH));
    RoundRect(
        item.hDC,
        item.rcItem.left,
        item.rcItem.top,
        item.rcItem.right - 1,
        item.rcItem.bottom - 1,
        10,
        10);
    SelectObject(item.hDC, oldBrush);
    SelectObject(item.hDC, oldPen);
    DeleteObject(border);

    const int width = item.rcItem.right - item.rcItem.left;
    const int height = item.rcItem.bottom - item.rcItem.top;

    if (item.CtlID == kAddButtonId) {
        const int arm = width / 6;
        const int centerX = item.rcItem.left + width / 2;
        const int centerY = item.rcItem.top + height / 2;

        HBRUSH plusBrush = CreateSolidBrush(RGB(0x60, 0x60, 0x60));

        RECT horizontal{centerX - arm, centerY - 1, centerX + arm, centerY + 2};
        FillRect(item.hDC, &horizontal, plusBrush);

        RECT vertical{centerX - 1, centerY - arm, centerX + 2, centerY + arm};
        FillRect(item.hDC, &vertical, plusBrush);

        DeleteObject(plusBrush);
        return;
    }

    const std::size_t index = static_cast<std::size_t>(item.CtlID - kFirstTileId);
    if (index >= tiles_.size()) {
        return;
    }

    const Tile& tile = tiles_[index];
    const COLORREF glyphColor = RGB(0x8A, 0x8A, 0x8A);

    if (!showLabels_) {
        const int iconX = item.rcItem.left + (width - 32) / 2;
        const int iconY = item.rcItem.top + (height - 32) / 2;

        if (tile.icon != nullptr) {
            DrawIconEx(item.hDC, iconX, iconY, tile.icon, 32, 32, 0, nullptr, DI_NORMAL);
        } else {
            RECT glyphArea{iconX, iconY, iconX + 32, iconY + 32};
            NavIcon::DrawFolder(item.hDC, glyphArea, glyphColor);
        }
        return;
    }

    RECT iconArea{item.rcItem.left, item.rcItem.top + 14, item.rcItem.right, item.rcItem.top + 46};
    if (tile.icon != nullptr) {
        const int iconX = iconArea.left + (width - 32) / 2;
        DrawIconEx(item.hDC, iconX, iconArea.top, tile.icon, 32, 32, 0, nullptr, DI_NORMAL);
    } else {
        RECT glyphArea{iconArea.left + (width - 40) / 2, iconArea.top, iconArea.left + (width + 40) / 2, iconArea.top + 32};
        NavIcon::DrawFolder(item.hDC, glyphArea, glyphColor);
    }

    RECT labelArea{item.rcItem.left + 6, item.rcItem.top + 54, item.rcItem.right - 6, item.rcItem.bottom - 6};
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, RGB(0x33, 0x33, 0x33));
    HGDIOBJ oldFont = SelectObject(item.hDC, GetStockObject(DEFAULT_GUI_FONT));
    DrawTextW(
        item.hDC,
        tile.label.c_str(),
        -1,
        &labelArea,
        DT_CENTER | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(item.hDC, oldFont);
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
        Resize(LOWORD(lParam), HIWORD(lParam));
        return 0;

    case WM_COMMAND: {
        if (HIWORD(wParam) != BN_CLICKED) {
            return 0;
        }

        const int id = LOWORD(wParam);
        if (id == kAddButtonId) {
            if (OnAddRequested) {
                OnAddRequested();
            }
            return 0;
        }

        const int index = id - kFirstTileId;
        if (index >= 0 && static_cast<std::size_t>(index) < tiles_.size() && OnTileActivated) {
            OnTileActivated(static_cast<std::size_t>(index));
        }
        return 0;
    }

    case WM_DRAWITEM: {
        const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (item != nullptr) {
            DrawTile(*item);
        }
        return TRUE;
    }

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

    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC device = BeginPaint(window, &paint);

        if (tiles_.empty() && !emptyHint_.empty()) {
            RECT area{};
            GetClientRect(window, &area);

            SetBkMode(device, TRANSPARENT);
            SetTextColor(device, GetSysColor(COLOR_GRAYTEXT));
            DrawTextW(device, emptyHint_.c_str(), -1, &area, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        EndPaint(window, &paint);
        return 0;
    }

    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}
