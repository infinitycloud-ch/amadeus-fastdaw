#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    /**
     * LoopPanel - Loop position and measure counter display
     *
     * Sprint 6:
     * - Measure counter display (placeholder)
     * - Beat counter display
     * - Time display
     * - Future: Loop start/end markers
     *
     * Layout:
     * ┌────────────────────────────────────┐
     * │ Loop / Transport                   │
     * │                                    │
     * │ Measure:  001                      │
     * │ Beat:     1                        │
     * │ Time:     00:00.000                │
     * └────────────────────────────────────┘
     */
    class LoopPanel : public juce::Component, private juce::Timer
    {
    public:
        LoopPanel();
        ~LoopPanel() override;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;

        // Transport control
        void setMeasure(int measure);
        void setBeat(int beat);
        void setTime(double seconds);

        // Getters
        int getMeasure() const;
        int getBeat() const;
        double getTime() const;

    private:
        // UI Components
        juce::Label titleLabel;
        juce::Label measureLabel;
        juce::Label beatLabel;
        juce::Label timeLabel;

        // Transport state
        int currentMeasure;
        int currentBeat;
        double currentTime;

        // Timer callback for fake animation (Sprint 6 placeholder)
        void timerCallback() override;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopPanel)
    };
}
