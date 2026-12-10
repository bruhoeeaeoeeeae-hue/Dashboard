#include "ui/MainWindow.h"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>

#include "core/AppPaths.h"
#include "core/TextUtil.h"
#include "shell/AddShortcutDialog.h"
#include "shell/FolderPicker.h"
#include "shell/IconLoader.h"
#include "shell/ShortcutLauncher.h"
#include "shell/TaskbarPins.h"
#include "ui/TextPrompt.h"

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardMainWindow";
constexpr wchar_t kWindowTitle[] = L"Dashboard";
constexpr int kAppIconId = 101;

constexpr int kHeaderHeight = 48;
constexpr int kDeleteCheckboxId = 301;
constexpr int kNewSectionButtonId = 302;
constexpr int kImportButtonId = 303;
constexpr int kRenameCheckboxId = 304;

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
        shortcutSections_ = shortcutStore_.Load();
        placeSections_ = placeStore_.Load();

        if (!sidebar_.Create(window, instance_)) {
            return -1;
        }
        sidebar_.OnPageSelected = [this](Sidebar::Page page) { ShowPage(page); };

        if (!shortcutsView_.Create(window, instance_, false)) {
            return -1;
        }
        shortcutsView_.OnAddItem = [this](std::size_t section) {
            AddItem(Sidebar::Page::Applications, section);
        };
        shortcutsView_.OnItemActivated = [this](std::size_t section, std::size_t index) {
            OpenItem(Sidebar::Page::Applications, section, index);
        };
        shortcutsView_.OnItemDelete = [this](std::size_t section, std::size_t index) {
            DeleteItem(Sidebar::Page::Applications, section, index);
        };
        shortcutsView_.OnItemMoved = [this](std::size_t fromSection, std::size_t fromIndex, std::size_t toSection, std::size_t toIndex) {
            MoveItem(Sidebar::Page::Applications, fromSection, fromIndex, toSection, toIndex);
        };
        shortcutsView_.OnRenameSection = [this](std::size_t section) {
            RenameSection(Sidebar::Page::Applications, section);
        };
        shortcutsView_.OnDeleteSection = [this](std::size_t section) {
            DeleteSection(Sidebar::Page::Applications, section);
        };
        shortcutsView_.OnSectionMoved = [this](std::size_t from, std::size_t slot) {
            MoveSection(Sidebar::Page::Applications, from, slot);
        };

        if (!placesView_.Create(window, instance_, true)) {
            return -1;
        }
        placesView_.OnAddItem = [this](std::size_t section) {
            AddItem(Sidebar::Page::Places, section);
        };
        placesView_.OnItemActivated = [this](std::size_t section, std::size_t index) {
            OpenItem(Sidebar::Page::Places, section, index);
        };
        placesView_.OnItemDelete = [this](std::size_t section, std::size_t index) {
            DeleteItem(Sidebar::Page::Places, section, index);
        };
        placesView_.OnItemMoved = [this](std::size_t fromSection, std::size_t fromIndex, std::size_t toSection, std::size_t toIndex) {
            MoveItem(Sidebar::Page::Places, fromSection, fromIndex, toSection, toIndex);
        };
        placesView_.OnRenameSection = [this](std::size_t section) {
            RenameSection(Sidebar::Page::Places, section);
        };
        placesView_.OnDeleteSection = [this](std::size_t section) {
            DeleteSection(Sidebar::Page::Places, section);
        };
        placesView_.OnSectionMoved = [this](std::size_t from, std::size_t slot) {
            MoveSection(Sidebar::Page::Places, from, slot);
        };
        placesView_.OnItemRenamed = [this](std::size_t section, std::size_t index) {
            RenameItem(Sidebar::Page::Places, section, index);
        };

        importButton_ = CreateWindowExW(
            0,
            L"BUTTON",
            L"Import taskbar",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            0,
            0,
            0,
            0,
            window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kImportButtonId)),
            instance_,
            nullptr);

        newSectionButton_ = CreateWindowExW(
            0,
            L"BUTTON",
            L"New section",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            0,
            0,
            0,
            0,
            window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kNewSectionButtonId)),
            instance_,
            nullptr);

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

        renameCheckbox_ = CreateWindowExW(
            0,
            L"BUTTON",
            L"Rename mode",
            WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
            0,
            0,
            0,
            0,
            window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRenameCheckboxId)),
            instance_,
            nullptr);

        if (newSectionButton_ == nullptr || deleteCheckbox_ == nullptr || importButton_ == nullptr
            || renameCheckbox_ == nullptr) {
            return -1;
        }

        Refresh(Sidebar::Page::Applications);
        Refresh(Sidebar::Page::Places);
        ShowPage(Sidebar::Page::Applications);
        return 0;
    }

    case WM_COMMAND: {
        const int id = LOWORD(wParam);
        if (id == kDeleteCheckboxId && HIWORD(wParam) == BN_CLICKED) {
            deleteMode_ = IsDlgButtonChecked(window, kDeleteCheckboxId) == BST_CHECKED;
            if (deleteMode_) {
                renameMode_ = false;
                CheckDlgButton(window, kRenameCheckboxId, BST_UNCHECKED);
            }
            ApplyModes();
        } else if (id == kRenameCheckboxId && HIWORD(wParam) == BN_CLICKED) {
            renameMode_ = IsDlgButtonChecked(window, kRenameCheckboxId) == BST_CHECKED;
            if (renameMode_) {
                deleteMode_ = false;
                CheckDlgButton(window, kDeleteCheckboxId, BST_UNCHECKED);
            }
            ApplyModes();
        } else if (id == kNewSectionButtonId && HIWORD(wParam) == BN_CLICKED) {
            AddSection(activePage_);
        } else if (id == kImportButtonId && HIWORD(wParam) == BN_CLICKED) {
            ImportTaskbar();
        }
        return 0;
    }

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

    const int right = std::max(0, width - 24);
    int x = right;

    if (deleteCheckbox_ != nullptr && IsWindowVisible(deleteCheckbox_)) {
        x -= 150;
        MoveWindow(deleteCheckbox_, x, 14, 150, 24, TRUE);
        x -= 12;
    }
    if (renameCheckbox_ != nullptr && IsWindowVisible(renameCheckbox_)) {
        x -= 130;
        MoveWindow(renameCheckbox_, x, 14, 130, 24, TRUE);
        x -= 12;
    }
    if (newSectionButton_ != nullptr && IsWindowVisible(newSectionButton_)) {
        x -= 110;
        MoveWindow(newSectionButton_, x, 12, 110, 28, TRUE);
        x -= 12;
    }
    if (importButton_ != nullptr && IsWindowVisible(importButton_)) {
        x -= 120;
        MoveWindow(importButton_, x, 12, 120, 28, TRUE);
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
    activePage_ = page;
    const bool showShortcuts = page == Sidebar::Page::Applications;

    ShowWindow(shortcutsView_.Handle(), showShortcuts ? SW_SHOW : SW_HIDE);
    ShowWindow(placesView_.Handle(), showShortcuts ? SW_HIDE : SW_SHOW);
    if (importButton_ != nullptr) {
        ShowWindow(importButton_, showShortcuts ? SW_SHOW : SW_HIDE);
    }
    if (renameCheckbox_ != nullptr) {
        ShowWindow(renameCheckbox_, showShortcuts ? SW_HIDE : SW_SHOW);
    }

    if (showShortcuts && renameMode_) {
        renameMode_ = false;
        CheckDlgButton(window_, kRenameCheckboxId, BST_UNCHECKED);
        ApplyModes();
    }

    RECT client{};
    GetClientRect(window_, &client);
    Layout(client.right, client.bottom);

    sidebar_.SetSelected(page);
}

