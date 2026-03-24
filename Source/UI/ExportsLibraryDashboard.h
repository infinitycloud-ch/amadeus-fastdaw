#pragma once

#include <JuceHeader.h>
#include "../AudioEngine/SmartExportService.h"

namespace FastDAW {

/**
 * ExportItemView - Single export item in the library grid
 */
class ExportItemView : public juce::Component
{
public:
    ExportItemView();
    ~ExportItemView() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

    void loadFromFolder(const juce::File& folder);
    bool isValid() const { return valid; }

    std::function<void(const juce::File&)> onItemClicked;
    std::function<void(const juce::File&)> onOpenFolder;

    // Selection state
    void setSelected(bool sel) { selected = sel; repaint(); }
    bool isSelected() const { return selected; }
    juce::File getExportFolder() const { return exportFolder; }

    // Mouse hover handling
    void mouseEnter(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;

private:
    juce::File exportFolder;
    juce::String title;
    juce::String description;
    juce::StringArray tags;
    juce::String dateStr;
    juce::Image coverArt;
    bool valid = false;
    bool selected = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExportItemView)
};

/**
 * ExportsLibraryDashboard - GUI dashboard showing all previous exports
 *
 * Sprint 50: Permanent library feature
 * - Scans ~/Music/FastDAW Exports for all exported projects
 * - Displays a scrollable grid of exports
 * - Shows cover art, title, description, tags for each
 * - Actions: Open folder, play audio, copy metadata
 */
class ExportsLibraryDashboard : public juce::Component,
                                 private juce::Timer
{
public:
    ExportsLibraryDashboard();
    ~ExportsLibraryDashboard() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Refresh the exports list
    void refreshLibrary();

    // Get export count
    int getExportCount() const { return exportItems.size(); }

private:
    void timerCallback() override;
    void scanExportsFolder();
    void layoutItems();

    // UI Components
    juce::Label headerLabel;
    juce::TextButton refreshButton;
    juce::TextButton openFolderButton;
    juce::TextButton closeButton;
    juce::Label statusLabel;
    juce::Viewport viewport;
    juce::Component itemsContainer;

    // Export items
    juce::OwnedArray<ExportItemView> exportItems;
    juce::File exportsBaseFolder;

    // Detail view for selected item
    juce::Label detailTitleLabel;
    juce::TextEditor detailDescriptionEditor;
    juce::Label detailTagsLabel;
    juce::ImageComponent detailCoverArt;
    juce::TextButton copyTitleButton;
    juce::TextButton copyDescButton;
    juce::TextButton copyTagsButton;
    juce::TextButton playAudioButton;
    juce::File selectedExportFolder;
    juce::File selectedAudioFile;

    void showExportDetails(const juce::File& exportFolder);
    void copyTitle();
    void copyDescription();
    void copyTags();
    void playAudio();

    // Animation
    float animationPhase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExportsLibraryDashboard)
};

/**
 * ExportsLibraryWindow - Floating window wrapper
 */
class ExportsLibraryWindow : public juce::DocumentWindow
{
public:
    ExportsLibraryWindow();
    ~ExportsLibraryWindow() override;

    void closeButtonPressed() override;
    ExportsLibraryDashboard* getDashboard() { return &dashboard; }

private:
    ExportsLibraryDashboard dashboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExportsLibraryWindow)
};

} // namespace FastDAW
