#pragma once

#include <JuceHeader.h>
#include "../AudioEngine/SmartExportService.h"
#include "../AudioEngine/PluginScanner.h"

namespace FastDAW {

// Forward declarations
class AudioEngine;

/**
 * WaveformDisplayUnified - Displays audio waveform with Cyberpunk 2077 styling
 * Supports click-to-seek functionality
 */
class WaveformDisplayUnified : public juce::Component
{
public:
    WaveformDisplayUnified();

    void setAudioFile(const juce::File& file);
    void setWaveformColor(juce::Colour color) { waveformColor = color; repaint(); }
    void setLabel(const juce::String& text) { label = text; repaint(); }
    void clear();

    // Playhead position (0.0 to 1.0)
    void setPlayheadPosition(double position) { playheadPos = position; repaint(); }
    double getPlayheadPosition() const { return playheadPos; }

    // Duration for time display
    void setDuration(double seconds) { durationSeconds = seconds; }

    // Callback when user clicks to seek
    std::function<void(double)> onSeek;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

private:
    void handleSeek(const juce::MouseEvent& e);

    juce::AudioThumbnailCache thumbnailCache{5};
    juce::AudioFormatManager formatManager;
    std::unique_ptr<juce::AudioThumbnail> thumbnail;
    juce::Colour waveformColor{0xFF00F0FF};  // Cyan default
    juce::String label;
    double playheadPos = 0.0;
    double durationSeconds = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplayUnified)
};

/**
 * ExportListItem - Single export item in the library list
 */
class ExportListItem : public juce::Component
{
public:
    ExportListItem();

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }

    void loadFromFile(const juce::File& file);
    bool isValid() const { return valid; }

    void setSelected(bool sel) { selected = sel; repaint(); }
    bool isSelected() const { return selected; }
    juce::File getFile() const { return audioFile; }
    juce::File getFolder() const { return exportFolder; }

    std::function<void(const juce::File&)> onItemClicked;

private:
    juce::File audioFile;      // The actual WAV/AIFF file
    juce::File exportFolder;   // Parent folder (for metadata)
    juce::String title;
    juce::String dateStr;
    juce::StringArray tags;
    juce::Image coverArt;
    bool valid = false;
    bool selected = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExportListItem)
};

/**
 * UnifiedMasteringDashboard - Giant Cyberpunk 2077 styled unified dashboard
 *
 * Sprint 57: Combines ExportsLibrary + MasteringDashboard into one panel
 *
 * Layout:
 * +--------------------------+----------------------------------------+
 * | EXPORTS LIBRARY          | MASTERING SECTION                      |
 * | +----------------------+ | +------------------------------------+ |
 * | | Export 1 (selected)  | | | ORIGINAL WAVEFORM                  | |
 * | +----------------------+ | +------------------------------------+ |
 * | | Export 2             | | +------------------------------------+ |
 * | +----------------------+ | | MASTERED // OZONE 11               | |
 * | | Export 3             | | +------------------------------------+ |
 * | +----------------------+ |                                        |
 * | | ...                  | | [LOAD OZONE 11]  [PLAY]  [STOP]       |
 * | +----------------------+ |                                        |
 * |                          | METADATA:                              |
 * | [REFRESH]                | Title: [...] [COPY]                    |
 * |                          | Description: [...] [COPY]              |
 * |                          | Tags: [...] [COPY]                     |
 * |                          |                                        |
 * |                          | [GENERATE AI] [EXPORT] [OPEN FOLDER]   |
 * +--------------------------+----------------------------------------+
 *
 * Behavior:
 * - Click on export in list -> loads audio in mastering section
 * - Ozone 11 opens in floating window
 * - PLAY button plays the selected/mastered audio
 * - EXPORT saves the mastered version
 */

/**
 * OzonePluginWindow - Custom window for Ozone plugin that handles close button
 */
class OzonePluginWindow : public juce::DocumentWindow
{
public:
    OzonePluginWindow(const juce::String& name, juce::Colour bg)
        : DocumentWindow(name, bg, juce::DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar(false);
        setResizable(true, true);
        setAlwaysOnTop(true);
    }

    void closeButtonPressed() override
    {
        setVisible(false);  // Just hide, don't destroy
    }
};

