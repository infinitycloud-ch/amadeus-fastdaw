#pragma once

#include <JuceHeader.h>
#include "Theme.h"
#include "TrackPanel.h"
#include <vector>

// Forward declaration
namespace FastDAW { class AudioEngine; }

namespace FastDAW
{
    /**
     * TrackGridView - Horizontal grid of track panels
     *
     * Sprint 16: Track View
     * - Displays 6 TrackPanels in horizontal layout
     * - Each panel is ~200px wide (total 1200px min width)
     * - Simple fixed grid (no scroll for this sprint)
     * - Solo exclusivity management (only one track solo at a time)
     *
     * Layout (horizontal):
     * ┌──────────────────────────────────────────┐
     * │ [Track1] [Track2] [Track3] [Track4] ... │
     * │  200px    200px    200px    200px        │
     * └──────────────────────────────────────────┘
     */
    class TrackGridView : public juce::Component
    {
    public:
        TrackGridView(AudioEngine* engine);
        ~TrackGridView() override = default;

        // ========== COMPONENT OVERRIDES ==========

        void paint(juce::Graphics& g) override;
        void resized() override;

        // ========== TRACK ACCESS ==========

        TrackPanel* getTrackPanel(int index);
        int getNumTracks() const { return static_cast<int>(trackPanels.size()); }

        // ========== SOLO MANAGEMENT ==========

        void handleSoloChanged(int trackIndex, bool soloed);

    private:
        AudioEngine* audioEngine;  // Not owned

        // Track panels (6 by default)
        std::vector<std::unique_ptr<TrackPanel>> trackPanels;

        // Callbacks from TrackPanels
        void onTrackMuteChanged(int trackIndex, bool muted);
        void onTrackSoloChanged(int trackIndex, bool soloed);
        void onTrackArmChanged(int trackIndex, bool armed);
        void onTrackVolumeChanged(int trackIndex, float volume);

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackGridView)
    };
}
