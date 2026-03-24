#pragma once

#include <JuceHeader.h>
#include "Theme.h"
#include "VUMeterComponent.h"
#include "UnifiedMasteringDashboard.h"

namespace FastDAW
{
    class AudioEngine;  // Forward declaration

    /**
     * MasterSection - Master volume and metering section
     *
     * Sprint 6 + UI Mixer Integration:
     * - Master volume fader (vertical slider, -60 to +6 dBFS)
     * - Master VU meter (real-time from backend MasterBus)
     * - Volume label (dB value)
     * - Backend integration for read/write
     *
     * Sprint 57: Unified MASTERING button opens combined dashboard
     *
     * Layout (200px width, similar to TrackView):
     * ┌────────────────────────┐
     * │       MASTER           │
     * ├────────────────────────┤
     * │ [VU Meter]             │
     * │                        │
     * │ [Volume Fader]         │
     * │                        │
     * │   0 dB                 │
     * └────────────────────────┘
     */
    class MasterSection : public juce::Component, private juce::Timer
    {
    public:
        MasterSection(AudioEngine* engine);
        ~MasterSection() override;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;

        // Getters
        float getVolume() const;       // Linear 0-1
        float getVolumeDB() const;     // dBFS

        // Backend integration
        void updateFromBackend();
        void syncVolumeFromBackend();  // Sync slider from backend after session load

        // Callbacks
        std::function<void(float volumeDB)> onVolumeChanged;
        std::function<void(bool isRecording)> onRecordStateChanged;

    private:
        // Backend reference
        AudioEngine* audioEngine;

        // UI Components
        juce::Label titleLabel;
        std::unique_ptr<VUMeterComponent> vuMeter;
        juce::Slider volumeFader;
        juce::Label volumeLabel;

        // Sprint C: Recording controls
        juce::TextButton recordButton;
        juce::Label recordDurationLabel;
        bool isRecordingState{false};

        // Sprint 57: Single MASTERING button opens UnifiedMasteringDashboard
        juce::TextButton masteringButton;  // Opens combined Mastering + Exports dashboard
        std::unique_ptr<UnifiedMasteringWindow> unifiedMasteringWindow;
        void openUnifiedMasteringDashboard();

        // Sprint 19: Clip indicator
        bool isClipping;

        // Volume sync flag (only sync once after startup/session load)
        bool hasInitialVolumeSync{false};
        juce::Rectangle<int> clipIndicatorBounds;

        // Callbacks
        void volumeSliderChanged();
        void recordButtonClicked();
        void timerCallback() override;

        // Utility
        float linearToDb(float linear) const;
        float dbToLinear(float db) const;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterSection)
    };
}
