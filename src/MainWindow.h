#pragma once

#include <windows.h>

#include <vector>

#include "Shortcut.h"
#include "ShortcutListView.h"
#include "ShortcutStore.h"

// The top-level window. It holds the shortcut data and connects the parts.
class MainWindow {
public:
    explicit MainWindow(HINSTANCE instance);

    static bool RegisterClass(HINSTANCE instance);
    static int RunMessageLoop();

    bool Create(int showCommand);

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    void AddShortcut();
    void OpenShortcut(std::size_t index);
    void RefreshList();

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    ShortcutStore store_;
    ShortcutListView listView_;
    std::vector<Shortcut> shortcuts_;
};
