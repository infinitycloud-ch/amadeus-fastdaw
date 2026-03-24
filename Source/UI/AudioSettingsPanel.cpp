#include "AudioSettingsPanel.h"

namespace FastDAW
{
    AudioSettingsPanel::AudioSettingsPanel(AudioEngine* engine)
        : audioEngine(engine)
    {
        // 1. Audio Device Selector (JUCE Standard)
        deviceSelector = std::make_unique<juce::AudioDeviceSelectorComponent>(
            engine->getDeviceManager(),
            0, 256, 0, 256, true, true, true, false
        );
        addAndMakeVisible(deviceSelector.get());

        // 2. Sample Rate Selector (48kHz / 96kHz)
        sampleRateLabel.setText("Master Quality:", juce::dontSendNotification);
        sampleRateLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
        sampleRateLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(sampleRateLabel);

        sampleRateSelector.addItem("48 kHz (Standard)", 1);
        sampleRateSelector.addItem("96 kHz (High Quality)", 2);

        // Get current sample rate and select appropriate item
        double currentRate = engine->getSampleRate();
        if (currentRate >= 88200.0) {
            sampleRateSelector.setSelectedId(2, juce::dontSendNotification);
        } else {
            sampleRateSelector.setSelectedId(1, juce::dontSendNotification);
        }

        sampleRateSelector.onChange = [this] { applySampleRate(); };
        sampleRateSelector.setColour(juce::ComboBox::backgroundColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        sampleRateSelector.setColour(juce::ComboBox::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        sampleRateSelector.setColour(juce::ComboBox::outlineColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(sampleRateSelector);

        // 3. Pitch Detection Toggle
        pitchDetectionToggle.setButtonText("Enable Audio Pitch Detection (Experimental)");
        pitchDetectionToggle.setToggleState(engine->isPitchDetectionEnabled(), juce::dontSendNotification);
        pitchDetectionToggle.onClick = [this] {
            audioEngine->setPitchDetectionEnabled(pitchDetectionToggle.getToggleState());
        };

        // Style
        pitchDetectionToggle.setColour(juce::ToggleButton::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        pitchDetectionToggle.setColour(juce::ToggleButton::tickColourId, ThemeManager::getColor(ColorToken::AccentPrimary));

        addAndMakeVisible(pitchDetectionToggle);

        // 4. Explanation Label
        pitchDetectionLabel.setText("Pitch detection overlays detected notes on Piano Roll.", juce::dontSendNotification);
        pitchDetectionLabel.setFont(juce::FontOptions(13.0f));
        pitchDetectionLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextSecondary));
        addAndMakeVisible(pitchDetectionLabel);
    }

    void AudioSettingsPanel::applySampleRate()
    {
        if (!audioEngine) return;

        int selectedId = sampleRateSelector.getSelectedId();
        double targetRate = (selectedId == 2) ? 96000.0 : 48000.0;

        auto& deviceManager = audioEngine->getDeviceManager();
        auto setup = deviceManager.getAudioDeviceSetup();

        if (std::abs(setup.sampleRate - targetRate) > 1.0) {
            setup.sampleRate = targetRate;
            juce::String error = deviceManager.setAudioDeviceSetup(setup, true);

            if (error.isEmpty()) {
                // Re-prepare the audio engine with new sample rate
                if (auto* device = deviceManager.getCurrentAudioDevice()) {
                    audioEngine->prepare(device->getCurrentSampleRate(),
                                         device->getCurrentBufferSizeSamples());
                }
                DBG("AudioSettingsPanel: Sample rate changed to " + juce::String(targetRate) + " Hz");
            } else {
                DBG("AudioSettingsPanel: Failed to change sample rate: " + error);
                // Revert selector to current rate
                double currentRate = audioEngine->getSampleRate();
                sampleRateSelector.setSelectedId(currentRate >= 88200.0 ? 2 : 1, juce::dontSendNotification);
            }
        }
    }

    void AudioSettingsPanel::resized()
    {
        auto area = getLocalBounds().reduced(20);

        // Top: Device Selector (Most of the space)
        deviceSelector->setBounds(area.removeFromTop(area.getHeight() - 140));

        area.removeFromTop(15); // Spacer

        // Sample Rate row
        auto sampleRateRow = area.removeFromTop(32);
        sampleRateLabel.setBounds(sampleRateRow.removeFromLeft(120));
        sampleRateSelector.setBounds(sampleRateRow.removeFromLeft(200));

        area.removeFromTop(15); // Spacer

        // Bottom: Custom Settings
        pitchDetectionToggle.setBounds(area.removeFromTop(28));
        pitchDetectionLabel.setBounds(area.removeFromTop(24));
    }

    void AudioSettingsPanel::paint(juce::Graphics& g)
    {
        g.fillAll(ThemeManager::getColor(ColorToken::WindowBackground));
    }
}
