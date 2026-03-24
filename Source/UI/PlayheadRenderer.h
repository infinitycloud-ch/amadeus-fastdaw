#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    // Forward declarations
    class PianoRollStaffRenderer;

    /**
     * PlayheadRenderer - Dedicated playhead rendering component
     *
     * Sprint 11:
     * - Vertical line + triangle indicator
     * - 60 FPS animation
     * - Click-to-jump support
     * - Scrubbing (drag) support
     * - Viewport culling (only draw if visible)
     *
     * Sprint 19:
     * - Smoothed playhead movement (interpolation)
     */
    class PlayheadRenderer : public juce::Component, private juce::Timer
    {
    public:
        PlayheadRenderer(PianoRollStaffRenderer* staffRenderer);
        ~PlayheadRenderer() override;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& event) override;
        void mouseDrag(const juce::MouseEvent& event) override;
        void mouseUp(const juce::MouseEvent& event) override;

        // Playhead control
        void setPlayheadBeat(double beat);
        double getPlayheadBeat() const { return currentBeat; }

        // Window control
        void setWindowBeatStart(double beatStart) { windowBeatStart = beatStart; }
        void setWindowBeatEnd(double beatEnd) { windowBeatEnd = beatEnd; }

        // Callbacks
        std::function<void(double beat)> onPlayheadMoved;      // Click-to-jump
        std::function<void(double beat)> onPlayheadScrubbing;  // Drag scrubbing
        std::function<void()> onPlayheadReleased;               // Mouse up after scrub

    private:
        // Renderers
        PianoRollStaffRenderer* staffRenderer;

        // State
        double currentBeat;
        double targetBeat;      // Sprint 19: Target beat for smoothing
        double smoothedBeat;    // Sprint 19: Smoothed interpolated beat
        double windowBeatStart;
        double windowBeatEnd;
        bool isDragging;
        int headerHeight;

        // Sprint 19: Timer callback for smoothing
        void timerCallback() override;

        // Rendering helpers
        void drawPlayheadLine(juce::Graphics& g, int playheadX);
        void drawTriangleIndicator(juce::Graphics& g, int playheadX);
        int getPlayheadX() const;
        double beatAtMouseX(int mouseX) const;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlayheadRenderer)
    };
}
