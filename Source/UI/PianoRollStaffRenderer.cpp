#include "PianoRollStaffRenderer.h"
#include "ThemeManager.h"

namespace FastDAW
{
    PianoRollStaffRenderer::PianoRollStaffRenderer()
        : trebleStaffY(150)  // INCREASED: More space for high notes (was 50)
        , bassStaffY(0)  // Will be calculated in resized()
        , zoomFactor(1.0f)
        , windowBeatStart(0.0)
        , windowBeatEnd(16.0)
        , customStaffLineColor(juce::Colour(0xFF00FFFF))  // Default: Cyan
        , useCustomStaffLineColor(false)  // Default: Use ThemeManager
        , showTrack2Staff(true)
        , showTrack3Staff(true)
    {
        // SPRINT 20: Transparent background (Stripes drawn by GridRenderer below)
        setOpaque(false);
    }

    void PianoRollStaffRenderer::paint(juce::Graphics& g)
    {
        // Draw treble staff (clé de sol)
        drawStaffLines(g, trebleStaffY);
        drawTrebleClef(g, trebleStaffY);

        // Draw bass staff (clé de fa)
        drawStaffLines(g, bassStaffY);
        drawBassClef(g, bassStaffY);

        // SPRINT 39: Extra Staves for Multi-Track View
        // Track 2 (Opus)
        if (showTrack2Staff) {
            drawStaffLines(g, track2StaffY);
            // Label/Clef for Track 2 REMOVED (User request)
        }

        // Track 3 (Kontakt)
        if (showTrack3Staff) {
            drawStaffLines(g, track3StaffY);
            // Label/Clef for Track 3 REMOVED (User request)
        }
    }

    void PianoRollStaffRenderer::resized()
    {
        // Calculate bass staff position
        int staffHeight = Theme::staffLinesPerStaff * Theme::staffLineSpacing;
        bassStaffY = trebleStaffY + staffHeight + Theme::spaceBetweenStaves;
        
        // SPRINT 39: Calculate extra staves positions
        // Gap between instruments (larger than between grand staff staves)
        int instrumentGap = 80; 
        
        track2StaffY = bassStaffY + staffHeight + instrumentGap;
        track3StaffY = track2StaffY + staffHeight + instrumentGap;
    }

    void PianoRollStaffRenderer::setZoomFactor(float zoom)
    {
        zoomFactor = juce::jlimit(Theme::minZoom, Theme::maxZoom, zoom);
        repaint();
    }

    void PianoRollStaffRenderer::setWindowBeatStart(double beatStart)
    {
        windowBeatStart = beatStart;
        repaint();
    }

    void PianoRollStaffRenderer::setWindowBeatEnd(double beatEnd)
    {
        windowBeatEnd = beatEnd;
        repaint();
    }

    void PianoRollStaffRenderer::setStaffLineColor(juce::Colour color)
    {
        customStaffLineColor = color;
        useCustomStaffLineColor = true;
        repaint();
    }

    void PianoRollStaffRenderer::setStaffLineOpacity(float opacity)
    {
        // Now accepts 0.0-3.0 range for brightness control (>1.0 = brighter)
        staffLineOpacity = juce::jlimit(0.0f, 3.0f, opacity);
        repaint();
    }

    void PianoRollStaffRenderer::setShowTrack2Staff(bool show)
    {
        showTrack2Staff = show;
        repaint();
    }

    void PianoRollStaffRenderer::setShowTrack3Staff(bool show)
    {
        showTrack3Staff = show;
        repaint();
    }

    void PianoRollStaffRenderer::setTempo(double newTempo)
    {
        if (currentTempo != newTempo)
        {
            currentTempo = newTempo;
            repaint();
        }
    }

    // Helper for Diatonic Step (0-6 per octave)
    static int getDiatonicStep(int midiNote) {
        // C=0, C#=0, D=1, D#=1, E=2, F=3, F#=3, G=4, G#=4, A=5, A#=5, B=6
        static const int offsets[] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
        int octave = midiNote / 12;
        int note = midiNote % 12;
        return octave * 7 + offsets[note];
    }

