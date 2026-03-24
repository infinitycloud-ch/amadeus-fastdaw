#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    /**
     * TransportBar - Cyberpunk 2077 Style Transport Controls
     *
     * Design: Compact layout with circular tempo display
     * - Small Play/Stop/Pause buttons on one line
     * - Circular tempo dial with rotating yellow ball
     * - Beat flash effect on background
     */
    class TransportBar : public juce::Component, private juce::Timer
    {
    public:
        TransportBar();
        ~TransportBar() override = default;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;

        // State
        enum class PlayState
        {
            Stopped,
            Playing,
            Paused
        };

        void setPlayState(PlayState state);
        PlayState getPlayState() const { return currentState; }

        // Display updates (called from MainWindow timer)
        void setPlaybackPosition(double beat);  // Update beat position display
        void setBPM(double bpm);                // Update BPM display

        // Loop state display
        void setLoopEnabled(bool enabled);      // Update loop indicator

        // Callbacks
        std::function<void()> onPlay;   // Start playback
        std::function<void()> onStop;   // Stop and reset
        std::function<void()> onPause;  // Pause at current position
        std::function<void(double)> onTempoChanged; // Tempo change callback
        std::function<void(int)> onLaunchScene;     // Launch scene callback

    private:
        // Timer for animation
        void timerCallback() override;

        // Buttons (compact)
        juce::TextButton playButton;
        juce::TextButton stopButton;
        juce::TextButton pauseButton;

        // Beat counter & Rhythm selector
        juce::Label beatPositionLabel;  // Not displayed but kept for compatibility
        juce::Label beatCounterDisplay; // "1, 2, 3, 4"
        juce::ComboBox timeSigSelector; // "4/4", "3/4"
        int timeSigNumerator;           // 4, 3, 6...

        // Scene Launch
        juce::ComboBox sceneSelector;   // Scene 1-8
        juce::TextButton launchSceneButton;

        // State
        PlayState currentState;
        double currentBeat;   // Current playback position
        double currentBPM;    // Current tempo
        bool loopEnabled;     // Loop indicator state

        // Animation state
        float ballAngle;      // Rotating ball angle (radians)
        float beatFlashAlpha; // Flash intensity (0-1)
        int lastBeatNumber;   // For detecting beat changes
        bool blinkState;

        // Tempo slider (hidden but functional for mouse drag on circle)
        juce::Slider tempoSlider;
        juce::Label bigBpmDisplay;
        juce::ToggleButton blinkToggle;

        // Callbacks
        void playButtonClicked();
        void stopButtonClicked();
        void pauseButtonClicked();
        void tempoSliderChanged();

        // UI helpers
        void updateButtonStates();

        // Drawing helpers
        void drawPlayIcon(juce::Graphics& g, juce::Rectangle<int> bounds);
        void drawStopIcon(juce::Graphics& g, juce::Rectangle<int> bounds);
        void drawPauseIcon(juce::Graphics& g, juce::Rectangle<int> bounds);
        void drawTempoCircle(juce::Graphics& g, juce::Rectangle<int> bounds);

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportBar)
    };
}
