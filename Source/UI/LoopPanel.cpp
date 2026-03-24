#include "LoopPanel.h"

namespace FastDAW
{
    LoopPanel::LoopPanel()
        : currentMeasure(1)
        , currentBeat(1)
        , currentTime(0.0)
    {
        // Title label
        titleLabel.setText("Loop / Transport", juce::dontSendNotification);
        titleLabel.setFont(juce::FontOptions(Theme::fontSizeLarge, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, Theme::getTextColor());
        titleLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(titleLabel);

        // Measure label
        measureLabel.setText("Measure:  001", juce::dontSendNotification);
        measureLabel.setFont(juce::FontOptions(Theme::fontSizeMedium, juce::Font::plain));
        measureLabel.setColour(juce::Label::textColourId, Theme::getTextColor());
        measureLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(measureLabel);

        // Beat label
        beatLabel.setText("Beat:     1", juce::dontSendNotification);
        beatLabel.setFont(juce::FontOptions(Theme::fontSizeMedium, juce::Font::plain));
        beatLabel.setColour(juce::Label::textColourId, Theme::getTextColor());
        beatLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(beatLabel);

        // Time label
        timeLabel.setText("Time:     00:00.000", juce::dontSendNotification);
        timeLabel.setFont(juce::FontOptions(Theme::fontSizeMedium, juce::Font::plain));
        timeLabel.setColour(juce::Label::textColourId, Theme::getTextColorDim());
        timeLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(timeLabel);

        // Sprint 6: Start fake animation timer for visual testing
        startTimerHz(10);  // 10 Hz for placeholder animation

        DBG("LoopPanel created");
    }

    LoopPanel::~LoopPanel()
    {
        stopTimer();
    }

    void LoopPanel::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds();

        // Background
        g.setColour(Theme::getBackgroundMedium());
        g.fillRoundedRectangle(bounds.toFloat(), 4.0f);

        // Border
        g.setColour(Theme::getBorderColor());
        g.drawRoundedRectangle(bounds.toFloat().reduced(1.0f), 4.0f, 1.0f);
    }

    void LoopPanel::resized()
    {
        auto bounds = getLocalBounds().reduced(Theme::margin);

        // Title at top
        titleLabel.setBounds(bounds.removeFromTop(30));
        bounds.removeFromTop(Theme::margin);

        // Measure counter
        measureLabel.setBounds(bounds.removeFromTop(25));
        bounds.removeFromTop(4);

        // Beat counter
        beatLabel.setBounds(bounds.removeFromTop(25));
        bounds.removeFromTop(4);

        // Time display
        timeLabel.setBounds(bounds.removeFromTop(25));
    }

    void LoopPanel::setMeasure(int measure)
    {
        currentMeasure = measure;
        measureLabel.setText("Measure:  " + juce::String(measure).paddedLeft('0', 3),
                           juce::dontSendNotification);
    }

    void LoopPanel::setBeat(int beat)
    {
        currentBeat = beat;
        beatLabel.setText("Beat:     " + juce::String(beat),
                        juce::dontSendNotification);
    }

    void LoopPanel::setTime(double seconds)
    {
        currentTime = seconds;

        int minutes = static_cast<int>(seconds) / 60;
        int secs = static_cast<int>(seconds) % 60;
        int millis = static_cast<int>((seconds - static_cast<int>(seconds)) * 1000.0);

        juce::String timeStr = juce::String(minutes).paddedLeft('0', 2) + ":" +
                               juce::String(secs).paddedLeft('0', 2) + "." +
                               juce::String(millis).paddedLeft('0', 3);

        timeLabel.setText("Time:     " + timeStr, juce::dontSendNotification);
    }

    int LoopPanel::getMeasure() const
    {
        return currentMeasure;
    }

    int LoopPanel::getBeat() const
    {
        return currentBeat;
    }

    double LoopPanel::getTime() const
    {
        return currentTime;
    }

    void LoopPanel::timerCallback()
    {
        // Sprint 6: Fake animation for visual testing
        // Future: Poll backend for real transport position

        // Increment time
        currentTime += 0.1;  // 100ms per tick

        // Update beat (4/4 time, 120 BPM = 0.5s per beat)
        int totalBeats = static_cast<int>(currentTime / 0.5);
        currentBeat = (totalBeats % 4) + 1;
        currentMeasure = (totalBeats / 4) + 1;

        // Update UI
        setMeasure(currentMeasure);
        setBeat(currentBeat);
        setTime(currentTime);
    }
}
