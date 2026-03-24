#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    /**
     * AudioDevicePanel - Audio device configuration panel
     *
     * Sprint 6:
     * - Audio device selector (ComboBox with available devices)
     * - Sample rate display (48kHz forced, not changeable)
     * - Test tone button (placeholder for future backend integration)
     *
     * Layout:
     * ┌────────────────────────────────────┐
     * │ Audio Device                       │
     * │ [Device Selector ComboBox      v]  │
     * │                                    │
     * │ Sample Rate: 48000 Hz (fixed)      │
     * │                                    │
     * │ [Test Tone]                        │
     * └────────────────────────────────────┘
     */
    class AudioDevicePanel : public juce::Component
    {
    public:
        AudioDevicePanel();
        ~AudioDevicePanel() override = default;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;

        // Callbacks
        std::function<void(int deviceIndex)> onDeviceChanged;
        std::function<void()> onTestToneClicked;

        // Device management
        void refreshDeviceList();
        int getSelectedDeviceIndex() const;

    private:
        // UI Components
        juce::Label titleLabel;
        juce::Label deviceLabel;
        juce::ComboBox deviceSelector;
        juce::Label sampleRateLabel;
        juce::TextButton testToneButton;

        // Callbacks
        void deviceSelectorChanged();
        void testToneButtonClicked();

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioDevicePanel)
    };
}
