#pragma once

#include <JuceHeader.h>
#include "Theme.h"
#include "PianoRollStaffRenderer.h"
#include "PianoRollNotesRenderer.h"
#include "PlayheadRenderer.h"  // Sprint 11: Dedicated playhead renderer
#include "PianoRollRuler.h"    // Sprint 12: Ruler component
#include "GridRenderer.h"      // Sprint 12: Grid overlay
#include "LoopControlsBar.h"   // Sprint 12: Loop controls
#include <vector>

// Forward declarations
namespace FastDAW { class AudioEngine; }

namespace FastDAW
{
    /**
     * PianoRollComponent - Main piano roll container
     *
     * Sprint 9 MVP:
     * - 2 staff notation (treble + bass clefs)
     * - Read-only visualization (no editing)
     * - Scroll vertical (mouse wheel)
     * - Zoom horizontal (slider)
     * - Up to 4 tracks overlay
     * - 30 FPS refresh from backend
     *
     * Sprint 10 Live:
     * - 60 FPS refresh (30→60)
     * - Animated Playhead (vertical line)
     * - Follow mode (auto-scroll horizontal)
     * - Live notes merged with recorded notes
     * - Follow OFF/Center/Right modes
     *
     * Sprint 11 Advanced:
     * - PlayheadRenderer (dedicated component)
     * - Scrubbing (drag playhead)
     * - TransportBar (Play/Stop/Pause)
     * - Real MidiTimeline integration
     *
     * Sprint 12 Loop & Grid:
     * - PianoRollRuler (measures, beats, loop region)
     * - GridRenderer (quantization grid overlay)
     * - LoopControlsBar (Set Start/End, Clear, Enable)
     * - Track highlight (On-Air visual)
     *
     * Layout:
     * ┌─────────────────────────────────────────────────┐
     * │ [Header] Zoom: [slider] Tracks: [▼][☐☐☐] Follow:│
     * ├─────────────────────────────────────────────────┤
     * │ LoopControlsBar (40px)                          │
     * ├─────────────────────────────────────────────────┤
     * │ PianoRollRuler (40px)                           │
     * ├─────────────────────────────────────────────────┤
     * │ Grid + Staff + Notes + PlayheadRenderer         │
     * └─────────────────────────────────────────────────┘
     */
    class PianoRollComponent : public juce::Component, private juce::Timer
    {
    public:
        PianoRollComponent(AudioEngine* engine);  // Sprint 10: Backend integration
        ~PianoRollComponent() override;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;
        void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
        void mouseDown(const juce::MouseEvent& event) override;  // Sprint 14.1: Loop capture clicks

        // Backend interface (to be connected)
        void refreshFromBackend();  // Sprint 9: Called from timer

        // Sprint 11: Playhead control (delegated to PlayheadRenderer)
        void setPlayheadBeat(double beat);  // Update playhead position
        double getPlayheadBeat() const;     // Get current playhead position

        // Sprint 12: Loop controls access (for MainWindow callbacks)
        LoopControlsBar* getLoopControlsBar() const { return loopControlsBar.get(); }

        // Sprint 12: Grid settings (from backend)
        void setGridDivision(GridRenderer::GridDivision division);
        void setTripletMode(bool enabled);

        // Sprint 12: Loop region update (from backend)
        void updateLoopRegion(double startBeat, double endBeat, bool enabled);

        // Sprint 14.1: Loop capture modes (click-to-set)
        void setLoopStartMode(bool active);  // Toggle start capture mode
        void setLoopEndMode(bool active);    // Toggle end capture mode

        // Sprint 20: Zoom & Navigation Improvements
        void setWindowCenterBeat(double centerBeat, double windowLengthBeats);
        void setShowDebugWindowBounds(bool shouldShow);

        // Sprint 22: Global Theme Sync
        void updateThemeFromGlobal();

        // SPRINT 48B: Get background opacity for window transparency
        float getBackgroundOpacity() const { return static_cast<float>(opacitySlider.getValue()); }

    private:
        // ========== HEADER CONTROLS ==========

