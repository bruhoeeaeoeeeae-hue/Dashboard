#pragma once

#include <windows.h>

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

// One tile in a section. The view takes ownership of the icon.
struct SectionTile {
    std::wstring label;
    HICON icon = nullptr;
    bool folderGlyph = false;
};

// One named section with its tiles.
struct SectionTiles {
    std::wstring name;
    std::vector<SectionTile> tiles;
};

// A child window that shows sections stacked down the page. Each section has
// a label with a pencil button, a row of tiles that wraps, and a "+" tile.
// Tiles can be dragged inside a section or to another section.
class SectionsView {
public:
    ~SectionsView();

    std::function<void(std::size_t)> OnAddItem;
    std::function<void(std::size_t, std::size_t)> OnItemActivated;
    std::function<void(std::size_t, std::size_t)> OnItemDelete;
    std::function<void(std::size_t, std::size_t)> OnItemRenamed;
    std::function<void(std::size_t, std::size_t, std::size_t, std::size_t)> OnItemMoved;
    std::function<void(std::size_t)> OnRenameSection;
    std::function<void(std::size_t)> OnDeleteSection;
    std::function<void(std::size_t, std::size_t)> OnSectionMoved;

    bool Create(HWND parent, HINSTANCE instance, bool showLabels);
    HWND Handle() const { return window_; }

    // The view takes ownership of the icons in the tiles.
    void SetSections(std::vector<SectionTiles> sections);
    void SetDeleteMode(bool enabled);
    void SetRenameMode(bool enabled);
    void ScrollToEnd();

private:
    struct SectionLayout {
        int headerTop = 0;
        int rowsTop = 0;
        int columns = 1;
        int rows = 1;
        int itemCount = 0;
        int pencilLeft = 0;
    };

    struct TileRef {
        int section = -1;
        int index = -1;
    };

    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    void UpdateLayout();
    void Paint(HDC target);
    void DrawSection(HDC device, std::size_t sectionIndex);
    void DrawHeader(HDC device, std::size_t sectionIndex);
    void DrawTile(HDC device, const SectionTile& tile, const RECT& box, bool hovered, bool pressed);
    void DrawAddTile(HDC device, const RECT& box, bool hovered, bool pressed);
    void DrawPencil(HDC device, const RECT& box, COLORREF color);
    void DrawDropMarker(HDC device);
    void DrawGhost(HDC device);
    void DrawSectionMarker(HDC device);
    void DrawSectionGhost(HDC device);

    void OnMouseMove(int x, int y);
    void OnLeftButtonDown(int x, int y);
    void OnLeftButtonUp(int x, int y);
    void CancelInteraction();

    int TileWidth() const;
    int TileHeight() const;
    RECT TileRect(const SectionLayout& layout, int index) const;
    RECT HeaderRect(const SectionLayout& layout) const;
    RECT PencilRect(const SectionLayout& layout) const;
    TileRef HitTest(int x, int y) const;
    int PencilAt(int x, int y) const;
    int HeaderAt(int x, int y) const;
    int SectionAt(int y) const;
    int SectionSlotAt(int y) const;
    int PanelAt(int x, int y) const;
    int SlotAt(int section, int x, int y) const;
    int ContentHeight() const;
    void UpdateScrollBar();
    void ScrollTo(int position);
    void ReleaseSections();

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    bool showLabels_ = false;
    HFONT titleFont_ = nullptr;
    std::vector<SectionTiles> sections_;
    std::vector<SectionLayout> layouts_;

    int clientWidth_ = 0;
    int clientHeight_ = 0;
    int scrollY_ = 0;
    bool deleteMode_ = false;
    bool renameMode_ = false;

    int hoverSection_ = -1;
    int hoverIndex_ = -1;
    int hoverPencil_ = -1;

    bool pressed_ = false;
    int pressedSection_ = -1;
    int pressedIndex_ = -1;
    int pressedPencil_ = -1;
    int pressedHeader_ = -1;
    POINT pressPoint_{0, 0};

    bool sectionDragging_ = false;
    int sectionDragIndex_ = -1;
    int sectionDropSlot_ = -1;

    bool dragging_ = false;
    int dragSection_ = -1;
    int dragIndex_ = -1;
    int dropSection_ = -1;
    int dropIndex_ = -1;
    POINT dragPoint_{0, 0};
    bool trackingLeave_ = false;
};