void MainWindow::ApplyModes()
{
    shortcutsView_.SetDeleteMode(deleteMode_);
    placesView_.SetDeleteMode(deleteMode_);
    placesView_.SetRenameMode(renameMode_);
}

std::vector<Section>& MainWindow::Sections(Sidebar::Page page)
{
    return page == Sidebar::Page::Applications ? shortcutSections_ : placeSections_;
}

SectionStore& MainWindow::Store(Sidebar::Page page)
{
    return page == Sidebar::Page::Applications ? shortcutStore_ : placeStore_;
}

void MainWindow::Save(Sidebar::Page page)
{
    Store(page).Save(Sections(page));
}

void MainWindow::Refresh(Sidebar::Page page)
{
    if (page == Sidebar::Page::Applications) {
        shortcutsView_.SetSections(BuildTiles(shortcutSections_, false));
    } else {
        placesView_.SetSections(BuildTiles(placeSections_, true));
    }
}

std::vector<SectionTiles> MainWindow::BuildTiles(const std::vector<Section>& sections, bool folders) const
{
    std::vector<SectionTiles> result;
    result.reserve(sections.size());

    for (const Section& section : sections) {
        SectionTiles tiles;
        tiles.name = section.name;
        tiles.tiles.reserve(section.items.size());

        for (const Shortcut& item : section.items) {
            SectionTile tile;
            tile.label = item.name;

            if (folders) {
                tile.folderGlyph = true;
            } else {
                tile.icon = IconLoader::Load(item.target);
            }

            tiles.tiles.push_back(std::move(tile));
        }

        result.push_back(std::move(tiles));
    }

    return result;
}

