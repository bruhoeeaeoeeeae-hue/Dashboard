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
// The user can click a tile, drag it to a new place, or delete it in delete mode.
class TileGridView {
public:
    ~TileGridView();

    std::function<void()> OnAddRequested;
    std::function<void(std::size_t)> OnTileActivated;
    std::function<void(std::size_t)> OnDeleteRequested;
    std::function<void(std::size_t, std::size_t)> OnTileMoved;

    bool Create(HWND parent, HINSTANCE instance, bool showLabels, const std::wstring& emptyHint);
    HWND Handle() const { return window_; }

    // The view takes ownership of the icons in the tiles.
    void SetTiles(std::vector<Tile> tiles);
    void SetDeleteMode(bool enabled);
    bool DeleteMode() const { return deleteMode_; }

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    void Paint(HDC target);
    void DrawTile(HDC device, std::size_t index, bool hovered, bool pressed);
    void DrawAddTile(HDC device, bool hovered, bool pressed);
    void DrawDropMarker(HDC device);
    void DrawGhost(HDC device);
    void DrawEmptyHint(HDC device);

    void OnMouseMove(int x, int y);
    void OnLeftButtonDown(int x, int y);
    void OnLeftButtonUp(int x, int y);
    void CancelInteraction();

    int TileWidth() const;
    int TileHeight() const;
    int TileLeft(int index) const;
    int HitTest(int x, int y) const;
    int DropIndexAt(int x) const;
    int ContentWidth() const;
    void UpdateScrollBar();
    void ScrollTo(int position);
    void ReleaseTiles();

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    bool showLabels_ = false;
    std::wstring emptyHint_;
    std::vector<Tile> tiles_;

    int clientWidth_ = 0;
    int clientHeight_ = 0;
    int scrollX_ = 0;
    bool deleteMode_ = false;

    int hoverIndex_ = -1;
    bool pressed_ = false;
    int pressedIndex_ = -1;
    POINT pressPoint_{0, 0};
    bool dragging_ = false;
    int dragIndex_ = -1;
    int dropIndex_ = -1;
    POINT dragPoint_{0, 0};
    bool trackingLeave_ = false;
};