    int PianoRollStaffRenderer::getNoteYPosition(int midiNoteNumber) const
    {
        // MIDI note to staff position conversion (Diatonic)
        int noteStep = getDiatonicStep(midiNoteNumber);

        if (midiNoteNumber >= 60)  // Treble Staff Context
        {
            // Reference: Bottom Line (Index 4) is E4 (MIDI 64)
            int refStep = getDiatonicStep(64); // E4
            int bottomLineY = trebleStaffY + (4 * Theme::staffLineSpacing);
            
            // Difference in visual steps (line/space units)
            int stepDiff = noteStep - refStep;
            
            // Higher pitch -> Lower Y
            return bottomLineY - (stepDiff * (Theme::staffLineSpacing / 2));
        }
        else
        {
            // Bass Staff Context
            // Reference: Bottom Line is G2 (MIDI 43)
            int refStep = getDiatonicStep(43); // G2
            int bottomLineY = bassStaffY + (4 * Theme::staffLineSpacing);
            
            int stepDiff = noteStep - refStep;
            
            return bottomLineY - (stepDiff * (Theme::staffLineSpacing / 2));
        }
    }

    int PianoRollStaffRenderer::getNoteYPositionForTrack(int midiNoteNumber, int trackIndex) const
    {
        // SPRINT 39: Multi-staff positioning
        
        if (trackIndex == 0) {
            // Main Track (Grand Staff)
            return getNoteYPosition(midiNoteNumber);
        }
        
        // Helper for single staff positioning (Treble Clef default)
        auto getPos = [&](int staffY) {
            // Reference: Bottom Line is E4 (MIDI 64)
            int noteStep = getDiatonicStep(midiNoteNumber);
            int refStep = getDiatonicStep(64); // E4
            int bottomLineY = staffY + (4 * Theme::staffLineSpacing);
            int stepDiff = noteStep - refStep;
            return bottomLineY - (stepDiff * (Theme::staffLineSpacing / 2));
        };

        if (trackIndex == 1) return getPos(track2StaffY); // Opus
        if (trackIndex == 2) return getPos(track3StaffY); // Kontakt
        
        return getNoteYPosition(midiNoteNumber); // Fallback
    }

    double PianoRollStaffRenderer::getBeatAtX(int x) const
    {
        // Adjust pixelsPerBeat based on currentTempo relative to a base tempo (e.g., 120 BPM)
        float basePixelsPerBeat = Theme::pixelsPerBeat;
        float effectivePixelsPerBeat = basePixelsPerBeat * (currentTempo / 120.0); // Assuming 120 BPM is the base

        float pixelsPerBeat = effectivePixelsPerBeat * zoomFactor;
        return windowBeatStart + (x / pixelsPerBeat);
    }

    int PianoRollStaffRenderer::getXAtBeat(double beat) const
    {
        // Adjust pixelsPerBeat based on currentTempo relative to a base tempo (e.g., 120 BPM)
        float basePixelsPerBeat = Theme::pixelsPerBeat;
        float effectivePixelsPerBeat = basePixelsPerBeat * (currentTempo / 120.0); // Assuming 120 BPM is the base

        float pixelsPerBeat = effectivePixelsPerBeat * zoomFactor;
        return static_cast<int>((beat - windowBeatStart) * pixelsPerBeat);
    }