void MainWindow::AddItem(Sidebar::Page page, std::size_t sectionIndex)
{
    std::vector<Section>& sections = Sections(page);
    if (sectionIndex >= sections.size()) {
        return;
    }

    if (page == Sidebar::Page::Applications) {
        const std::optional<Shortcut> shortcut = AddShortcutDialog::Show(window_);
        if (!shortcut.has_value()) {
            return;
        }

        sections[sectionIndex].items.push_back(*shortcut);
    } else {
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

        sections[sectionIndex].items.push_back(place);
    }

    Save(page);
    Refresh(page);
}

void MainWindow::OpenItem(Sidebar::Page page, std::size_t sectionIndex, std::size_t index)
{
    std::vector<Section>& sections = Sections(page);
    if (sectionIndex >= sections.size()) {
        return;
    }

    std::vector<Shortcut>& items = sections[sectionIndex].items;
    if (index >= items.size()) {
        return;
    }

    if (page == Sidebar::Page::Applications) {
        ShortcutLauncher::Launch(items[index]);
    } else {
        ShortcutLauncher::OpenFolder(items[index].target);
    }
}

void MainWindow::DeleteItem(Sidebar::Page page, std::size_t sectionIndex, std::size_t index)
{
    std::vector<Section>& sections = Sections(page);
    if (sectionIndex >= sections.size()) {
        return;
    }

    std::vector<Shortcut>& items = sections[sectionIndex].items;
    if (index >= items.size()) {
        return;
    }

    items.erase(items.begin() + static_cast<std::ptrdiff_t>(index));

    Save(page);
    Refresh(page);
}

void MainWindow::MoveItem(
    Sidebar::Page page,
    std::size_t fromSection,
    std::size_t fromIndex,
    std::size_t toSection,
    std::size_t toIndex)
{
    std::vector<Section>& sections = Sections(page);
    if (fromSection >= sections.size() || toSection >= sections.size()) {
        return;
    }

    std::vector<Shortcut>& source = sections[fromSection].items;
    std::vector<Shortcut>& target = sections[toSection].items;

    if (fromIndex >= source.size()) {
        return;
    }

    if (toIndex > target.size()) {
        toIndex = target.size();
    }

    const Shortcut moved = source[fromIndex];
    source.erase(source.begin() + static_cast<std::ptrdiff_t>(fromIndex));

    if (fromSection == toSection && toIndex > fromIndex) {
        --toIndex;
    }

    if (toIndex > target.size()) {
        toIndex = target.size();
    }

    target.insert(target.begin() + static_cast<std::ptrdiff_t>(toIndex), moved);

    Save(page);
    Refresh(page);
}

void MainWindow::RenameItem(Sidebar::Page page, std::size_t sectionIndex, std::size_t index)
{
    std::vector<Section>& sections = Sections(page);
    if (sectionIndex >= sections.size()) {
        return;
    }

    std::vector<Shortcut>& items = sections[sectionIndex].items;
    if (index >= items.size()) {
        return;
    }

    const std::optional<std::wstring> name = TextPrompt::Show(
        window_, instance_, L"Rename place", items[index].name);

    if (!name.has_value()) {
        return;
    }

    const std::wstring cleaned = TextUtil::Trim(*name);
    if (cleaned.empty()) {
        return;
    }

    items[index].name = cleaned;

    Save(page);
    Refresh(page);
}

