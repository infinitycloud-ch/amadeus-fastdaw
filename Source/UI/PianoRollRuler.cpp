#include "PianoRollRuler.h"

namespace FastDAW
{
    PianoRollRuler::PianoRollRuler(PianoRollStaffRenderer* staff)
        : staffRenderer(staff)
        , windowBeatStart(0.0)
        , windowBeatEnd(16.0)
        , loopStartBeat(0.0)
        , loopEndBeat(0.0)
        , loopEnabled(false)
        , timeSignatureNumerator(4)
        , timeSignatureDenominator(4)
        , zoomLevel(1.0f)  // Sprint 14: Default zoom
        , currentDragHandle(DragHandle::None)
        , dragStartBeat(0.0)
        , dragOffsetBeat(0.0)
        , gridSnap(0.25)  // Sprint 14: Default Q16 snap (0.25 beat)
        , loopStartCaptureMode(false)  // Sprint 14.1
        , loopEndCaptureMode(false)    // Sprint 14.1
    {
    }

    void PianoRollRuler::paint(juce::Graphics& g)
    {
        // Background
        g.fillAll(Theme::getBackgroundDark());

        // Border bottom
        g.setColour(Theme::getBorderColor());
        g.drawLine(0.0f, static_cast<float>(getHeight() - 1),
                   static_cast<float>(getWidth()), static_cast<float>(getHeight() - 1),
                   1.0f);

        // Draw loop region first (background layer)
        if (loopEnabled)
            drawLoopRegion(g);

        // Draw beat subdivisions
        drawBeatSubdivisions(g);

        // Draw measure labels (on top)
        drawMeasureLabels(g);

        // Sprint 14: Draw beat labels if zoom allows
        if (shouldShowBeatLabels())
            drawBeatLabels(g);

        // Sprint 14: Draw drag handles for loop region
        if (loopEnabled && loopEndBeat > loopStartBeat)
            drawDragHandles(g);
    }

    void PianoRollRuler::drawMeasureLabels(juce::Graphics& g)
    {
        if (!staffRenderer)
            return;

        double beatsPerMeasure = static_cast<double>(timeSignatureNumerator);

        // Find first measure in window
        int firstMeasure = static_cast<int>(std::floor(windowBeatStart / beatsPerMeasure));
        int lastMeasure = static_cast<int>(std::ceil(windowBeatEnd / beatsPerMeasure)) + 1;  // SPRINT 1: +1 margin to cover full width

        g.setColour(Theme::getTextColor());
        g.setFont(juce::FontOptions(16.0f));  // +2pt

        for (int measure = firstMeasure; measure <= lastMeasure; ++measure)
        {
            double beatPosition = measure * beatsPerMeasure;
            int x = staffRenderer->getXAtBeat(beatPosition);

            // Only draw if visible
            if (x >= 0 && x < getWidth())
            {
                juce::String label = juce::String(measure + 1); // 1-based
                g.drawText(label, x + 2, 2, 40, 20, juce::Justification::left);
            }
        }
    }

    void PianoRollRuler::drawBeatSubdivisions(juce::Graphics& g)
    {
        if (!staffRenderer)
            return;

        double beatsPerMeasure = static_cast<double>(timeSignatureNumerator);

        // Find first beat in window
        int firstBeat = static_cast<int>(std::floor(windowBeatStart));
        int lastBeat = static_cast<int>(std::ceil(windowBeatEnd)) + 2;  // SPRINT 1: +2 margin to cover full width

        for (int beat = firstBeat; beat <= lastBeat; ++beat)
        {
            double beatPosition = static_cast<double>(beat);
            int x = staffRenderer->getXAtBeat(beatPosition);

            if (x >= 0 && x < getWidth())
            {
                // Measure line (every beatsPerMeasure beats) - thick
                if (beat % static_cast<int>(beatsPerMeasure) == 0)
                {
                    g.setColour(Theme::getTextColor().withAlpha(0.5f));
                    g.drawLine(static_cast<float>(x), 24.0f,
                              static_cast<float>(x), static_cast<float>(getHeight()),
                              2.0f);
                }
                // Beat line - thin
                else
                {
                    g.setColour(Theme::getTextColorDim().withAlpha(0.3f));
                    g.drawLine(static_cast<float>(x), 28.0f,
                              static_cast<float>(x), static_cast<float>(getHeight()),
                              1.0f);
                }
            }
        }
    }

