#include "TrackStrip.h"

namespace FastDAW
{
    TrackStrip::TrackStrip(int index, const juce::String& name)
        : trackIndex(index)
    {
        // Track name label (editable)
        trackNameLabel.setText(name, juce::dontSendNotification);
        trackNameLabel.setFont(juce::FontOptions(Theme::fontSizeMedium, juce::Font::bold));
        trackNameLabel.setColour(juce::Label::textColourId, Theme::getTextColor());
        trackNameLabel.setEditable(true, true);  // Double-click to edit
        trackNameLabel.onTextChange = [this]() { nameChanged(); };
        addAndMakeVisible(trackNameLabel);

        // Mute button
        muteButton.setButtonText("M");
        muteButton.setClickingTogglesState(true);
        muteButton.setColour(juce::TextButton::buttonColourId, Theme::getBackgroundMedium());
        muteButton.setColour(juce::TextButton::buttonOnColourId, Theme::getMuteColor());
        muteButton.setColour(juce::TextButton::textColourOffId, Theme::getTextColor());
        muteButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        muteButton.onClick = [this]() { muteButtonClicked(); };
        addAndMakeVisible(muteButton);

        // Solo button
        soloButton.setButtonText("S");
        soloButton.setClickingTogglesState(true);
        soloButton.setColour(juce::TextButton::buttonColourId, Theme::getBackgroundMedium());
        soloButton.setColour(juce::TextButton::buttonOnColourId, Theme::getSoloColor());
        soloButton.setColour(juce::TextButton::textColourOffId, Theme::getTextColor());
        soloButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        soloButton.onClick = [this]() { soloButtonClicked(); };
        addAndMakeVisible(soloButton);

        // Arm button
        armButton.setButtonText("A");
        armButton.setClickingTogglesState(true);
        armButton.setColour(juce::TextButton::buttonColourId, Theme::getBackgroundMedium());
        armButton.setColour(juce::TextButton::buttonOnColourId, Theme::getArmColor());
        armButton.setColour(juce::TextButton::textColourOffId, Theme::getTextColor());
        armButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        armButton.onClick = [this]() { armButtonClicked(); };
        addAndMakeVisible(armButton);

        setSize(200, 40);  // Default size (will be resized by parent)
    }

    void TrackStrip::paint(juce::Graphics& g)
    {
        // Background
        g.fillAll(Theme::getBackgroundDark());

        // Border bottom (separator)
        g.setColour(Theme::getBorderColor());
        g.drawLine(0.0f, static_cast<float>(getHeight() - 1),
                   static_cast<float>(getWidth()), static_cast<float>(getHeight() - 1),
                   1.0f);

        // Highlight if armed
        if (isArmed())
        {
            g.setColour(Theme::getArmColor().withAlpha(0.2f));
            g.fillRect(0, 0, 4, getHeight());  // Left accent bar
        }
    }

    void TrackStrip::resized()
    {
        auto bounds = getLocalBounds().reduced(4, 4);

        // Buttons on right (30px each)
        constexpr int buttonWidth = 30;
        constexpr int spacing = 4;

        auto buttonBounds = bounds.removeFromRight(buttonWidth * 3 + spacing * 2);
        armButton.setBounds(buttonBounds.removeFromRight(buttonWidth));
        buttonBounds.removeFromRight(spacing);
        soloButton.setBounds(buttonBounds.removeFromRight(buttonWidth));
        buttonBounds.removeFromRight(spacing);
        muteButton.setBounds(buttonBounds.removeFromRight(buttonWidth));

        // Track name takes remaining space
        trackNameLabel.setBounds(bounds);
    }

    // ========== CALLBACKS ==========

    void TrackStrip::muteButtonClicked()
    {
        bool muted = muteButton.getToggleState();
        if (onMuteChanged)
            onMuteChanged(trackIndex, muted);

        repaint();  // Redraw for visual feedback
        DBG("TrackStrip " + juce::String(trackIndex) + ": Mute " + (muted ? "ON" : "OFF"));
    }

    void TrackStrip::soloButtonClicked()
    {
        bool soloed = soloButton.getToggleState();
        if (onSoloChanged)
            onSoloChanged(trackIndex, soloed);

        repaint();
        DBG("TrackStrip " + juce::String(trackIndex) + ": Solo " + (soloed ? "ON" : "OFF"));
    }

    void TrackStrip::armButtonClicked()
    {
        bool armed = armButton.getToggleState();
        if (onArmChanged)
            onArmChanged(trackIndex, armed);

        repaint();  // Redraw for armed accent bar
        DBG("TrackStrip " + juce::String(trackIndex) + ": Arm " + (armed ? "ON" : "OFF"));
    }

    void TrackStrip::nameChanged()
    {
        juce::String newName = trackNameLabel.getText();
        if (onNameChanged)
            onNameChanged(trackIndex, newName);

        DBG("TrackStrip " + juce::String(trackIndex) + ": Name changed to '" + newName + "'");
    }
}
