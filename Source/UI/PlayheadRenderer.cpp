#include "PlayheadRenderer.h"
#include "PianoRollStaffRenderer.h"
#include "ThemeManager.h" // SPRINT 36: Fix missing include

namespace FastDAW
{
    PlayheadRenderer::PlayheadRenderer(PianoRollStaffRenderer* staff)
        : staffRenderer(staff)
        , currentBeat(0.0)
        , targetBeat(0.0)
        , smoothedBeat(0.0)
        , windowBeatStart(0.0)
        , windowBeatEnd(16.0)
        , isDragging(false)
        , headerHeight(40)
    {
        setInterceptsMouseClicks(true, false);

        // SPRINT 48B: Non-opaque for true window transparency
        setOpaque(false);

        // Sprint 19: Start timer for smooth interpolation (60 FPS)
        startTimerHz(60);
    }

    PlayheadRenderer::~PlayheadRenderer()
    {
        stopTimer();
    }

    void PlayheadRenderer::paint(juce::Graphics& g)
    {
        if (!staffRenderer) return;

        // Use currentBeat for accuracy (or smoothedBeat for animation)
        double playheadBeat = currentBeat;
        
        // Is playhead visible?
        if (playheadBeat < windowBeatStart || playheadBeat > windowBeatEnd)
            return;

        int x = staffRenderer->getXAtBeat(playheadBeat);
        
        // Playhead Color: Orange (Cyberpunk) or Red (Recording)
        g.setColour(ThemeManager::getColor(ColorToken::AccentPrimary)); // Orange/Yellow

        // SPRINT 36: Constrain Playhead to Grand Staff (like Grid)
        // High C (C6, MIDI 84) to Low C (C2, MIDI 36)
        float yTop = (float)staffRenderer->getNoteYPosition(84) - 20.0f;
        
        // SPRINT 39: Extend Playhead to cover extra staves (Track 3 bottom)
        // Bottom of Track 3 (Treble staff bottom line + padding)
        // Track 3 is Index 2. Bottom line is E4 (64). Let's go a bit lower.
        float yBottom = (float)staffRenderer->getNoteYPositionForTrack(50, 2) + 20.0f; // D3
        
        // Clamp
        yTop = std::max(0.0f, yTop);
        yBottom = std::min((float)getHeight(), yBottom);

        // Draw Line
        g.drawLine((float)x, yTop, (float)x, yBottom, 2.0f); // Thicker line

        // Draw Triangle at Top (constrained)
        juce::Path triangle;
        triangle.addTriangle((float)x - 6.0f, yTop, (float)x + 6.0f, yTop, (float)x, yTop + 10.0f);
        g.fillPath(triangle);
    }

    void PlayheadRenderer::drawPlayheadLine(juce::Graphics& g, int playheadX)
    {
        // Legacy method (unused now that paint handles it)
    }

    void PlayheadRenderer::drawTriangleIndicator(juce::Graphics& g, int playheadX)
    {
        // Legacy method
    }

    void PlayheadRenderer::mouseDown(const juce::MouseEvent& event)
    {
        // Sprint 11: Click-to-jump
        // Ignore clicks in header area
        if (event.y < headerHeight)
            return;

        double clickedBeat = beatAtMouseX(event.x);

        // Clamp to valid range
        clickedBeat = juce::jlimit(0.0, 1000.0, clickedBeat);

        // Update playhead immediately
        setPlayheadBeat(clickedBeat);

        // Notify callback
        if (onPlayheadMoved)
            onPlayheadMoved(clickedBeat);

        isDragging = true;

        DBG("PlayheadRenderer: Click-to-jump to beat " + juce::String(clickedBeat, 2));

        repaint();
    }

    void PlayheadRenderer::mouseDrag(const juce::MouseEvent& event)
    {
        // Sprint 11: Scrubbing - drag playhead horizontally
        if (!isDragging)
            return;

        double draggedBeat = beatAtMouseX(event.x);

        // Clamp to valid range
        draggedBeat = juce::jlimit(0.0, 1000.0, draggedBeat);

        // Update playhead position
        setPlayheadBeat(draggedBeat);

        // Notify scrubbing callback (for audio preview if needed)
        if (onPlayheadScrubbing)
            onPlayheadScrubbing(draggedBeat);

        repaint();
    }

    void PlayheadRenderer::mouseUp(const juce::MouseEvent& event)
    {
        // Sprint 11: End scrubbing
        if (isDragging)
        {
            isDragging = false;

            // Notify release callback
            if (onPlayheadReleased)
                onPlayheadReleased();

            DBG("PlayheadRenderer: Scrubbing ended at beat " + juce::String(currentBeat, 2));
        }
    }

    void PlayheadRenderer::setPlayheadBeat(double beat)
    {
        // Sprint 20: Detect Loop Jump (backward movement)
        // If beat jumps backward significantly, snap smoothedBeat instantly to avoid "rewind" animation.
        if (beat < currentBeat - 0.1) // Tolerance for jitter
        {
            smoothedBeat = beat; // Snap!
        }

        currentBeat = beat;
        targetBeat = beat;

        // Sprint 19: If dragging, snap immediately (no smoothing during scrub)
        if (isDragging) {
            smoothedBeat = beat;
        }

        repaint();
    }

    void PlayheadRenderer::timerCallback()
    {
        // Sprint 19: Smooth interpolation (lerp with 0.3 factor = ~200ms smooth)
        // Skip smoothing if dragging (instant response)
        if (isDragging) {
            return;
        }

        double delta = targetBeat - smoothedBeat;
        double smoothFactor = 0.3;  // 30% per frame @ 60 FPS = smooth but responsive

        // Only interpolate if delta is significant (avoid micro-movements)
        if (std::abs(delta) > 0.001) {
            smoothedBeat += delta * smoothFactor;
            repaint();
        } else if (std::abs(delta) > 0.00001) {
            // Close enough to snap, but still moving - ALWAYS repaint for live mode
            smoothedBeat = targetBeat;
            repaint();  // CRITICAL FIX: repaint even when snapping (for continuous live animation)
        }
    }

    int PlayheadRenderer::getPlayheadX() const
    {
        if (!staffRenderer)
            return -1;

        // Sprint 19: Use smoothed beat for rendering (unless dragging)
        double beatToRender = isDragging ? currentBeat : smoothedBeat;
        return staffRenderer->getXAtBeat(beatToRender);
    }

    double PlayheadRenderer::beatAtMouseX(int mouseX) const
    {
        if (!staffRenderer)
            return 0.0;

        return staffRenderer->getBeatAtX(mouseX);
    }
}