class UnifiedMasteringDashboard : public juce::Component,
                                   public juce::AudioSource,
                                   private juce::Timer
{
public:
    UnifiedMasteringDashboard();
    ~UnifiedMasteringDashboard() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Setup
    void setAudioEngine(AudioEngine* engine);
    void setExportService(SmartExportService* service);
    void setPluginScanner(PluginScanner* scanner);

    // Refresh exports list
    void refreshLibrary();

    // Load audio file for mastering (called when selecting from list)
    void loadAudioFile(const juce::File& file);

    // Ozone 11 control
    void loadOzone11();
    void unloadOzone11();
    bool isOzoneLoaded() const { return ozoneInstance != nullptr; }

    // Mastering workflow
    void startMastering();
    void stopMastering();
    bool isMastering() const { return masteringInProgress; }

    // Audio playback (real-time through Ozone)
    void playAudio();
    void stopAudio();
    bool isPlaying() const;

    // AudioSource interface
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

    // Export
    void exportMasterized();

    // AI Metadata generation
    void generateAIMetadata();
    void displayMetadata(const ExportMetadata& metadata);

    // Callbacks
    std::function<void()> onClose;

private:
    void timerCallback() override;
    void setupComponents();
    void updateFromMetadata();
    void scanExportsFolder();
    void layoutExportItems();
    void selectExport(const juce::File& audioFile);

    // Button callbacks
    void openExportFolder();
    void deleteSelectedExport();
    void copyTitle();
    void copyDescription();
    void copyTags();
    void browseAudioFile();

    // Process audio through Ozone
    void processAudioThroughOzone();

    // Create Ozone plugin instance
    void createOzoneInstance(const juce::PluginDescription& desc);

    // === Engine references ===
    AudioEngine* audioEngine = nullptr;
    SmartExportService* exportService = nullptr;
    std::unique_ptr<SmartExportService> ownedExportService;  // Created if none provided
    PluginScanner* pluginScanner = nullptr;

    // === Ozone 11 Plugin ===
    std::unique_ptr<juce::AudioPluginInstance> ozoneInstance;
    std::unique_ptr<OzonePluginWindow> ozoneWindow;  // Custom window with working close button
    bool ozoneLoading = false;
    bool autoMasterAfterOzoneLoad = false;  // For AUTO MASTER button
    juce::AudioPluginFormatManager pluginFormatManager;

    // === Audio Files ===
    juce::File originalAudioFile;
    juce::File masteredAudioFile;

    // === LEFT COLUMN: Exports Library ===
    juce::Label libraryHeaderLabel;
    juce::TextButton refreshButton;
    juce::Viewport libraryViewport;
    juce::Component libraryContainer;
    juce::OwnedArray<ExportListItem> exportItems;
    juce::File exportsBaseFolder;
    juce::Label libraryStatusLabel;

    // === RIGHT COLUMN: Mastering Section ===
    WaveformDisplayUnified originalWaveform;
    WaveformDisplayUnified masteredWaveform;

    // Metadata UI
    juce::Label titleLabel;
    juce::TextEditor titleEditor;

    juce::Label descriptionLabel;
    juce::TextEditor descriptionEditor;

    juce::Label tagsLabel;
    juce::TextEditor tagsEditor;

    juce::Label statusLabel;
    double progressValue = 0.0;
    juce::ProgressBar progressBar{progressValue};

    // Cover art
    juce::Label coverArtLabel;
    juce::ImageComponent coverArtView;

    // Action Buttons
    juce::TextButton loadAudioButton;      // Browse for audio
    juce::TextButton loadOzoneButton;      // Load Ozone 11
    juce::TextButton playButton;           // Play audio
    juce::TextButton stopButton;           // Stop playback
    juce::ToggleButton ozonePreviewToggle; // Toggle live Ozone processing
    juce::Slider volumeSlider;             // Playback volume
    juce::Label volumeLabel;
    juce::TextButton masterButton;         // Start mastering
    juce::TextButton exportButton;         // Export mastered
    juce::TextButton generateAIButton;     // Generate AI metadata
    juce::TextButton openFolderButton;     // Open exports folder
    juce::TextButton deleteButton;         // Delete selected export
    juce::TextButton copyTitleButton;
    juce::TextButton copyDescButton;
    juce::TextButton copyTagsButton;
    juce::TextButton closeButton;

    // === State ===
    ExportMetadata currentMetadata;
    bool generationInProgress = false;
    bool masteringInProgress = false;
    float animationPhase = 0.0f;

    // === Audio Processing ===
    juce::AudioBuffer<float> originalBuffer;
    juce::AudioBuffer<float> masteredBuffer;
    double sampleRate = 48000.0;

    // === Audio Playback (Real-time through Ozone) ===
    juce::AudioSourcePlayer audioSourcePlayer;
    std::unique_ptr<juce::AudioTransportSource> transportSource;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioFormatManager playbackFormatManager;
    bool isPlaybackActive = false;
    int playbackBlockSize = 512;
    double playbackSampleRate = 48000.0;
    juce::MidiBuffer emptyMidiBuffer;
    std::atomic<float> playbackVolume{0.5f};  // Default 50% volume
    std::atomic<bool> ozoneProcessingEnabled{true};  // Flag to safely bypass Ozone
    juce::SpinLock ozoneLock;  // Fast lock for audio thread safety

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UnifiedMasteringDashboard)
};

/**
 * UnifiedMasteringWindow - Floating window wrapper for UnifiedMasteringDashboard
 */
class UnifiedMasteringWindow : public juce::DocumentWindow
{
public:
    UnifiedMasteringWindow();
    ~UnifiedMasteringWindow() override;

    void closeButtonPressed() override;

    UnifiedMasteringDashboard* getDashboard() { return &dashboard; }

private:
    UnifiedMasteringDashboard dashboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UnifiedMasteringWindow)
};

} // namespace FastDAW
