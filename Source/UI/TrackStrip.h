#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    /**
     * TrackStrip - Track header with name + M/S/A buttons
     *
     * Sprint 16: Track View
     * - Compact horizontal strip (40px height)
     * - Track name (editable label)
     * - Mute button (M)
     * - Solo button (S)
     * - Arm button (A/R for Record)
     *
     * Layout (horizontal):
     * ┌─────────────────────────────────┐
     * │ Track 1    [M] [S] [A]          │
     * └─────────────────────────────────┘
     */
    class TrackStrip : public juce::Component
    {
    public:
        TrackStrip(int trackIndex, const juce::String& name);
        ~TrackStrip() override = default;

        // ========== COMPONENT OVERRIDES ==========

        void paint(juce::Graphics& g) override;
        void resized() override;

        // ========== STATE ACCESSORS ==========

        bool isMuted() const { return muteButton.getToggleState(); }
        bool isSoloed() const { return soloButton.getToggleState(); }
        bool isArmed() const { return armButton.getToggleState(); }

        void setMuted(bool muted) { muteButton.setToggleState(muted, juce::dontSendNotification); }
        void setSoloed(bool soloed) { soloButton.setToggleState(soloed, juce::dontSendNotification); }
        void setArmed(bool armed) { armButton.setToggleState(armed, juce::dontSendNotification); }

        juce::String getTrackName() const { return trackNameLabel.getText(); }
        void setTrackName(const juce::String& name) { trackNameLabel.setText(name, juce::dontSendNotification); }

        // ========== CALLBACKS ==========

        std::function<void(int trackIndex, bool muted)> onMuteChanged;
        std::function<void(int trackIndex, bool soloed)> onSoloChanged;
        std::function<void(int trackIndex, bool armed)> onArmChanged;
        std::function<void(int trackIndex, const juce::String& newName)> onNameChanged;

    private:
        int trackIndex;

        // UI Components
        juce::Label trackNameLabel;
        juce::TextButton muteButton;
        juce::TextButton soloButton;
        juce::TextButton armButton;

        // Callbacks
        void muteButtonClicked();
        void soloButtonClicked();
        void armButtonClicked();
        void nameChanged();

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackStrip)
    };
}
