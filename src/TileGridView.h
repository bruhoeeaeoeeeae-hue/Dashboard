#pragma once

#include <windows.h>

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

// One tile in a tile grid. The view takes ownership of the icon.
struct Tile {
    std::wstring label;
    HICON icon = nullptr;
    bool folderGlyph = false;
};

// A child window that shows tiles in a horizontal row, plus a "+" tile.
class TileGridView {
public:
    ~TileGridView();

    std::function<void()> OnAddRequested;
    std::function<void(std::size_t)> OnTileActivated;

    bool Create(HWND parent, HINSTANCE instance, bool showLabels, const std::wstring& emptyHint);
    HWND Handle() const { return window_; }

    // The view takes ownership of the icons in the tiles.
    void SetTiles(std::vector<Tile> tiles);
    void Resize(int width, int height);

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    void RebuildButtons();
    void LayoutButtons();
    void UpdateScrollBar();
    void ScrollTo(int position);
    void DrawTile(const DRAWITEMSTRUCT& item) const;
    void ReleaseTiles();

    int ContentWidth() const;
    int TileWidth() const;
    int TileHeight() const;

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND addButton_ = nullptr;
    bool showLabels_ = false;
    std::wstring emptyHint_;
    std::vector<Tile> tiles_;
    std::vector<HWND> buttons_;
    int clientWidth_ = 0;
    int clientHeight_ = 0;
    int scrollX_ = 0;
};
