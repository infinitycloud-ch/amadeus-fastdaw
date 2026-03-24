#pragma once

#include <JuceHeader.h>
#include "Theme.h"
#include "PianoRollStaffRenderer.h"
#include "../Core/PianoRollNote.h"
#include <vector>

namespace FastDAW
{
    // Piano Roll Color Themes (5 variants)
    enum class PianoRollColorTheme
    {
        FIRE,    // Portées jaunes, notes rouges/orange
        CYBER,   // Portées cyan, notes violettes
        MATRIX,  // Portées vertes, notes orange
        OCEAN,   // Portées bleues, notes jaunes
        MOZART   // Papier ancien, notes noires pure (classique vintage)
    };

    /**
     * PianoRollNotesRenderer - Renders MIDI notes on staff
     *
     * Sprint 9:
     * - Draws main track notes (filled, large)
     * - Draws overlay track notes (hollow, small, colored)
     * - Uses StaffRenderer for coordinate conversion
     */
    class PianoRollNotesRenderer : public juce::Component
    {
    public:
        // Internal Types (Public for helpers)
        enum class NoteType { Whole, Half, Quarter, Eighth, Sixteenth, Other };

        PianoRollNotesRenderer(PianoRollStaffRenderer* staffRenderer);
        ~PianoRollNotesRenderer() override = default;

        // Component overrides
        void paint(juce::Graphics& g) override;

        // Setters
        void setNotes(const std::vector<PianoRollNote>& newNotes);
        void setMainTrackIndex(int trackIndex);
        void setOverlayTracks(const std::vector<int>& overlayIndices);
        void setColorTheme(PianoRollColorTheme theme);  // NEW: Theme selector
        void setShowHoldLines(bool shouldShow);

    private:
        PianoRollStaffRenderer* staffRenderer;
        std::vector<PianoRollNote> notes;
        int mainTrackIndex;
        std::vector<int> overlayTracks;  // Max 3 overlay tracks
        PianoRollColorTheme currentTheme;  // NEW: Current color theme
        bool showHoldLines = true;

        // Drawing helpers
        void drawMainTrackNote(juce::Graphics& g, const PianoRollNote& note);
        void drawOverlayNote(juce::Graphics& g, const PianoRollNote& note, int overlayIndex);
        void drawNoteHead(juce::Graphics& g, int x, int y, int size, bool filled, juce::Colour color);

        // Theme color helpers
        juce::Colour getNoteColorForVelocity(int velocity) const;
        juce::Colour getStaffLineColor() const;

                // BEAMING ENGINE (Sprint 30)
                struct BeamGroup {
                    std::vector<const PianoRollNote*> notes; // Pointers to avoid copy
                    float avgY;
                    bool stemUp;
                };
                
                // SPRINT 41: Track beamed notes to disable flags
                std::set<const PianoRollNote*> beamedNotes;
                
                void drawBeams(juce::Graphics& g, const std::vector<PianoRollNote>& notes, int trackIndex);
                void drawBeamSegment(juce::Graphics& g, float x1, float y1, float x2, float y2, float beamWidth, juce::Colour color);
                
                // AUTO-RESTS (Sprint 30)
                void drawAutoRests(juce::Graphics& g, const std::vector<PianoRollNote>& notes, int trackIndex);
                
                void drawRhythmicMarker(juce::Graphics& g, int x, int y, juce::Colour color, NoteType type, bool stemUp, bool isBeamed);
        
                JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoRollNotesRenderer)    };
}
