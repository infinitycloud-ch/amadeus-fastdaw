#pragma once

#include <JuceHeader.h>
#include "../AudioEngine/SmartExportService.h"

namespace FastDAW {

/**
 * ExportDashboard - Sprint 50: AI-powered export metadata dashboard
 *
 * Floating modal window that displays:
 * - Generated title (editable)
 * - Generated description (editable)
 * - 5 hashtags for SoundCloud (editable)
 * - Generated cover art (3000x3000)
 * - Audio file info
 * - Progress during generation
 *
 * Actions:
 * - Open export folder
 * - Copy to clipboard (title/description/tags)
 * - Regenerate (call AI again)
 */
class ExportDashboard : public juce::Component,
                        private juce::Timer
{
public:
    ExportDashboard();
    ~ExportDashboard() override;

    // Component overrides
    void paint(juce::Graphics& g) override;
    void resized() override;

    // Set the SmartExportService to use
    void setExportService(SmartExportService* service);

    // Start generation with given parameters
    void startGeneration(const juce::StringArray& instruments,
                         double tempo,
                         double durationSeconds,
                         const juce::File& audioFile);

    // Display results from completed export
    void displayMetadata(const ExportMetadata& metadata);

    // Check if generation is in progress
    bool isGenerating() const;

private:
    void timerCallback() override;

    // UI Components
    juce::Label titleLabel;
    juce::TextEditor titleEditor;

    juce::Label descriptionLabel;
    juce::TextEditor descriptionEditor;

    juce::Label tagsLabel;
    juce::TextEditor tagsEditor;

    juce::Label coverArtLabel;
    juce::ImageComponent coverArtView;

    juce::Label audioFileLabel;
    juce::Label audioFileInfo;

    juce::Label statusLabel;
    double progressValue = 0.0;
    juce::ProgressBar progressBar{progressValue};

    // Action buttons
    juce::TextButton openFolderButton;
    juce::TextButton copyTitleButton;
    juce::TextButton copyDescButton;
    juce::TextButton copyTagsButton;
    juce::TextButton regenerateButton;
    juce::TextButton closeButton;

    // State
    SmartExportService* exportService = nullptr;
    ExportMetadata currentMetadata;
    bool generationInProgress = false;

    // Styling
    void setupComponents();
    void updateFromMetadata();

    // Button callbacks
    void openExportFolder();
    void copyTitle();
    void copyDescription();
    void copyTags();
    void regenerate();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExportDashboard)
};

/**
 * ExportDashboardWindow - Floating window wrapper for ExportDashboard
 */
class ExportDashboardWindow : public juce::DocumentWindow
{
public:
    ExportDashboardWindow();
    ~ExportDashboardWindow() override;

    void closeButtonPressed() override;

    ExportDashboard* getDashboard() { return &dashboard; }

private:
    ExportDashboard dashboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExportDashboardWindow)
};

} // namespace FastDAW
