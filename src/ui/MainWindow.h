#pragma once

#include <windows.h>

#include <cstddef>
#include <vector>

#include "core/Shortcut.h"
#include "core/ShortcutStore.h"
#include "ui/Sidebar.h"
#include "ui/TileGridView.h"

// The top-level window. It holds the data, the sidebar and the two pages.
class MainWindow {
public:
    explicit MainWindow(HINSTANCE instance);

    static bool RegisterClass(HINSTANCE instance);
    static int RunMessageLoop();

    bool Create(int showCommand);

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    void Layout(int width, int height);
    void ShowPage(Sidebar::Page page);
    void ApplyDeleteMode();

    void AddShortcut();
    void AddPlace();
    void OpenShortcut(std::size_t index);
    void OpenPlace(std::size_t index);
    void MoveShortcut(std::size_t from, std::size_t to);
    void MovePlace(std::size_t from, std::size_t to);
    void DeleteShortcut(std::size_t index);
    void DeletePlace(std::size_t index);
    void RefreshShortcuts();
    void RefreshPlaces();

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND deleteCheckbox_ = nullptr;
    bool deleteMode_ = false;

    ShortcutStore shortcutStore_;
    ShortcutStore placeStore_;

    Sidebar sidebar_;
    TileGridView shortcutsView_;
    TileGridView placesView_;

    std::vector<Shortcut> shortcuts_;
    std::vector<Shortcut> places_;
};
