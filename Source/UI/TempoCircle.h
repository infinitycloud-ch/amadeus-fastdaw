#pragma once

#include <JuceHeader.h>

namespace FastDAW
{
    class AudioEngine;  // Forward declaration

    /**
     * TempoCircle - Large Cyberpunk 2077 Style Tempo Display
     *
     * Features:
     * - Large circular tempo display with rotating yellow ball
     * - Beat flash effect on background
     * - BPM display in center
     * - Drag to change tempo
     * - Synchronized with AudioEngine tempo
     */
    class TempoCircle : public juce::Component, private juce::Timer
    {
    public:
        TempoCircle(AudioEngine* engine);
        ~TempoCircle() override = default;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;

        // Set tempo from external source
        void setTempo(double bpm);
        double getTempo() const { return currentBPM; }

        // Update beat position for animation sync
        void setBeatPosition(double beat);

        // Set time signature numerator (for beat count display)
        void setTimeSigNumerator(int numerator) { timeSigNumerator = numerator; }

        // Callbacks
        std::function<void(double)> onTempoChanged;

    private:
        void timerCallback() override;
        void drawTempoCircle(juce::Graphics& g, juce::Rectangle<float> bounds);

        AudioEngine* audioEngine;
        double currentBPM{95.0};
        double currentBeat{0.0};
        int timeSigNumerator{4};     // Time signature numerator (4 for 4/4)

        // Animation state
        float ballAngle{0.0f};       // Rotating ball angle (radians)
        float beatFlashAlpha{0.0f};  // Flash intensity (0-1)
        int lastBeatNumber{-1};      // For detecting beat changes
        int currentBeatInBar{1};     // Current beat in the bar (1-4)

        // Mouse interaction
        float dragStartY{0.0f};
        double dragStartBPM{0.0};

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TempoCircle)
    };
}
