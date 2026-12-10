#include "ui/MainWindow.h"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <utility>

#include "core/AppPaths.h"
#include "shell/AddShortcutDialog.h"
#include "shell/FolderPicker.h"
#include "shell/IconLoader.h"
#include "shell/ShortcutLauncher.h"

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardMainWindow";
constexpr wchar_t kWindowTitle[] = L"Dashboard";
constexpr int kAppIconId = 101;

constexpr int kHeaderHeight = 48;
constexpr int kDeleteCheckboxId = 301;

} // namespace

MainWindow::MainWindow(HINSTANCE instance)
    : instance_(instance)
    , shortcutStore_(AppPaths::ShortcutFile())
    , placeStore_(AppPaths::PlaceFile())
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
    windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(kAppIconId));
    windowClass.hIconSm = windowClass.hIcon;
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
        shortcuts_ = shortcutStore_.Load();
        places_ = placeStore_.Load();

        if (!sidebar_.Create(window, instance_)) {
            return -1;
        }
        sidebar_.OnPageSelected = [this](Sidebar::Page page) { ShowPage(page); };

        if (!shortcutsView_.Create(window, instance_, false, L"No shortcuts yet. Click + to add one.")) {
            return -1;
        }
        shortcutsView_.OnAddRequested = [this] { AddShortcut(); };
        shortcutsView_.OnTileActivated = [this](std::size_t index) { OpenShortcut(index); };
        shortcutsView_.OnTileMoved = [this](std::size_t from, std::size_t to) { MoveShortcut(from, to); };
        shortcutsView_.OnDeleteRequested = [this](std::size_t index) { DeleteShortcut(index); };

        if (!placesView_.Create(window, instance_, true, L"No places yet. Click + to add a folder.")) {
            return -1;
        }
        placesView_.OnAddRequested = [this] { AddPlace(); };
        placesView_.OnTileActivated = [this](std::size_t index) { OpenPlace(index); };
        placesView_.OnTileMoved = [this](std::size_t from, std::size_t to) { MovePlace(from, to); };
        placesView_.OnDeleteRequested = [this](std::size_t index) { DeletePlace(index); };

        deleteCheckbox_ = CreateWindowExW(
            0,
            L"BUTTON",
            L"Delete mode",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
            0,
            0,
            0,
            0,
            window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDeleteCheckboxId)),
            instance_,
            nullptr);

        if (deleteCheckbox_ == nullptr) {
            return -1;
        }

        RefreshShortcuts();
        RefreshPlaces();
        ShowPage(Sidebar::Page::Applications);
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == kDeleteCheckboxId && HIWORD(wParam) == BN_CLICKED) {
            deleteMode_ = IsDlgButtonChecked(window, kDeleteCheckboxId) == BST_CHECKED;
            ApplyDeleteMode();
        }
        return 0;

    case WM_SIZE:
        Layout(LOWORD(lParam), HIWORD(lParam));
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

void MainWindow::Layout(int width, int height)
{
    const int sidebarWidth = Sidebar::Width;
    const int contentWidth = std::max(0, width - sidebarWidth);
    const int contentHeight = std::max(0, height - kHeaderHeight);

    if (sidebar_.Handle() != nullptr) {
        MoveWindow(sidebar_.Handle(), 0, 0, sidebarWidth, height, TRUE);
    }
    if (deleteCheckbox_ != nullptr) {
        MoveWindow(deleteCheckbox_, std::max(0, width - 176), 14, 150, 24, TRUE);
    }
    if (shortcutsView_.Handle() != nullptr) {
        MoveWindow(shortcutsView_.Handle(), sidebarWidth, kHeaderHeight, contentWidth, contentHeight, TRUE);
    }
    if (placesView_.Handle() != nullptr) {
        MoveWindow(placesView_.Handle(), sidebarWidth, kHeaderHeight, contentWidth, contentHeight, TRUE);
    }
}

