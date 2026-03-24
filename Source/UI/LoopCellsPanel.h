#pragma once

#include <JuceHeader.h>
#include "LoopCellView.h"
#include <array>

// Forward declaration
namespace FastDAW { class AudioEngine; }

namespace FastDAW
{
    /**
     * LoopCellsPanel - Container for 4 Loop Cells per track
     *
     * Sprint 15: Loop Cells v1
     * - Displays 4 LoopCellView components (1-4)
     * - 60 FPS timer for position updates
     * - Delegates callbacks to AudioEngine backend
     * - Auto-updates cell states from backend
     *
     * Layout (vertical):
     * ┌──────────────┐
     * │  Cell 1      │
     * ├──────────────┤
     * │  Cell 2      │
     * ├──────────────┤
     * │  Cell 3      │
     * ├──────────────┤
     * │  Cell 4      │
     * └──────────────┘
     */
    class LoopCellsPanel : public juce::Component, private juce::Timer
    {
    public:
        LoopCellsPanel(int trackIndex, AudioEngine* engine);
        ~LoopCellsPanel() override;

        // ========== COMPONENT OVERRIDES ==========

        void paint(juce::Graphics& g) override;
        void resized() override;

        // ========== TIMER (60 FPS) ==========

        void timerCallback() override;

        // ========== TRACK INDEX ==========

        int getTrackIndex() const { return trackIndex; }
        void setTrackIndex(int index);

    private:
        // ========== CELLS ==========

        std::array<std::unique_ptr<LoopCellView>, 4> cells;

        // ========== BACKEND CONNECTION ==========

        int trackIndex;
        AudioEngine* audioEngine;  // Not owned

        // ========== CALLBACKS ==========

        void onCellTriggered(int cellIndex);
        void onCellArmRecord(int cellIndex);
        void onCellLengthChanged(int cellIndex, LoopCellView::LoopLength length);
        void onCellQuantizationChanged(int cellIndex, LoopCellView::Quantization quant);
        void onCellExportMidi(int cellIndex);  // Sprint F-bis: Export MIDI
        void onCellClear(int cellIndex);       // Clear recorded content
        void onCellSceneTagChanged(int cellIndex, int sceneTag);  // Sprint H: Scene Tags

        // ========== UPDATE HELPERS (60 FPS) ==========

        void updateCellStates();      // Poll backend for state changes
        void updateCellPositions();   // Poll backend for position updates

        // ========== UI-SIDE COUNTDOWN (SYNCED TO GLOBAL CLOCK) ==========
        // Tracks countdown state for each cell, synchronized with transport beat
        std::array<int, 4> uiCountdown;           // Current countdown value (4, 3, 2, 1, 0)
        std::array<double, 4> countdownStartBeat; // Global beat when countdown started (-1 = not active)
        std::array<double, 4> countdownEndBeat;   // Global beat when countdown ended (for grace period)
        std::array<bool, 4> pendingTrigger;       // True = trigger backend when countdown ends
        std::array<LoopCellView::State, 4> previousStates; // Track state changes

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopCellsPanel)
    };
}
