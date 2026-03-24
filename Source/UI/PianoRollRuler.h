#pragma once

#include <JuceHeader.h>
#include "Theme.h"
#include "PianoRollStaffRenderer.h"

namespace FastDAW
{
    /**
     * PianoRollRuler - Timeline ruler for Piano Roll
     *
     * Sprint 12:
     * - Displays measure numbers (1, 2, 3...)
     * - Displays beat subdivisions (vertical lines)
     * - Displays loop region (colored semi-transparent band)
     * - Synchronized with Piano Roll window (windowBeatStart/End)
     *
     * Sprint 14 Pro:
     * - Beat labels detailed (1.1, 1.2, 1.3, 1.4 for 4/4)
     * - Zoom adaptive labeling (hide labels when too dense)
     * - Measure labels always visible
     * - Beat labels show/hide based on zoom level
     */
    class PianoRollRuler : public juce::Component
    {
    public:
        PianoRollRuler(PianoRollStaffRenderer* staffRenderer);
        ~PianoRollRuler() override = default;

        // Component overrides
        void paint(juce::Graphics& g) override;

        // Sprint 14: Mouse interaction for drag handles
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;
        void mouseMove(const juce::MouseEvent& e) override;  // Cursor change

        // Loop region
        void setLoopRegion(double startBeat, double endBeat);
        void clearLoopRegion();
        void setLoopEnabled(bool enabled);
        bool isLoopEnabled() const { return loopEnabled; }

        // Window synchronization
        void setWindowBeatStart(double beat);
        void setWindowBeatEnd(double beat);

        // Time signature (default: 4/4)
        void setTimeSignature(int numerator, int denominator);
        int getBeatsPerMeasure() const { return timeSignatureNumerator; }

        // Sprint 14: Zoom level for adaptive labeling
        void setZoomLevel(float zoom);  // Controls label density

        // Sprint 14: Grid snapping for loop handles
        void setGridDivision(double division);  // Grid interval for snapping

        // Sprint 14: Callbacks for loop drag events
        std::function<void(double startBeat, double endBeat)> onLoopRegionChanged;

        // Sprint 14.1: Loop capture modes (from LoopControlsBar)
        void setLoopStartCaptureMode(bool active);
        void setLoopEndCaptureMode(bool active);

    private:
        // Rendering helpers
        void drawMeasureLabels(juce::Graphics& g);
        void drawBeatSubdivisions(juce::Graphics& g);
        void drawBeatLabels(juce::Graphics& g);  // Sprint 14: Beat labels (1.1, 1.2...)
        void drawLoopRegion(juce::Graphics& g);

        // Sprint 14: Zoom-adaptive visibility
        bool shouldShowBeatLabels() const;

        // Sprint 14: Drag handles helpers
        enum class DragHandle
        {
            None,
            Start,
            End,
            Body  // Drag entire loop region
        };

        DragHandle getHandleAtPosition(int x, int y) const;
        double snapToGrid(double beat) const;
        void drawDragHandles(juce::Graphics& g);

        // State
        PianoRollStaffRenderer* staffRenderer;

        double windowBeatStart;
        double windowBeatEnd;

        double loopStartBeat;
        double loopEndBeat;
        bool loopEnabled;

        int timeSignatureNumerator;
        int timeSignatureDenominator;

        float zoomLevel;  // Sprint 14: Adaptive labeling (default 1.0)

        // Sprint 14: Drag state
        DragHandle currentDragHandle;
        double dragStartBeat;
        double dragOffsetBeat;
        double gridSnap;  // Grid interval for snapping (0 = no snap)

        // Sprint 14.1: Loop capture modes
        bool loopStartCaptureMode;
        bool loopEndCaptureMode;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoRollRuler)
    };
}
