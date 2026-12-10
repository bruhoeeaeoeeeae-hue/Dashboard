#pragma once

#include <windows.h>

#include <functional>

// The narrow bar at the left edge. It holds one button per page.
class Sidebar {
public:
    enum class Page {
        Applications,
        Places,
    };

    static constexpr int Width = 64;

    std::function<void(Page)> OnPageSelected;

    bool Create(HWND parent, HINSTANCE instance);
    HWND Handle() const { return window_; }

    void SetSelected(Page page);
    Page Selected() const { return selected_; }

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    void DrawButton(const DRAWITEMSTRUCT& item) const;

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND applicationsButton_ = nullptr;
    HWND placesButton_ = nullptr;
    Page selected_ = Page::Applications;
};
