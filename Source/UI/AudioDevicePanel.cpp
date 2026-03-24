#include "AudioDevicePanel.h"

namespace FastDAW
{
    AudioDevicePanel::AudioDevicePanel()
    {
        // Title label
        titleLabel.setText("Audio Device", juce::dontSendNotification);
        titleLabel.setFont(juce::FontOptions(Theme::fontSizeLarge, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, Theme::getTextColor());
        titleLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(titleLabel);

        // Device label
        deviceLabel.setText("Device:", juce::dontSendNotification);
        deviceLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        deviceLabel.setColour(juce::Label::textColourId, Theme::getTextColor());
        deviceLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(deviceLabel);

        // Device selector ComboBox
        deviceSelector.setColour(juce::ComboBox::backgroundColourId, Theme::getBackgroundMedium());
        deviceSelector.setColour(juce::ComboBox::textColourId, Theme::getTextColor());
        deviceSelector.onChange = [this]() { deviceSelectorChanged(); };
        addAndMakeVisible(deviceSelector);

        // Sample rate label (fixed 48kHz)
        sampleRateLabel.setText("Sample Rate: 48000 Hz (fixed)", juce::dontSendNotification);
        sampleRateLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        sampleRateLabel.setColour(juce::Label::textColourId, Theme::getTextColorDim());
        sampleRateLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(sampleRateLabel);

        // Test tone button
        testToneButton.setButtonText("Test Tone");
        testToneButton.setColour(juce::TextButton::buttonColourId, Theme::getBackgroundMedium());
        testToneButton.setColour(juce::TextButton::textColourOffId, Theme::getTextColor());
        testToneButton.onClick = [this]() { testToneButtonClicked(); };
        addAndMakeVisible(testToneButton);

        // Populate device list
        refreshDeviceList();

        DBG("AudioDevicePanel created");
    }

    void AudioDevicePanel::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds();

        // Background
        g.setColour(Theme::getBackgroundMedium());
        g.fillRoundedRectangle(bounds.toFloat(), 4.0f);

        // Border
        g.setColour(Theme::getBorderColor());
        g.drawRoundedRectangle(bounds.toFloat().reduced(1.0f), 4.0f, 1.0f);
    }

    void AudioDevicePanel::resized()
    {
        auto bounds = getLocalBounds().reduced(Theme::margin);

        // Title at top
        titleLabel.setBounds(bounds.removeFromTop(30));
        bounds.removeFromTop(Theme::margin);

        // Device label + selector
        deviceLabel.setBounds(bounds.removeFromTop(20));
        bounds.removeFromTop(4);
        deviceSelector.setBounds(bounds.removeFromTop(30));
        bounds.removeFromTop(Theme::margin);

        // Sample rate label
        sampleRateLabel.setBounds(bounds.removeFromTop(20));
        bounds.removeFromTop(Theme::margin);

        // Test tone button
        testToneButton.setBounds(bounds.removeFromTop(30).reduced(40, 0));
    }

    void AudioDevicePanel::refreshDeviceList()
    {
        deviceSelector.clear();

        // Sprint 6: Fake devices for UI testing
        // Future: Get real devices from AudioEngineCore
        deviceSelector.addItem("Built-in Output", 1);
        deviceSelector.addItem("Built-in Input", 2);
        deviceSelector.addItem("USB Audio Device", 3);
        deviceSelector.addItem("ASIO Driver 1", 4);
        deviceSelector.addItem("ASIO Driver 2", 5);

        // Select first device by default
        deviceSelector.setSelectedId(1, juce::dontSendNotification);

        DBG("AudioDevicePanel: Device list refreshed (5 fake devices)");
    }

    int AudioDevicePanel::getSelectedDeviceIndex() const
    {
        return deviceSelector.getSelectedId() - 1;  // Convert 1-based ID to 0-based index
    }

    void AudioDevicePanel::deviceSelectorChanged()
    {
        int deviceIndex = getSelectedDeviceIndex();

        DBG("AudioDevicePanel: Device changed to index " + juce::String(deviceIndex) +
            " (" + deviceSelector.getText() + ")");

        if (onDeviceChanged)
            onDeviceChanged(deviceIndex);
    }

    void AudioDevicePanel::testToneButtonClicked()
    {
        DBG("AudioDevicePanel: Test tone button clicked");

        // Sprint 6: Placeholder - future integration with AudioEngineCore
        if (onTestToneClicked)
            onTestToneClicked();
    }
}
