#pragma once
#include <JuceHeader.h>
#include "../AudioEngine/AudioEngine.h"
#include "ThemeManager.h"

namespace FastDAW
{
    class AudioSettingsPanel : public juce::Component
    {
    public:
        AudioSettingsPanel(AudioEngine* engine);
        ~AudioSettingsPanel() override = default;

        void resized() override;
        void paint(juce::Graphics& g) override;

    private:
        AudioEngine* audioEngine;
        std::unique_ptr<juce::AudioDeviceSelectorComponent> deviceSelector;

        // Sample Rate selector (48kHz / 96kHz)
        juce::Label sampleRateLabel;
        juce::ComboBox sampleRateSelector;

        // Pitch Detection toggle
        juce::ToggleButton pitchDetectionToggle;
        juce::Label pitchDetectionLabel;

        void applySampleRate();

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSettingsPanel)
    };
}
