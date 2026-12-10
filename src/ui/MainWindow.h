#pragma once

#include <windows.h>

#include <cstddef>
#include <vector>

#include "core/Section.h"
#include "core/SectionStore.h"
#include "ui/SectionsView.h"
#include "ui/Sidebar.h"

// The top-level window. It holds the page data, the sidebar and the two pages.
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
    void ApplyModes();

    void AddItem(Sidebar::Page page, std::size_t sectionIndex);
    void OpenItem(Sidebar::Page page, std::size_t sectionIndex, std::size_t index);
    void DeleteItem(Sidebar::Page page, std::size_t sectionIndex, std::size_t index);
    void MoveItem(
        Sidebar::Page page,
        std::size_t fromSection,
        std::size_t fromIndex,
        std::size_t toSection,
        std::size_t toIndex);
    void RenameSection(Sidebar::Page page, std::size_t sectionIndex);
    void RenameItem(Sidebar::Page page, std::size_t sectionIndex, std::size_t index);
    void DeleteSection(Sidebar::Page page, std::size_t sectionIndex);
    void MoveSection(Sidebar::Page page, std::size_t fromSection, std::size_t toSlot);
    void AddSection(Sidebar::Page page);
    void ImportTaskbar();

    std::vector<Section>& Sections(Sidebar::Page page);
    SectionStore& Store(Sidebar::Page page);
    void Save(Sidebar::Page page);
    void Refresh(Sidebar::Page page);
    std::vector<SectionTiles> BuildTiles(const std::vector<Section>& sections, bool folders) const;

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND deleteCheckbox_ = nullptr;
    HWND renameCheckbox_ = nullptr;
    HWND newSectionButton_ = nullptr;
    HWND importButton_ = nullptr;
    bool deleteMode_ = false;
    bool renameMode_ = false;
    Sidebar::Page activePage_ = Sidebar::Page::Applications;

    SectionStore shortcutStore_;
    SectionStore placeStore_;

    Sidebar sidebar_;
    SectionsView shortcutsView_;
    SectionsView placesView_;

    std::vector<Section> shortcutSections_;
    std::vector<Section> placeSections_;
};