    void PianoRollRuler::drawLoopRegion(juce::Graphics& g)
    {
        if (!staffRenderer)
            return;

        if (loopEndBeat <= loopStartBeat)
            return; // Invalid loop

        int startX = staffRenderer->getXAtBeat(loopStartBeat);
        int endX = staffRenderer->getXAtBeat(loopEndBeat);

        // Clamp to visible area
        startX = juce::jlimit(0, getWidth(), startX);
        endX = juce::jlimit(0, getWidth(), endX);

        if (endX > startX)
        {
            // Semi-transparent colored band
            g.setColour(Theme::getAccentPrimary().withAlpha(0.2f));
            g.fillRect(startX, 0, endX - startX, getHeight());

            // Border lines
            g.setColour(Theme::getAccentPrimary().withAlpha(0.8f));
            g.drawLine(static_cast<float>(startX), 0.0f,
                      static_cast<float>(startX), static_cast<float>(getHeight()),
                      2.0f);
            g.drawLine(static_cast<float>(endX), 0.0f,
                      static_cast<float>(endX), static_cast<float>(getHeight()),
                      2.0f);
        }
    }

    void PianoRollRuler::setLoopRegion(double startBeat, double endBeat)
    {
        loopStartBeat = startBeat;
        loopEndBeat = endBeat;
        repaint();
    }

    void PianoRollRuler::clearLoopRegion()
    {
        loopStartBeat = 0.0;
        loopEndBeat = 0.0;
        loopEnabled = false;
        repaint();
    }

    void PianoRollRuler::setLoopEnabled(bool enabled)
    {
        loopEnabled = enabled;
        repaint();
    }

    void PianoRollRuler::setWindowBeatStart(double beat)
    {
        windowBeatStart = beat;
        repaint();
    }

    void PianoRollRuler::setWindowBeatEnd(double beat)
    {
        windowBeatEnd = beat;
        repaint();
    }

    void PianoRollRuler::setTimeSignature(int numerator, int denominator)
    {
        timeSignatureNumerator = numerator;
        timeSignatureDenominator = denominator;
        repaint();
    }

    // ========== SPRINT 14: PRO FEATURES ==========

    void PianoRollRuler::setZoomLevel(float zoom)
    {
        zoomLevel = zoom;
        repaint();
    }

    bool PianoRollRuler::shouldShowBeatLabels() const
    {
        // Sprint 14: Show beat labels only when zoomed in enough
        // Calculate beats per pixel
        double windowSize = windowBeatEnd - windowBeatStart;
        double pixelsPerBeat = static_cast<double>(getWidth()) / windowSize;

        // Show beat labels if we have at least 40 pixels per beat
        return pixelsPerBeat >= 40.0;
    }

    void PianoRollRuler::drawBeatLabels(juce::Graphics& g)
    {
        // Sprint 14: Draw detailed beat labels (1.1, 1.2, 1.3, 1.4...)
        if (!staffRenderer)
            return;

        double beatsPerMeasure = static_cast<double>(timeSignatureNumerator);

        // Find first beat in window
        int firstBeat = static_cast<int>(std::floor(windowBeatStart));
        int lastBeat = static_cast<int>(std::ceil(windowBeatEnd)) + 2;  // SPRINT 1: +2 margin to cover full width

        g.setColour(Theme::getTextColorDim());
        g.setFont(juce::FontOptions(Theme::fontSizeSmall));

        for (int beatIndex = firstBeat; beatIndex <= lastBeat; ++beatIndex)
        {
            double beat = static_cast<double>(beatIndex);

            // Skip if beat is on measure boundary (already has measure label)
            if (std::fmod(beat, beatsPerMeasure) < 0.001)
                continue;

            int x = staffRenderer->getXAtBeat(beat);

            if (x >= 0 && x < getWidth())
            {
                // Calculate measure and beat within measure
                int measure = static_cast<int>(std::floor(beat / beatsPerMeasure)) + 1;
                int beatInMeasure = static_cast<int>(std::fmod(beat, beatsPerMeasure)) + 1;

                // Format: "1.2" (measure.beat)
                juce::String label = juce::String(measure) + "." + juce::String(beatInMeasure);

                // Draw label centered at beat position
                int labelWidth = 40;
                g.drawText(label,
                          x - labelWidth / 2, 20,
                          labelWidth, 15,
                          juce::Justification::centred);
            }
        }
    }

