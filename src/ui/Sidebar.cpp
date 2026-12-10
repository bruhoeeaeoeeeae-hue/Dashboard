#include "ui/Sidebar.h"

#include "ui/NavIcon.h"

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardSidebar";

constexpr int kApplicationsButtonId = 201;
constexpr int kPlacesButtonId = 202;

constexpr int kButtonSize = 44;
constexpr int kButtonTop = 16;
constexpr int kButtonGap = 8;

} // namespace

bool Sidebar::Create(HWND parent, HINSTANCE instance)
{
    instance_ = instance;

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &Sidebar::WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    windowClass.lpszClassName = kWindowClass;

    if (RegisterClassExW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    window_ = CreateWindowExW(
        0,
        kWindowClass,
        nullptr,
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
        0,
        0,
        Width,
        0,
        parent,
        nullptr,
        instance,
        this);

    if (window_ == nullptr) {
        return false;
    }

    applicationsButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        nullptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0,
        0,
        0,
        0,
        window_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kApplicationsButtonId)),
        instance,
        nullptr);

    placesButton_ = CreateWindowExW(
        0,
        L"BUTTON",
        nullptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0,
        0,
        0,
        0,
        window_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPlacesButtonId)),
        instance,
        nullptr);

    return applicationsButton_ != nullptr && placesButton_ != nullptr;
}

void Sidebar::SetSelected(Page page)
{
    selected_ = page;

    if (applicationsButton_ != nullptr) {
        InvalidateRect(applicationsButton_, nullptr, TRUE);
    }
    if (placesButton_ != nullptr) {
        InvalidateRect(placesButton_, nullptr, TRUE);
    }
}

void Sidebar::DrawButton(const DRAWITEMSTRUCT& item) const
{
    const bool selected = (item.CtlID == kApplicationsButtonId && selected_ == Page::Applications)
        || (item.CtlID == kPlacesButtonId && selected_ == Page::Places);

    HBRUSH background = CreateSolidBrush(
        selected ? GetSysColor(COLOR_BTNSHADOW) : GetSysColor(COLOR_BTNFACE));
    FillRect(item.hDC, &item.rcItem, background);
    DeleteObject(background);

    const COLORREF iconColor = selected ? GetSysColor(COLOR_WINDOWTEXT) : GetSysColor(COLOR_GRAYTEXT);

    RECT iconArea = item.rcItem;
    InflateRect(&iconArea, -12, -12);

    if (item.CtlID == kApplicationsButtonId) {
        NavIcon::DrawApplications(item.hDC, iconArea, iconColor);
    } else if (item.CtlID == kPlacesButtonId) {
        NavIcon::DrawFolder(item.hDC, iconArea, iconColor);
    }
}

LRESULT CALLBACK Sidebar::WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    Sidebar* self = reinterpret_cast<Sidebar*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<Sidebar*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->window_ = window;
    }

    if (self != nullptr) {
        return self->HandleMessage(window, message, wParam, lParam);
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT Sidebar::HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_SIZE:
        MoveWindow(applicationsButton_, (Width - kButtonSize) / 2, kButtonTop, kButtonSize, kButtonSize, TRUE);
        MoveWindow(placesButton_, (Width - kButtonSize) / 2, kButtonTop + kButtonSize + kButtonGap, kButtonSize, kButtonSize, TRUE);
        return 0;

    case WM_DRAWITEM: {
        const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (item != nullptr) {
            DrawButton(*item);
        }
        return TRUE;
    }

    case WM_COMMAND: {
        if (HIWORD(wParam) != BN_CLICKED) {
            return 0;
        }

        const int id = LOWORD(wParam);
        if (id == kApplicationsButtonId) {
            SetSelected(Page::Applications);
            if (OnPageSelected) {
                OnPageSelected(Page::Applications);
            }
        } else if (id == kPlacesButtonId) {
            SetSelected(Page::Places);
            if (OnPageSelected) {
                OnPageSelected(Page::Places);
            }
        }
        return 0;
    }

    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}
