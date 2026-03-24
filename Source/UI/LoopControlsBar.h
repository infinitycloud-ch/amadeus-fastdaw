#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    /**
     * LoopControlsBar - Loop region controls
     *
     * Sprint 12:
     * - Set Loop Start button (captures current playhead)
     * - Set Loop End button (captures current playhead)
     * - Clear Loop button (removes loop region)
     * - Loop On/Off toggle (enables/disables looping)
     * - Display current loop range (label)
     */
    class LoopControlsBar : public juce::Component
    {
    public:
        LoopControlsBar();
        ~LoopControlsBar() override = default;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;

        // Callbacks (connected in MainWindow)
        // Sprint 14.1: Changed to toggle mode (active state instead of beat capture)
        std::function<void(bool active)> onSetLoopStart;   // Toggle capture mode
        std::function<void(bool active)> onSetLoopEnd;     // Toggle capture mode
        std::function<void()> onClearLoop;
        std::function<void(bool enabled)> onLoopToggled;

        // State update (from backend)
        void setLoopEnabled(bool enabled);
        void setLoopRegion(double startBeat, double endBeat);

        // Get current playhead beat (needed for Set Start/End)
        void setCurrentPlayheadBeat(double beat) { currentPlayheadBeat = beat; }

    private:
        // Buttons (Sprint 14.1: Set Start/End are now toggle buttons)
        juce::TextButton setStartButton;  // Toggle mode enabled
        juce::TextButton setEndButton;    // Toggle mode enabled
        juce::TextButton clearButton;
        juce::ToggleButton loopToggle;

        // Labels
        juce::Label loopRangeLabel; // "Loop: 4.0 → 8.0"

        // State
        double currentLoopStart;
        double currentLoopEnd;
        double currentPlayheadBeat;
        bool loopEnabled;

        // Callbacks
        void setStartButtonClicked();
        void setEndButtonClicked();
        void clearButtonClicked();
        void loopToggleChanged();

        // UI helpers
        void updateLoopRangeLabel();

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopControlsBar)
    };
}