    // ========== SPRINT 14: LOOP ENGINE 2.0 (DRAG HANDLES) ==========

    void PianoRollRuler::setGridDivision(double division)
    {
        gridSnap = division;
    }

    PianoRollRuler::DragHandle PianoRollRuler::getHandleAtPosition(int x, int y) const
    {
        if (!staffRenderer || !loopEnabled || loopEndBeat <= loopStartBeat)
            return DragHandle::None;

        int startX = staffRenderer->getXAtBeat(loopStartBeat);
        int endX = staffRenderer->getXAtBeat(loopEndBeat);

        constexpr int handleWidth = 8;

        // Check start handle
        if (std::abs(x - startX) <= handleWidth)
            return DragHandle::Start;

        // Check end handle
        if (std::abs(x - endX) <= handleWidth)
            return DragHandle::End;

        // Check body (middle of loop region)
        if (x > startX && x < endX)
            return DragHandle::Body;

        return DragHandle::None;
    }

    double PianoRollRuler::snapToGrid(double beat) const
    {
        if (gridSnap <= 0.0)
            return beat;  // No snapping

        return std::round(beat / gridSnap) * gridSnap;
    }

    void PianoRollRuler::drawDragHandles(juce::Graphics& g)
    {
        if (!staffRenderer)
            return;

        int startX = staffRenderer->getXAtBeat(loopStartBeat);
        int endX = staffRenderer->getXAtBeat(loopEndBeat);

        constexpr int handleWidth = 6;
        constexpr int handleHeight = 12;

        // Draw start handle (triangle pointing right)
        juce::Path startHandle;
        startHandle.addTriangle(
            static_cast<float>(startX), static_cast<float>(getHeight() / 2 - handleHeight / 2),
            static_cast<float>(startX), static_cast<float>(getHeight() / 2 + handleHeight / 2),
            static_cast<float>(startX + handleWidth), static_cast<float>(getHeight() / 2)
        );

        g.setColour(Theme::getAccentPrimary().withAlpha(0.9f));
        g.fillPath(startHandle);

        // Draw end handle (triangle pointing left)
        juce::Path endHandle;
        endHandle.addTriangle(
            static_cast<float>(endX), static_cast<float>(getHeight() / 2 - handleHeight / 2),
            static_cast<float>(endX), static_cast<float>(getHeight() / 2 + handleHeight / 2),
            static_cast<float>(endX - handleWidth), static_cast<float>(getHeight() / 2)
        );

        g.setColour(Theme::getAccentPrimary().withAlpha(0.9f));
        g.fillPath(endHandle);
    }

