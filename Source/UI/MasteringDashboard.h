#pragma once

#include <JuceHeader.h>
#include "../AudioEngine/SmartExportService.h"
#include "../AudioEngine/PluginScanner.h"

namespace FastDAW {

// Forward declarations
class AudioEngine;

/**
 * WaveformDisplay - Displays audio waveform with Cyberpunk 2077 styling
 */
class WaveformDisplay : public juce::Component
{
public:
    WaveformDisplay();

    void setAudioFile(const juce::File& file);
    void setWaveformColor(juce::Colour color) { waveformColor = color; repaint(); }
    void setLabel(const juce::String& text) { label = text; repaint(); }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::AudioThumbnailCache thumbnailCache{5};
    juce::AudioFormatManager formatManager;
    std::unique_ptr<juce::AudioThumbnail> thumbnail;
    juce::Colour waveformColor{0xFF00F0FF};  // Cyan default
    juce::String label;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};

/**
 * MasteringDashboard - Giant Cyberpunk 2077 styled mastering dashboard
 *
 * Features:
 * - Embedded Ozone 11 VST plugin
 * - Dual waveforms (Original + Mastered)
 * - AI-generated metadata (title, description, tags)
 * - Cover art display
 * - Export Masterized button
 *
 * This unifies the previous ExportDashboard with new mastering features
 */
class MasteringDashboard : public juce::Component,
                           private juce::Timer
{
public:
    MasteringDashboard();
    ~MasteringDashboard() override;

    // Component overrides
    void paint(juce::Graphics& g) override;
    void resized() override;

    // Setup
    void setAudioEngine(AudioEngine* engine);
    void setExportService(SmartExportService* service);
    void setPluginScanner(PluginScanner* scanner);

    // Load audio file for mastering
    void loadAudioFile(const juce::File& file);

    // Ozone 11 control
    void loadOzone11();
    void unloadOzone11();
    bool isOzoneLoaded() const { return ozoneInstance != nullptr; }

    // Mastering workflow
    void startMastering();
    void stopMastering();
    bool isMastering() const { return masteringInProgress; }

    // Export
    void exportMasterized();

    // AI Metadata generation
    void generateAIMetadata();
    void displayMetadata(const ExportMetadata& metadata);
    bool isGenerating() const { return generationInProgress; }

    // Callbacks
    std::function<void()> onExportComplete;
    std::function<void()> onClose;

private:
    void timerCallback() override;
    void setupComponents();
    void updateFromMetadata();

    // Button callbacks
    void openExportFolder();
    void copyTitle();
    void copyDescription();
    void copyTags();
    void regenerateMetadata();
    void browseAudioFile();

    // Process audio through Ozone
    void processAudioThroughOzone();

    // Create Ozone plugin instance
    void createOzoneInstance(const juce::PluginDescription& desc);

    // === Engine references ===
    AudioEngine* audioEngine = nullptr;
    SmartExportService* exportService = nullptr;
    PluginScanner* pluginScanner = nullptr;

    // === Ozone 11 Plugin ===
    std::unique_ptr<juce::AudioPluginInstance> ozoneInstance;
    std::unique_ptr<juce::DocumentWindow> ozoneWindow;  // Floating window for Ozone
    bool ozoneLoading = false;

    // Internal format manager for manual plugin loading (NO SCAN)
    juce::AudioPluginFormatManager pluginFormatManager;

    // === Audio Files ===
    juce::File originalAudioFile;
    juce::File masteredAudioFile;

    // === Waveform Displays ===
    WaveformDisplay originalWaveform;
    WaveformDisplay masteredWaveform;

    // === Metadata UI ===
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

    // === Action Buttons ===
    juce::TextButton loadAudioButton;
    juce::TextButton loadOzoneButton;
    juce::TextButton masterButton;
    juce::TextButton exportButton;
    juce::TextButton generateAIButton;
    juce::TextButton openFolderButton;
    juce::TextButton copyTitleButton;
    juce::TextButton copyDescButton;
    juce::TextButton copyTagsButton;
    juce::TextButton regenerateButton;
    juce::TextButton closeButton;

    // === State ===
    ExportMetadata currentMetadata;
    bool generationInProgress = false;
    bool masteringInProgress = false;

    // === Audio Processing ===
    juce::AudioBuffer<float> originalBuffer;
    juce::AudioBuffer<float> masteredBuffer;
    double sampleRate = 48000.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasteringDashboard)
};

/**
 * MasteringDashboardWindow - Floating window wrapper for MasteringDashboard
 */
class MasteringDashboardWindow : public juce::DocumentWindow
{
public:
    MasteringDashboardWindow();
    ~MasteringDashboardWindow() override;

    void closeButtonPressed() override;

    MasteringDashboard* getDashboard() { return &dashboard; }

private:
    MasteringDashboard dashboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasteringDashboardWindow)
};

} // namespace FastDAW