    void PianoRollStaffRenderer::drawStaffLines(juce::Graphics& g, int staffY)
    {
        // SPRINT 48E: If opacity is 0, skip drawing entirely
        if (staffLineOpacity < 0.01f)
            return;

        // NEW: Use theme system color if set, otherwise fallback to ThemeManager
        juce::Colour lineColor;

        if (useCustomStaffLineColor) {
            // THEME SYSTEM: Use color from PianoRollNotesRenderer theme
            lineColor = customStaffLineColor;
        }
        else if (ThemeManager::getTheme() == ThemeId::Cyberpunk) {
            // CYBERPUNK: Cyan glow lines with BETTER visibility
            lineColor = ThemeManager::getColor(ColorToken::PianoRollGridLine);
            if (lineColor.getAlpha() < 100) {
                lineColor = lineColor.withAlpha(0.75f);  // INCREASED: Much more visible (was 0.4f)
            }
        } else {
            // Light mode: Standard grid line color
            lineColor = ThemeManager::getColor(ColorToken::PianoRollGridLine);
        }

        // SPRINT 48F: Extended brightness control (0.0 - 3.0)
        // Values > 1.0 make lines BRIGHTER (more opaque + thicker + whiter)
        float alphaMultiplier = juce::jmin(1.0f, staffLineOpacity);  // Cap alpha at 1.0
        float brightnessBoost = juce::jmax(0.0f, staffLineOpacity - 1.0f);  // Extra brightness (0-2 range)

        // Apply alpha (0.0-1.0 range)
        lineColor = lineColor.withMultipliedAlpha(alphaMultiplier);

        // If brightness > 1.0, blend towards white for extra visibility
        if (brightnessBoost > 0.0f) {
            float whiteBlend = juce::jmin(1.0f, brightnessBoost / 2.0f);  // Max 100% white at 3.0
            lineColor = lineColor.interpolatedWith(juce::Colours::white, whiteBlend * 0.7f);
        }

        // Line thickness: base 1.2px, scale up with brightness boost (up to 3.5px at max)
        float lineThickness = 1.2f + (brightnessBoost * 1.15f);

        // FIX: Use full component width
        int width = getWidth();

        for (int i = 0; i < Theme::staffLinesPerStaff; ++i)
        {
            int y = staffY + (i * Theme::staffLineSpacing);

            // Draw staff lines with dynamic thickness
            g.setColour(lineColor);
            g.drawLine(0.0f, static_cast<float>(y),
                      static_cast<float>(width), static_cast<float>(y),
                      lineThickness);
        }
    }

    void PianoRollStaffRenderer::drawTrebleClef(juce::Graphics& g, int staffY)
    {
        // UI-CP-01: Use TextSecondary token for clef
        g.setColour(ThemeManager::getColor(ColorToken::TextSecondary));
        g.setFont(juce::FontOptions(26.0f, juce::Font::bold));  // +2pt

        // Draw "G" as placeholder for treble clef symbol REMOVED (User request)
        // Future: Draw actual treble clef SVG
    }

    void PianoRollStaffRenderer::drawBassClef(juce::Graphics& g, int staffY)
    {
        // UI-CP-01: Use TextSecondary token for clef
        g.setColour(ThemeManager::getColor(ColorToken::TextSecondary));
        g.setFont(juce::FontOptions(26.0f, juce::Font::bold));  // +2pt

        // Draw "F" as placeholder for bass clef symbol REMOVED (User request)
    }

    void PianoRollStaffRenderer::drawMeasureLines(juce::Graphics& g)
    {
        // HOTFIX: Vertical lines with better colors (#333A44 faible)
        auto lineColor = ThemeManager::getTheme() == ThemeId::Cyberpunk
                        ? juce::Colour(0xFF333A44)  // HOTFIX: Vertical lines dark mode
                        : ThemeManager::getColor(ColorToken::PianoRollGridLine);

        int height = getHeight();
        float pixelsPerBeat = Theme::pixelsPerBeat * zoomFactor;

        // Draw measure line every 4 beats (assuming 4/4 time)
        int startMeasure = static_cast<int>(windowBeatStart / 4.0) - 1;
        int endMeasure = static_cast<int>(windowBeatEnd / 4.0) + 10;  // Extend far right

        for (int measure = startMeasure; measure <= endMeasure; ++measure)
        {
            double beat = measure * 4.0;
            int x = getXAtBeat(beat);

            // Draw even beyond current width
            if (x >= -100 && x < getWidth() * 2)
            {
                // HOTFIX: Single vertical line (no major/minor distinction)
                g.setColour(lineColor);
                g.drawLine(static_cast<float>(x), 0.0f,
                          static_cast<float>(x), static_cast<float>(height),
                          measure == 0 ? 2.0f : 1.0f);  // Thicker line at start
            }
        }
    }
}