void MainWindow::ShowPage(Sidebar::Page page)
{
    const bool showShortcuts = page == Sidebar::Page::Applications;

    ShowWindow(shortcutsView_.Handle(), showShortcuts ? SW_SHOW : SW_HIDE);
    ShowWindow(placesView_.Handle(), showShortcuts ? SW_HIDE : SW_SHOW);
    sidebar_.SetSelected(page);
}

void MainWindow::ApplyDeleteMode()
{
    shortcutsView_.SetDeleteMode(deleteMode_);
    placesView_.SetDeleteMode(deleteMode_);
}

void MainWindow::AddShortcut()
{
    const std::optional<Shortcut> shortcut = AddShortcutDialog::Show(window_);
    if (!shortcut.has_value()) {
        return;
    }

    shortcuts_.push_back(*shortcut);
    shortcutStore_.Save(shortcuts_);
    RefreshShortcuts();
}

void MainWindow::AddPlace()
{
    const std::optional<std::wstring> folder = FolderPicker::Show(window_);
    if (!folder.has_value()) {
        return;
    }

    const std::filesystem::path path(*folder);

    Shortcut place;
    place.name = path.filename().wstring();
    if (place.name.empty()) {
        place.name = path.wstring();
    }
    place.target = *folder;

    places_.push_back(place);
    placeStore_.Save(places_);
    RefreshPlaces();
}

void MainWindow::OpenShortcut(std::size_t index)
{
    if (index < shortcuts_.size()) {
        ShortcutLauncher::Launch(shortcuts_[index]);
    }
}

void MainWindow::OpenPlace(std::size_t index)
{
    if (index < places_.size()) {
        ShortcutLauncher::OpenFolder(places_[index].target);
    }
}

void MainWindow::MoveShortcut(std::size_t from, std::size_t to)
{
    if (from >= shortcuts_.size() || to >= shortcuts_.size() || from == to) {
        return;
    }

    const Shortcut moved = shortcuts_[from];
    shortcuts_.erase(shortcuts_.begin() + static_cast<std::ptrdiff_t>(from));
    shortcuts_.insert(shortcuts_.begin() + static_cast<std::ptrdiff_t>(to), moved);

    shortcutStore_.Save(shortcuts_);
    RefreshShortcuts();
}

void MainWindow::MovePlace(std::size_t from, std::size_t to)
{
    if (from >= places_.size() || to >= places_.size() || from == to) {
        return;
    }

    const Shortcut moved = places_[from];
    places_.erase(places_.begin() + static_cast<std::ptrdiff_t>(from));
    places_.insert(places_.begin() + static_cast<std::ptrdiff_t>(to), moved);

    placeStore_.Save(places_);
    RefreshPlaces();
}

void MainWindow::DeleteShortcut(std::size_t index)
{
    if (index >= shortcuts_.size()) {
        return;
    }

    shortcuts_.erase(shortcuts_.begin() + static_cast<std::ptrdiff_t>(index));
    shortcutStore_.Save(shortcuts_);
    RefreshShortcuts();
}

void MainWindow::DeletePlace(std::size_t index)
{
    if (index >= places_.size()) {
        return;
    }

    places_.erase(places_.begin() + static_cast<std::ptrdiff_t>(index));
    placeStore_.Save(places_);
    RefreshPlaces();
}

void MainWindow::RefreshShortcuts()
{
    std::vector<Tile> tiles;
    tiles.reserve(shortcuts_.size());

    for (const Shortcut& shortcut : shortcuts_) {
        Tile tile;
        tile.label = shortcut.name;
        tile.icon = IconLoader::Load(shortcut.target);
        tiles.push_back(std::move(tile));
    }

    shortcutsView_.SetTiles(std::move(tiles));
}

void MainWindow::RefreshPlaces()
{
    std::vector<Tile> tiles;
    tiles.reserve(places_.size());

    for (const Shortcut& place : places_) {
        Tile tile;
        tile.label = place.name;
        tile.folderGlyph = true;
        tiles.push_back(std::move(tile));
    }

    placesView_.SetTiles(std::move(tiles));
}