void MainWindow::RenameSection(Sidebar::Page page, std::size_t sectionIndex)
{
    std::vector<Section>& sections = Sections(page);
    if (sectionIndex >= sections.size()) {
        return;
    }

    const std::optional<std::wstring> name = TextPrompt::Show(
        window_, instance_, L"Rename section", sections[sectionIndex].name);

    if (!name.has_value()) {
        return;
    }

    const std::wstring cleaned = TextUtil::SanitizeSectionName(*name);
    if (cleaned.empty()) {
        return;
    }

    sections[sectionIndex].name = cleaned;

    Save(page);
    Refresh(page);
}

void MainWindow::DeleteSection(Sidebar::Page page, std::size_t sectionIndex)
{
    std::vector<Section>& sections = Sections(page);
    if (sections.size() <= 1 || sectionIndex >= sections.size()) {
        return;
    }

    sections.erase(sections.begin() + static_cast<std::ptrdiff_t>(sectionIndex));

    Save(page);
    Refresh(page);
}

void MainWindow::ImportTaskbar()
{
    const std::vector<Shortcut> pins = TaskbarPins::Load();

    if (pins.empty()) {
        MessageBoxW(
            window_,
            L"No pinned shortcuts were found on the taskbar.",
            L"Import taskbar",
            MB_OK | MB_ICONINFORMATION);
        return;
    }

    const std::wstring question = L"Add " + std::to_wstring(pins.size()) + L" taskbar shortcuts to General?";
    if (MessageBoxW(window_, question.c_str(), L"Import taskbar", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    std::vector<Section>& sections = shortcutSections_;
    auto general = std::find_if(
        sections.begin(),
        sections.end(),
        [](const Section& section) { return section.name == L"General"; });

    if (general == sections.end()) {
        sections.push_back(Section{L"General", {}});
        general = sections.end() - 1;
    }

    std::size_t added = 0;
    for (const Shortcut& pin : pins) {
        const bool exists = std::any_of(
            general->items.begin(),
            general->items.end(),
            [&pin](const Shortcut& item) { return item.target == pin.target; });

        if (exists) {
            continue;
        }

        general->items.push_back(pin);
        ++added;
    }

    if (added == 0) {
        MessageBoxW(
            window_,
            L"All taskbar shortcuts are already in General.",
            L"Import taskbar",
            MB_OK | MB_ICONINFORMATION);
        return;
    }

    Save(Sidebar::Page::Applications);
    Refresh(Sidebar::Page::Applications);
    ShowPage(Sidebar::Page::Applications);

    const std::wstring message = L"Added " + std::to_wstring(added) + L" shortcuts to General.";
    MessageBoxW(window_, message.c_str(), L"Import taskbar", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::MoveSection(Sidebar::Page page, std::size_t fromSection, std::size_t toSlot)
{
    std::vector<Section>& sections = Sections(page);
    if (fromSection >= sections.size() || toSlot > sections.size()) {
        return;
    }

    const Section moved = sections[fromSection];
    sections.erase(sections.begin() + static_cast<std::ptrdiff_t>(fromSection));

    if (toSlot > fromSection) {
        --toSlot;
    }
    if (toSlot > sections.size()) {
        toSlot = sections.size();
    }

    sections.insert(sections.begin() + static_cast<std::ptrdiff_t>(toSlot), moved);

    Save(page);
    Refresh(page);
}

void MainWindow::AddSection(Sidebar::Page page)
{
    const std::optional<std::wstring> name = TextPrompt::Show(
        window_, instance_, L"New section", L"New section");

    if (!name.has_value()) {
        return;
    }

    const std::wstring cleaned = TextUtil::SanitizeSectionName(*name);
    if (cleaned.empty()) {
        return;
    }

    Sections(page).push_back(Section{cleaned, {}});

    Save(page);
    Refresh(page);

    if (page == Sidebar::Page::Applications) {
        shortcutsView_.ScrollToEnd();
    } else {
        placesView_.ScrollToEnd();
    }
}
