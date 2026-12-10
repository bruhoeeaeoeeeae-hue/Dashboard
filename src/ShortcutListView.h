#pragma once

#include <windows.h>

#include <cstddef>
#include <functional>
#include <vector>

#include "Shortcut.h"

// A child window that shows the shortcuts as a horizontal row of tiles.
// It also owns the "+" button that asks for a new shortcut.
class ShortcutListView {
public:
    std::function<void()> OnAddRequested;
    std::function<void(std::size_t)> OnShortcutActivated;

    bool Create(HWND parent, HINSTANCE instance);
    HWND Handle() const { return window_; }

    void SetItems(const std::vector<Shortcut>& shortcuts);
    void Resize(int width, int height);

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    void RebuildTiles(const std::vector<Shortcut>& shortcuts);
    void LayoutTiles();
    void UpdateScrollBar();
    void ScrollTo(int position);
    int ContentWidth() const;

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND addButton_ = nullptr;
    std::vector<HWND> tiles_;
    std::vector<HICON> icons_;
    std::size_t itemCount_ = 0;
    int clientWidth_ = 0;
    int clientHeight_ = 0;
    int scrollX_ = 0;
};
