#pragma once

#include <JuceHeader.h>
// #include "MixerView.h"  // Sprint 16: Legacy disabled, replaced by TrackGridView
#include "PluginBrowser.h"
// #include "AudioDevicePanel.h"  // SPRINT 1: Removed sidebar left
// #include "LoopPanel.h"           // SPRINT 1: Removed sidebar left
#include "MasterSection.h"
#include "PianoRollComponent.h"
#include "TransportBar.h"  // Sprint 11: Transport controls
#include "TrackGridView.h"  // Sprint 16: Track Grid View
#include "TempoCircle.h"    // Sprint 51: Large Tempo Display
#include "Theme.h"

// Forward declarations
namespace FastDAW { class Track; }
namespace FastDAW { class AudioEngine; }

namespace FastDAW
{
    /**
     * MainWindow - Primary application window
     *
     * Sprint 6: Complete DAW assembly
     * - MixerView (horizontal rack, 6 tracks default)
     * - AudioDevicePanel (left sidebar)
     * - LoopPanel (left sidebar)
     * - MasterSection (right sidebar)
     * - Plugin Browser (floating window)
     * - Theme switcher (ThemeDark / ThemeA4)
     *
     * Sprint 9: Piano Roll Integration
     * - PianoRollComponent (top section, 500px)
     * - Split horizontal layout (piano roll above, mixer below)
     */
    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow(const juce::String& name, Track* track, AudioEngine* engine);  // Sprint 10: Added engine
        ~MainWindow() override;

        void closeButtonPressed() override;

        // File Association: Load project from file path (called when app opens .fdaw file)
        bool loadProjectFile(const juce::File& file);

    private:
        class ContentComponent : public juce::Component, private juce::Timer
        {
        public:
            ContentComponent(Track* track, AudioEngine* engine);  // Sprint 10: Added engine
            ~ContentComponent() override;  // Sprint 13: Stop timer
            void resized() override;
            void paint(juce::Graphics& g) override;

            // File Association: Load project from file
            bool loadProjectFromFile(const juce::File& file);

            // Sprint 9: Piano Roll section
            std::unique_ptr<PianoRollComponent> pianoRoll;

            // Sprint 16: Track Grid View
            std::unique_ptr<TrackGridView> trackGridView;

            // Sprint 11: Transport controls (integrated into button row)
            std::unique_ptr<TransportBar> transportBar;  // Still used for callbacks/state

            // Transport buttons (same style as other buttons)
            juce::TextButton playButton;
            juce::TextButton stopButton;
            juce::TextButton pauseButton;

            // Tempo display (inline)
            juce::Label tempoLabel;
            juce::Slider tempoSlider;

            // Scene selector (inline)
            juce::ComboBox sceneSelector;
            juce::TextButton launchSceneButton;

            // Time signature selector (inline) - Sprint 53
            juce::ComboBox timeSigSelector;

            // Main sections
            // std::unique_ptr<MixerView> mixerView;  // Sprint 16: Legacy disabled
            // std::unique_ptr<AudioDevicePanel> audioDevicePanel;  // SPRINT 1: Removed sidebar left
            // std::unique_ptr<LoopPanel> loopPanel;                 // SPRINT 1: Removed sidebar left
            std::unique_ptr<MasterSection> masterSection;
            std::unique_ptr<TempoCircle> tempoCircle;  // Sprint 51: Large Tempo Display

            juce::Label titleLabel;
            juce::Label versionLabel;  // Sprint 14: Build version info

            // Control buttons
            juce::TextButton pluginBrowserButton;
            juce::TextButton audioSettingsButton; // SPRINT 22
            juce::TextButton themeSwitcherButton;

            // Sprint Save: Project Save/Load/Template buttons (Row 2)
            juce::TextButton saveProjectButton;
            juce::TextButton loadProjectButton;
            juce::TextButton saveTemplateButton;
            juce::TextButton loadTemplateButton;

            // SPRINT UI: Custom Banner Image Zone (bottom right)
            // Recommended size: 300x80 pixels (or 400x100 for larger displays)
            juce::ImageComponent bannerImageComponent;
            juce::TextButton loadBannerButton;
            juce::Image bannerImage;
            void loadBannerButtonClicked();

        private:
            void pluginBrowserButtonClicked();
            void audioSettingsButtonClicked(); // SPRINT 22
            void themeSwitcherButtonClicked();

            // Sprint Save: Project management callbacks
            void saveProjectButtonClicked();
            void loadProjectButtonClicked();
            void saveTemplateButtonClicked();
            void loadTemplateButtonClicked();

            // Sprint Save: Project Manager instance
            std::unique_ptr<class ProjectManager> projectManager;

            // Sprint 13: Timer for transport sync
            void timerCallback() override;

            // Transport UI state update
            void updateTransportButtonStates();

            std::unique_ptr<PluginBrowser> pluginBrowser;

            AudioEngine* audioEngine;  // Sprint 11: Backend reference for transport

            // DISABLED: Horizontal slider removed (diagonal resize works better)
            // std::unique_ptr<juce::StretchableLayoutManager> layoutManager;
            // std::unique_ptr<juce::StretchableLayoutResizerBar> resizerBar;

            // Components for layout management
            juce::Component topContainer;  // Contains PianoRoll
            juce::Component bottomContainer;  // Contains Transport + Mixer

            void updateLayout();  // Helper to apply layout changes

            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ContentComponent)
        };

        std::unique_ptr<ContentComponent> content;
        Track* audioTrack;  // Store for creating tracks

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };
}
