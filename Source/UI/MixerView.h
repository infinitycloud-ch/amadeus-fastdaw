#pragma once

// ============================================================================
// SPRINT 16: LEGACY MIXERVIEW DISABLED
// This component has been replaced by TrackGridView (Sprint 16)
// ============================================================================
#warning "Legacy MixerView disabled (Sprint 5) – replaced by TrackGridView"

#if 0  // Sprint 16: Entire file disabled

#include <JuceHeader.h>
#include "Theme.h"

// Forward declaration
namespace FastDAW { class Track; }
namespace FastDAW { class TrackGridView; }
namespace FastDAW { class AudioEngine; }

namespace FastDAW
{
    /**
     * MixerView - Horizontal rack container for mixer tracks
     *
     * Sprint 5:
     * - Displays 6-12 tracks in horizontal layout
     * - Horizontal scrollbar when tracks exceed viewport
     * - Manages solo exclusivity (only one track solo at a time)
     * - Each track is 200px wide column
     *
     * Layout:
     * ┌─────────────────────────────────────────────┐
     * │ [Track1] [Track2] [Track3] ... [TrackN]    │
     * │  200px    200px    200px        200px      │
     * └─────────────────────────────────────────────┘
     *           <- Horizontal Scroll ->
     */
    class MixerView : public juce::Component, public juce::ScrollBar::Listener
    {
    public:
        MixerView(AudioEngine* engine = nullptr);  // Sprint 15: AudioEngine for Loop Cells
        ~MixerView() override;

        // Track management
        void addTrack(const juce::String& name, Track* audioTrack);
        void removeTrack(int index);
        void clearTracks();

        // Access
        TrackGridView* getTrack(int index);
        int getNumTracks() const;

        // Solo management (exclusif)
        void handleSoloStateChanged(int trackIndex, bool soloed);

        // Sprint 6: Track selection management
        void handleTrackSelection(int trackIndex);
        int getSelectedTrackIndex() const;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        // Track storage
        std::vector<std::unique_ptr<TrackGridView>> tracks;

        // Sprint 6: Selection state
        int selectedTrackIndex;

        // Sprint 15: Backend connection for Loop Cells
        AudioEngine* audioEngine;  // Not owned

        // Scrolling
        juce::Viewport viewport;
        juce::Component tracksContainer;  // Container for all tracks
        juce::ScrollBar horizontalScrollBar;

        // Layout
        static constexpr int maxTracks = 12;
        static constexpr int defaultNumTracks = 6;

        // ScrollBar::Listener
        void scrollBarMoved(juce::ScrollBar* scrollBarThatHasMoved, double newRangeStart) override;

        // Layout helpers
        void updateTracksContainerSize();
        void layoutTracks();

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerView)
    };
}

#endif  // Sprint 16: End of disabled legacy MixerView
