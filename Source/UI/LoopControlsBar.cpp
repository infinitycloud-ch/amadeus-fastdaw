#include "LoopControlsBar.h"
#include "ThemeManager.h" // SPRINT 36: Theme Integration

namespace FastDAW
{
    LoopControlsBar::LoopControlsBar()
        : currentLoopStart(0.0)
        , currentLoopEnd(0.0)
        , currentPlayheadBeat(0.0)
        , loopEnabled(false)
    {
        // Set Loop Start (Cyberpunk: Flat Dark -> Cyan Active)
        setStartButton.setButtonText("Set Start");
        setStartButton.setClickingTogglesState(true);
        setStartButton.onClick = [this]() { setStartButtonClicked(); };
        
        setStartButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        setStartButton.setColour(juce::TextButton::buttonOnColourId, ThemeManager::getColor(ColorToken::AccentSecondary)); // Cyan
        setStartButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        setStartButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        
        addAndMakeVisible(setStartButton);

        // Set Loop End (Cyberpunk: Flat Dark -> Cyan Active)
        setEndButton.setButtonText("Set End");
        setEndButton.setClickingTogglesState(true);
        setEndButton.onClick = [this]() { setEndButtonClicked(); };
        
        setEndButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        setEndButton.setColour(juce::TextButton::buttonOnColourId, ThemeManager::getColor(ColorToken::AccentSecondary)); // Cyan
        setEndButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        setEndButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        
        addAndMakeVisible(setEndButton);

        // Clear Loop (Cyberpunk: Flat Dark -> Red Active/Hover)
        clearButton.setButtonText("Clear");
        clearButton.onClick = [this]() { clearButtonClicked(); };
        
        clearButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        // clearButton is momentary, so buttonOnColourId is less relevant unless held
        clearButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        // Add red border or hover effect? Standard button style is fine.
        
        addAndMakeVisible(clearButton);

        // Loop Toggle (Cyberpunk: Checkbox with Orange tick)
        loopToggle.setButtonText("Loop Active");
        loopToggle.onClick = [this]() { loopToggleChanged(); };
        loopToggle.setColour(juce::ToggleButton::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        loopToggle.setColour(juce::ToggleButton::tickColourId, ThemeManager::getColor(ColorToken::AccentPrimary)); // Orange/Yellow
        addAndMakeVisible(loopToggle);

        // Loop range label
        loopRangeLabel.setText("Range: --", juce::dontSendNotification);
        loopRangeLabel.setFont(juce::FontOptions(Theme::fontSizeSmall));
        loopRangeLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextSecondary));
        loopRangeLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(loopRangeLabel);
    }

    void LoopControlsBar::paint(juce::Graphics& g)
    {
        // Background
        g.fillAll(Theme::getBackgroundDark());

        // Border
        g.setColour(Theme::getBorderColor());
        g.drawRect(getLocalBounds(), 1);
    }

    void LoopControlsBar::resized()
    {
        auto bounds = getLocalBounds().reduced(5);

        int buttonWidth = 80;
        int spacing = 5;

        setStartButton.setBounds(bounds.removeFromLeft(buttonWidth));
        bounds.removeFromLeft(spacing);

        setEndButton.setBounds(bounds.removeFromLeft(buttonWidth));
        bounds.removeFromLeft(spacing);

        clearButton.setBounds(bounds.removeFromLeft(60)); // Clear is smaller
        bounds.removeFromLeft(spacing * 2);

        loopToggle.setBounds(bounds.removeFromLeft(100));
        bounds.removeFromLeft(spacing);

        loopRangeLabel.setBounds(bounds.removeFromLeft(150));
    }

    void LoopControlsBar::setStartButtonClicked()
    {
        // Sprint 14.1: Toggle capture mode (not immediate capture)
        bool active = setStartButton.getToggleState();

        if (onSetLoopStart)
            onSetLoopStart(active);

        DBG("LoopControlsBar: Set Loop Start mode " + juce::String(active ? "ACTIVE" : "INACTIVE"));
    }

    void LoopControlsBar::setEndButtonClicked()
    {
        // Sprint 14.1: Toggle capture mode (not immediate capture)
        bool active = setEndButton.getToggleState();

        if (onSetLoopEnd)
            onSetLoopEnd(active);

        DBG("LoopControlsBar: Set Loop End mode " + juce::String(active ? "ACTIVE" : "INACTIVE"));
    }

    void LoopControlsBar::clearButtonClicked()
    {
        // Clear loop region
        if (onClearLoop)
            onClearLoop();

        DBG("LoopControlsBar: Clear Loop");
    }

    void LoopControlsBar::loopToggleChanged()
    {
        bool enabled = loopToggle.getToggleState();

        if (onLoopToggled)
            onLoopToggled(enabled);

        DBG("LoopControlsBar: Loop " + juce::String(enabled ? "Enabled" : "Disabled"));
    }

    void LoopControlsBar::setLoopEnabled(bool enabled)
    {
        loopEnabled = enabled;
        loopToggle.setToggleState(enabled, juce::dontSendNotification);
        updateLoopRangeLabel();
    }

    void LoopControlsBar::setLoopRegion(double startBeat, double endBeat)
    {
        currentLoopStart = startBeat;
        currentLoopEnd = endBeat;
        updateLoopRangeLabel();
    }

    void LoopControlsBar::updateLoopRangeLabel()
    {
        if (!loopEnabled || currentLoopEnd <= currentLoopStart)
        {
            loopRangeLabel.setText("Loop: --", juce::dontSendNotification);
        }
        else
        {
            juce::String text = "Loop: " +
                               juce::String(currentLoopStart, 1) +
                               " → " +
                               juce::String(currentLoopEnd, 1);
            loopRangeLabel.setText(text, juce::dontSendNotification);
        }
    }
}