    void PianoRollRuler::mouseDown(const juce::MouseEvent& e)
    {
        if (!staffRenderer)
            return;

        // Sprint 14.1: Priority 1 - Loop capture mode (before drag handles)
        if (loopStartCaptureMode)
        {
            double clickedBeat = staffRenderer->getBeatAtX(e.x);
            loopStartBeat = snapToGrid(clickedBeat);

            // Auto-create region with default 4-beat length if no end set
            if (loopEndBeat <= loopStartBeat)
                loopEndBeat = loopStartBeat + 4.0;

            setLoopEnabled(true);
            loopStartCaptureMode = false;  // Auto-deactivate
            repaint();

            // Notify callback
            if (onLoopRegionChanged)
                onLoopRegionChanged(loopStartBeat, loopEndBeat);

            DBG("Ruler: Loop Start captured at beat " + juce::String(loopStartBeat, 2));
            return;
        }

        if (loopEndCaptureMode)
        {
            double clickedBeat = staffRenderer->getBeatAtX(e.x);
            loopEndBeat = snapToGrid(clickedBeat);

            // Ensure end > start
            if (loopEndBeat <= loopStartBeat)
                loopEndBeat = loopStartBeat + 4.0;

            setLoopEnabled(true);
            loopEndCaptureMode = false;  // Auto-deactivate
            repaint();

            // Notify callback
            if (onLoopRegionChanged)
                onLoopRegionChanged(loopStartBeat, loopEndBeat);

            DBG("Ruler: Loop End captured at beat " + juce::String(loopEndBeat, 2));
            return;
        }

        // Sprint 14: Priority 2 - Drag handles (if not in capture mode)
        currentDragHandle = getHandleAtPosition(e.x, e.y);

        if (currentDragHandle != DragHandle::None)
        {
            dragStartBeat = staffRenderer->getBeatAtX(e.x);

            if (currentDragHandle == DragHandle::Body)
            {
                // Store offset for body drag
                dragOffsetBeat = dragStartBeat - loopStartBeat;
            }
        }
    }

    void PianoRollRuler::mouseDrag(const juce::MouseEvent& e)
    {
        if (currentDragHandle == DragHandle::None || !staffRenderer)
            return;

        double currentBeat = staffRenderer->getBeatAtX(e.x);
        double snappedBeat = snapToGrid(currentBeat);

        if (currentDragHandle == DragHandle::Start)
        {
            // Drag start handle
            loopStartBeat = juce::jlimit(0.0, loopEndBeat - 1.0, snappedBeat);
            repaint();

            // Notify callback
            if (onLoopRegionChanged)
                onLoopRegionChanged(loopStartBeat, loopEndBeat);
        }
        else if (currentDragHandle == DragHandle::End)
        {
            // Drag end handle
            loopEndBeat = juce::jlimit(loopStartBeat + 1.0, 1000.0, snappedBeat);
            repaint();

            // Notify callback
            if (onLoopRegionChanged)
                onLoopRegionChanged(loopStartBeat, loopEndBeat);
        }
        else if (currentDragHandle == DragHandle::Body)
        {
            // Drag entire loop region
            double newStart = snappedBeat - dragOffsetBeat;
            double loopLength = loopEndBeat - loopStartBeat;

            newStart = juce::jlimit(0.0, 1000.0 - loopLength, newStart);

            loopStartBeat = newStart;
            loopEndBeat = newStart + loopLength;
            repaint();

            // Notify callback
            if (onLoopRegionChanged)
                onLoopRegionChanged(loopStartBeat, loopEndBeat);
        }
    }

    void PianoRollRuler::mouseUp(const juce::MouseEvent& e)
    {
        currentDragHandle = DragHandle::None;
        repaint();
    }

    void PianoRollRuler::mouseMove(const juce::MouseEvent& e)
    {
        // Change cursor based on handle hover
        DragHandle handle = getHandleAtPosition(e.x, e.y);

        if (handle == DragHandle::Start || handle == DragHandle::End)
        {
            setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
        }
        else if (handle == DragHandle::Body)
        {
            setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        }
        else
        {
            setMouseCursor(juce::MouseCursor::NormalCursor);
        }
    }

    // ========== SPRINT 14.1: LOOP CAPTURE MODES ==========

    void PianoRollRuler::setLoopStartCaptureMode(bool active)
    {
        loopStartCaptureMode = active;

        // Disable end mode (exclusive)
        if (active)
            loopEndCaptureMode = false;

        DBG("Ruler: Loop Start capture mode " + juce::String(active ? "ACTIVE" : "INACTIVE"));
    }

    void PianoRollRuler::setLoopEndCaptureMode(bool active)
    {
        loopEndCaptureMode = active;

        // Disable start mode (exclusive)
        if (active)
            loopStartCaptureMode = false;

        DBG("Ruler: Loop End capture mode " + juce::String(active ? "ACTIVE" : "INACTIVE"));
    }
}
