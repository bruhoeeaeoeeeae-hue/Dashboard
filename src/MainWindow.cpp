#include "MainWindow.h"

#include <optional>

#include "AddShortcutDialog.h"
#include "ShortcutLauncher.h"

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardMainWindow";
constexpr wchar_t kWindowTitle[] = L"Dashboard";

} // namespace

MainWindow::MainWindow(HINSTANCE instance)
    : instance_(instance)
{
}

bool MainWindow::RegisterClass(HINSTANCE instance)
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &MainWindow::WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = kWindowClass;

    return RegisterClassExW(&windowClass) != 0;
}

int MainWindow::RunMessageLoop()
{
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}

bool MainWindow::Create(int showCommand)
{
    window_ = CreateWindowExW(
        0,
        kWindowClass,
        kWindowTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1100,
        720,
        nullptr,
        nullptr,
        instance_,
        this);

    if (window_ == nullptr) {
        return false;
    }

    ShowWindow(window_, showCommand);
    UpdateWindow(window_);
    return true;
}

LRESULT CALLBACK MainWindow::WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    MainWindow* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->window_ = window;
    }

    if (self != nullptr) {
        return self->HandleMessage(window, message, wParam, lParam);
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CREATE: {
        shortcuts_ = store_.Load();

        if (!listView_.Create(window, instance_)) {
            return -1;
        }

        listView_.OnAddRequested = [this] { AddShortcut(); };
        listView_.OnShortcutActivated = [this](std::size_t index) { OpenShortcut(index); };

        RefreshList();
        return 0;
    }

    case WM_SIZE:
        if (listView_.Handle() != nullptr) {
            MoveWindow(listView_.Handle(), 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

void MainWindow::AddShortcut()
{
    const std::optional<Shortcut> shortcut = AddShortcutDialog::Show(window_);
    if (!shortcut.has_value()) {
        return;
    }

    shortcuts_.push_back(*shortcut);
    store_.Save(shortcuts_);
    RefreshList();
}

void MainWindow::OpenShortcut(std::size_t index)
{
    if (index < shortcuts_.size()) {
        ShortcutLauncher::Launch(shortcuts_[index]);
    }
}

void MainWindow::RefreshList()
{
    listView_.SetItems(shortcuts_);
}