        juce::Label zoomLabel;
        juce::Slider zoomSlider;
        juce::Label tracksLabel;
        juce::ComboBox mainTrackSelector;
        juce::ToggleButton overlayTrack1;
        juce::ToggleButton overlayTrack2;
        juce::ToggleButton overlayTrack3;
        juce::ComboBox followModeSelector;  // Sprint 10: Follow OFF/Center/Right
        juce::Label themeLabel;             // NEW: Theme selector label
        juce::ComboBox themeSelector;       // NEW: Theme dropdown (FIRE/CYBER/MATRIX/OCEAN/MOZART)
        
        // SPRINT 36: Ruler Toggle
        juce::ToggleButton rulerToggle;
        
        // SPRINT 36: Header Collapse
        juce::TextButton collapseButton;
        bool isHeaderCollapsed;

        juce::ToggleButton holdLinesToggle;

        // SPRINT 48: Background controls
        juce::Slider opacitySlider;
        juce::Label opacityLabel;
        juce::TextButton loadBgButton;
        juce::TextButton clearBgButton;  // SPRINT 48B: Clear background image
        juce::Slider bgZoomSlider;       // SPRINT 48C: Background image zoom
        juce::Label bgZoomLabel;
        juce::Slider brightnessSlider;   // SPRINT 48D: Background image brightness
        juce::Label brightnessLabel;
        juce::Slider contrastSlider;     // SPRINT 48D: Background image contrast
        juce::Label contrastLabel;
        juce::Slider staffOpacitySlider;  // SPRINT 48E: Staff lines opacity
        juce::Label staffOpacityLabel;

        // ========== RENDERERS ==========

        std::unique_ptr<PianoRollStaffRenderer> staffRenderer;
        std::unique_ptr<PianoRollNotesRenderer> notesRenderer;
        std::unique_ptr<PlayheadRenderer> playheadRenderer;  // Sprint 11: Dedicated playhead

        // ========== SPRINT 12: LOOP & GRID COMPONENTS ==========

        std::unique_ptr<LoopControlsBar> loopControlsBar;  // Loop controls bar
        std::unique_ptr<PianoRollRuler> ruler;             // Ruler with measures/loop
        std::unique_ptr<GridRenderer> gridRenderer;        // Quantization grid overlay

        // Sprint 14.1: Loop capture handled by ruler (no local state needed)

        // ========== VIEWPORT STATE ==========

        double windowBeatStart;
        double windowBeatEnd;
        float currentZoom;
        bool showHoldLines = true;

        // ========== SPRINT 10/11: FOLLOW MODE ==========

        bool followModeEnabled;      // Auto-scroll enabled/disabled

        // ========== SPRINT 10: BACKEND CONNECTION ==========

        AudioEngine* audioEngine;  // Backend reference (not owned)

        // ========== LIVE MODE PLAYHEAD ==========

        double liveModeStartTime;  // Timestamp when live mode started (for real-time playhead)

        // SPRINT 49: MIDI-triggered scroll mode
        // When true, playhead only advances when there's MIDI activity
        bool midiScrollMode = false;  // Default OFF: enabled when "Follow: MIDI" mode is selected
        double lastMidiActivityBeat = 0.0;  // Last beat where we had active notes
        double lastMidiActivityTime = 0.0;  // Time when we last detected MIDI activity
        static constexpr double midiScrollGracePeriod = 2.0;  // Seconds to keep scrolling after last note

        // ========== TRACK SELECTION ==========

        int mainTrackIndex;
        std::vector<int> overlayTrackIndices;

        // ========== CALLBACKS ==========

        void zoomSliderChanged();
        void mainTrackSelectorChanged();
        void overlayTrackToggled();
        void followModeToggled();  // Sprint 10: Follow ON/OFF
        void themeSelectorChanged(); // NEW: Theme dropdown callback
        void timerCallback() override;

        // ========== HELPERS ==========

        void updateRenderers();
        void updateFollowMode();     // Sprint 10: Auto-scroll logic

        // SPRINT 43: Pitch Detection Smoothing
        // Stores the last valid note for each overlay track to bridge dropout gaps
        std::map<int, PianoRollNote> smoothedOverlayNotes;
        // Counts how many frames a note has been missing (for dropout timeout)
        std::map<int, int> overlayNoteDropoutFrames;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoRollComponent)
    };
}
