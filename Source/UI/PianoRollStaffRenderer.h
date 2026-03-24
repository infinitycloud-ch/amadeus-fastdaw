#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    /**
     * PianoRollStaffRenderer - Renders musical staff notation
     *
     * Sprint 9:
     * - Draws 2 staves (treble clef + bass clef)
     * - 5 lines per staff
     * - Measure lines every 4 beats
     * - Static rendering (background layer)
     */
    class PianoRollStaffRenderer : public juce::Component
    {
    public:
        PianoRollStaffRenderer();
        ~PianoRollStaffRenderer() override = default;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;

        // Setters
        void setZoomFactor(float zoom);
        void setWindowBeatStart(double beatStart);
        void setWindowBeatEnd(double beatEnd);
        void setStaffLineColor(juce::Colour color);  // NEW: For theme system
        void setStaffLineOpacity(float opacity);     // SPRINT 48E: Staff lines visibility control
        float getStaffLineOpacity() const { return staffLineOpacity; }
        void setShowTrack2Staff(bool show); // SPRINT 41: Dynamic Staff Visibility
        void setShowTrack3Staff(bool show); // SPRINT 41: Dynamic Staff Visibility
        void setTempo(double newTempo);

        // Coordinate conversion
        int getNoteYPosition(int midiNoteNumber) const;
        int getNoteYPositionForTrack(int midiNoteNumber, int trackIndex) const; // SPRINT 39: Multi-staff
        double getBeatAtX(int x) const;
        int getXAtBeat(double beat) const;

        // Getters
        int getTrebleStaffY() const { return trebleStaffY; }
        int getBassStaffY() const { return bassStaffY; }
        int getTrack2StaffY() const { return track2StaffY; }
        int getTrack3StaffY() const { return track3StaffY; }

    private:
        // Layout
        int trebleStaffY;    // Top of treble staff
        int bassStaffY;      // Top of bass staff
        int track2StaffY;    // Top of Track 2 staff (Opus)
        int track3StaffY;    // Top of Track 3 staff (Kontakt)

        // Viewport
        float zoomFactor;
        double windowBeatStart;
        double windowBeatEnd;

        // Theme
        juce::Colour customStaffLineColor;  // NEW: Custom color from theme system
        bool useCustomStaffLineColor;       // NEW: Flag to use custom color
        float staffLineOpacity = 1.0f;      // SPRINT 48E: Staff lines opacity (0 = invisible, 1 = full)
        
        // Visibility
        bool showTrack2Staff;
        bool showTrack3Staff;

        // Drawing helpers
        void drawStaffLines(juce::Graphics& g, int staffY);
        void drawTrebleClef(juce::Graphics& g, int staffY);
        void drawBassClef(juce::Graphics& g, int staffY);
        void drawMeasureLines(juce::Graphics& g);

        double currentTempo = 120.0; // Added for tempo-aware rendering

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoRollStaffRenderer)
    };
}
