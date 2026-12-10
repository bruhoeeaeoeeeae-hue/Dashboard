#include "ShortcutListView.h"

#include <windowsx.h>

#include <algorithm>
#include <utility>

#include "IconLoader.h"

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardShortcutList";
constexpr wchar_t kEmptyText[] = L"No shortcuts yet. Click + to add one.";

constexpr int kTileWidth = 72;
constexpr int kTileHeight = 72;
constexpr int kGap = 12;
constexpr int kMargin = 16;
constexpr int kAddButtonWidth = 72;

constexpr int kAddButtonId = 1;
constexpr int kFirstTileId = 100;

} // namespace

bool ShortcutListView::Create(HWND parent, HINSTANCE instance)
{
    instance_ = instance;

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &ShortcutListView::WindowProc;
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
        L"+",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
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

void ShortcutListView::SetItems(const std::vector<Shortcut>& shortcuts)
{
    itemCount_ = shortcuts.size();
    RebuildTiles(shortcuts);
    UpdateScrollBar();
    LayoutTiles();
    InvalidateRect(window_, nullptr, TRUE);
}

void ShortcutListView::Resize(int width, int height)
{
    clientWidth_ = width;
    clientHeight_ = height;
    UpdateScrollBar();
    LayoutTiles();
}

void ShortcutListView::RebuildTiles(const std::vector<Shortcut>& shortcuts)
{
    for (HWND tile : tiles_) {
        DestroyWindow(tile);
    }
    tiles_.clear();

    for (HICON icon : icons_) {
        if (icon != nullptr) {
            DestroyIcon(icon);
        }
    }
    icons_.clear();

    for (std::size_t index = 0; index < shortcuts.size(); ++index) {
        const int id = kFirstTileId + static_cast<int>(index);
        HWND tile = CreateWindowExW(
            0,
            L"BUTTON",
            nullptr,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_ICON | BS_PUSHBUTTON,
            0,
            0,
            0,
            0,
            window_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            instance_,
            nullptr);

        if (tile == nullptr) {
            continue;
        }

        HICON icon = IconLoader::Load(shortcuts[index].target);
        if (icon != nullptr) {
            SendMessageW(tile, BM_SETIMAGE, IMAGE_ICON, reinterpret_cast<LPARAM>(icon));
        }

        tiles_.push_back(tile);
        icons_.push_back(icon);
    }
}

void ShortcutListView::LayoutTiles()
{
    if (window_ == nullptr) {
        return;
    }

    int x = kMargin - scrollX_;
    for (HWND tile : tiles_) {
        MoveWindow(tile, x, kMargin, kTileWidth, kTileHeight, TRUE);
        x += kTileWidth + kGap;
    }

    if (addButton_ != nullptr) {
        MoveWindow(addButton_, x, kMargin, kAddButtonWidth, kTileHeight, TRUE);
    }
}

int ShortcutListView::ContentWidth() const
{
    return kMargin * 2
        + static_cast<int>(itemCount_) * (kTileWidth + kGap)
        + kAddButtonWidth;
}

void ShortcutListView::UpdateScrollBar()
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

void ShortcutListView::ScrollTo(int position)
{
    const int maxScroll = std::max(0, ContentWidth() - clientWidth_);
    scrollX_ = std::clamp(position, 0, maxScroll);
    UpdateScrollBar();
    LayoutTiles();
}

LRESULT CALLBACK ShortcutListView::WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    ShortcutListView* self = reinterpret_cast<ShortcutListView*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<ShortcutListView*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->window_ = window;
    }

    if (self != nullptr) {
        return self->HandleMessage(window, message, wParam, lParam);
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT ShortcutListView::HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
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
        if (index >= 0 && static_cast<std::size_t>(index) < itemCount_ && OnShortcutActivated) {
            OnShortcutActivated(static_cast<std::size_t>(index));
        }
        return 0;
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
        ScrollTo(scrollX_ - steps * (kTileWidth + kGap));
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC device = BeginPaint(window, &paint);

        if (itemCount_ == 0) {
            RECT area{};
            GetClientRect(window, &area);
            area.top += 32;

            SetBkMode(device, TRANSPARENT);
            SetTextColor(device, GetSysColor(COLOR_GRAYTEXT));
            DrawTextW(device, kEmptyText, -1, &area, DT_CENTER | DT_TOP | DT_SINGLELINE);
        }

        EndPaint(window, &paint);
        return 0;
    }

    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}
