#include "TransportBar.h"
#include "ThemeManager.h"

namespace FastDAW
{
    TransportBar::TransportBar()
        : currentState(PlayState::Stopped)
        , currentBeat(0.0)
        , currentBPM(95.0)
        , loopEnabled(false)
        , ballAngle(0.0f)
        , beatFlashAlpha(0.0f)
        , lastBeatNumber(-1)
        , blinkState(false)
        , timeSigNumerator(4)
    {
        // === COMPACT TRANSPORT BUTTONS ===

        // Play button - small, dark background
        playButton.setButtonText("");
        playButton.onClick = [this]() { playButtonClicked(); };
        playButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF1A1A1A));
        playButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xFF1A3A1A));
        addAndMakeVisible(playButton);

        // Stop button
        stopButton.setButtonText("");
        stopButton.onClick = [this]() { stopButtonClicked(); };
        stopButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF1A1A1A));
        stopButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xFF3A1A1A));
        addAndMakeVisible(stopButton);

        // Pause button
        pauseButton.setButtonText("");
        pauseButton.onClick = [this]() { pauseButtonClicked(); };
        pauseButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF1A1A1A));
        pauseButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xFF3A3A1A));
        addAndMakeVisible(pauseButton);

        // === HIDDEN TEMPO SLIDER (for mouse interaction) ===
        tempoSlider.setRange(40.0, 240.0, 1.0);
        tempoSlider.setValue(95.0, juce::dontSendNotification);
        tempoSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        tempoSlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        tempoSlider.onValueChange = [this] { tempoSliderChanged(); };
        tempoSlider.setAlpha(0.0f);  // Invisible but functional
        addAndMakeVisible(tempoSlider);

        // === BEAT COUNTER (small) ===
        beatCounterDisplay.setText("1", juce::dontSendNotification);
        beatCounterDisplay.setFont(juce::FontOptions(18.0f, juce::Font::bold));  // +2pt
        beatCounterDisplay.setColour(juce::Label::textColourId, juce::Colours::white);
        beatCounterDisplay.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(beatCounterDisplay);

        // === TIME SIGNATURE SELECTOR (compact) ===
        timeSigSelector.addItem("4/4", 1);
        timeSigSelector.addItem("3/4", 2);
        timeSigSelector.addItem("6/8", 3);
        timeSigSelector.addItem("5/4", 4);
        timeSigSelector.setSelectedId(1, juce::dontSendNotification);
        timeSigSelector.onChange = [this] {
            int id = timeSigSelector.getSelectedId();
            if (id == 1) timeSigNumerator = 4;
            else if (id == 2) timeSigNumerator = 3;
            else if (id == 3) timeSigNumerator = 6;
            else if (id == 4) timeSigNumerator = 5;
        };
        addAndMakeVisible(timeSigSelector);

        // === SCENE SELECTOR (compact) ===
        for (int i = 1; i <= 8; ++i)
        {
            sceneSelector.addItem("S" + juce::String(i), i);
        }
        sceneSelector.setSelectedId(1, juce::dontSendNotification);
        addAndMakeVisible(sceneSelector);

        // === LAUNCH SCENE BUTTON ===
        launchSceneButton.setButtonText("GO");
        launchSceneButton.onClick = [this]() {
            int selectedScene = sceneSelector.getSelectedId();
            if (onLaunchScene && selectedScene > 0)
            {
                onLaunchScene(selectedScene);
            }
        };
        launchSceneButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF00FFFF).withAlpha(0.3f));
        launchSceneButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFF00FFFF));
        addAndMakeVisible(launchSceneButton);

        updateButtonStates();

        // Start animation timer (60 FPS)
        startTimerHz(60);
    }

    void TransportBar::timerCallback()
    {
        // Animate the rotating ball based on tempo
        // One full rotation = one beat
        float beatsPerSecond = (float)currentBPM / 60.0f;
        float radiansPerFrame = (beatsPerSecond * juce::MathConstants<float>::twoPi) / 60.0f;
        ballAngle += radiansPerFrame;

        if (ballAngle > juce::MathConstants<float>::twoPi)
            ballAngle -= juce::MathConstants<float>::twoPi;

        // Decay the beat flash
        if (beatFlashAlpha > 0.0f)
        {
            beatFlashAlpha -= 0.08f;  // Fast decay
            if (beatFlashAlpha < 0.0f) beatFlashAlpha = 0.0f;
        }

        repaint();
    }

    void TransportBar::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds();

        // === BACKGROUND WITH BEAT FLASH ===
        juce::Colour bgColor = juce::Colour(0xFF0A0A0A);  // Very dark

        // Flash effect on beat
        if (beatFlashAlpha > 0.0f)
        {
            // Mix yellow flash into background
            juce::Colour flashColor = juce::Colour(0xFFFFDD00).withAlpha(beatFlashAlpha * 0.15f);
            bgColor = bgColor.interpolatedWith(flashColor, beatFlashAlpha);
        }

        g.fillAll(bgColor);

        // === DRAW TEMPO CIRCLE ===
        // Position: after transport buttons, spanning full height
        int circleX = 180;  // After buttons
        int circleSize = juce::jmin(bounds.getHeight() - 8, 70);
        juce::Rectangle<int> circleBounds(circleX, (bounds.getHeight() - circleSize) / 2, circleSize, circleSize);
        drawTempoCircle(g, circleBounds);

        // === DRAW TRANSPORT ICONS ===
        drawPlayIcon(g, playButton.getBounds());
        drawStopIcon(g, stopButton.getBounds());
        drawPauseIcon(g, pauseButton.getBounds());

        // === LOOP INDICATOR (small dot) ===
        if (loopEnabled)
        {
            int dotSize = 8;
            juce::Rectangle<int> loopDot(bounds.getRight() - 20, bounds.getCentreY() - dotSize/2, dotSize, dotSize);
            g.setColour(juce::Colours::orange);
            g.fillEllipse(loopDot.toFloat());
        }
    }

    void TransportBar::drawTempoCircle(juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        auto center = bounds.getCentre().toFloat();
        float radius = (float)bounds.getWidth() / 2.0f - 2.0f;

        // === OUTER RING (white, pulses on beat) ===
        float ringAlpha = 0.4f + beatFlashAlpha * 0.6f;  // Pulse brighter on beat
        float ringThickness = 2.0f + beatFlashAlpha * 1.0f;  // Thicker on beat

        g.setColour(juce::Colours::white.withAlpha(ringAlpha));
        g.drawEllipse(center.x - radius, center.y - radius, radius * 2, radius * 2, ringThickness);

        // === INNER GLOW (subtle) ===
        juce::ColourGradient innerGlow(
            juce::Colour(0xFF00FFFF).withAlpha(0.05f), center.x, center.y,
            juce::Colours::transparentBlack, center.x, center.y + radius,
            true
        );
        g.setGradientFill(innerGlow);
        g.fillEllipse(center.x - radius + 3, center.y - radius + 3, (radius - 3) * 2, (radius - 3) * 2);

        // === BPM TEXT (center) ===
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));  // +2pt
        juce::String bpmText = juce::String((int)currentBPM);
        g.drawText(bpmText, bounds, juce::Justification::centred);

        // Small "BPM" label below
        g.setFont(juce::FontOptions(10.0f));  // +2pt
        g.setColour(juce::Colours::white.withAlpha(0.5f));
        g.drawText("BPM", bounds.translated(0, 12), juce::Justification::centred);

        // === ROTATING YELLOW BALL ===
        float ballRadius = 6.0f;
        float orbitRadius = radius - ballRadius - 2.0f;

        // Calculate ball position (starts at top, rotates clockwise)
        float ballX = center.x + std::sin(ballAngle) * orbitRadius;
        float ballY = center.y - std::cos(ballAngle) * orbitRadius;

        // Ball glow
        juce::ColourGradient ballGlow(
            juce::Colour(0xFFFFDD00), ballX, ballY,
            juce::Colour(0xFFFFDD00).withAlpha(0.0f), ballX, ballY + ballRadius * 3,
            true
        );
        g.setGradientFill(ballGlow);
        g.fillEllipse(ballX - ballRadius * 2, ballY - ballRadius * 2, ballRadius * 4, ballRadius * 4);

        // Main ball (vivid yellow)
        g.setColour(juce::Colour(0xFFFFDD00));
        g.fillEllipse(ballX - ballRadius, ballY - ballRadius, ballRadius * 2, ballRadius * 2);

        // Ball highlight
        g.setColour(juce::Colours::white.withAlpha(0.7f));
        g.fillEllipse(ballX - ballRadius * 0.5f, ballY - ballRadius * 0.5f, ballRadius * 0.8f, ballRadius * 0.8f);
    }

    void TransportBar::resized()
    {
        auto bounds = getLocalBounds().reduced(4);

        int buttonSize = 32;  // Small buttons
        int spacing = 4;

        // === ROW 1: Transport Buttons (compact) ===
        playButton.setBounds(bounds.removeFromLeft(buttonSize));
        bounds.removeFromLeft(spacing);

        stopButton.setBounds(bounds.removeFromLeft(buttonSize));
        bounds.removeFromLeft(spacing);

        pauseButton.setBounds(bounds.removeFromLeft(buttonSize));
        bounds.removeFromLeft(spacing * 3);

        // === TEMPO CIRCLE AREA (70px) ===
        int circleSize = juce::jmin(getHeight() - 8, 70);
        auto circleArea = bounds.removeFromLeft(circleSize);
        tempoSlider.setBounds(circleArea);  // Invisible but handles mouse input
        bounds.removeFromLeft(spacing * 2);

        // === BEAT COUNTER (small) ===
        beatCounterDisplay.setBounds(bounds.removeFromLeft(25));
        bounds.removeFromLeft(spacing);

        // === TIME SIGNATURE ===
        timeSigSelector.setBounds(bounds.removeFromLeft(50));
        bounds.removeFromLeft(spacing * 2);

        // === SCENE SELECTOR + LAUNCH ===
        sceneSelector.setBounds(bounds.removeFromLeft(50));
        bounds.removeFromLeft(spacing);
        launchSceneButton.setBounds(bounds.removeFromLeft(35));
    }

    void TransportBar::setPlayState(PlayState state)
    {
        currentState = state;
        updateButtonStates();
    }

    void TransportBar::playButtonClicked()
    {
        if (currentState != PlayState::Playing)
        {
            setPlayState(PlayState::Playing);
            if (onPlay) onPlay();
        }
    }

    void TransportBar::stopButtonClicked()
    {
        if (currentState != PlayState::Stopped)
        {
            setPlayState(PlayState::Stopped);
            if (onStop) onStop();
        }
    }

    void TransportBar::pauseButtonClicked()
    {
        if (currentState == PlayState::Playing)
        {
            setPlayState(PlayState::Paused);
            if (onPause) onPause();
        }
    }

    void TransportBar::updateButtonStates()
    {
        switch (currentState)
        {
            case PlayState::Stopped:
                playButton.setEnabled(true);
                stopButton.setEnabled(false);
                pauseButton.setEnabled(false);
                break;

            case PlayState::Playing:
                playButton.setEnabled(false);
                stopButton.setEnabled(true);
                pauseButton.setEnabled(true);
                break;

            case PlayState::Paused:
                playButton.setEnabled(true);
                stopButton.setEnabled(true);
                pauseButton.setEnabled(false);
                break;
        }
    }

    void TransportBar::setPlaybackPosition(double beat)
    {
        currentBeat = beat;

        // Detect beat change for flash effect
        int beatNumber = (int)beat;
        if (beatNumber != lastBeatNumber)
        {
            lastBeatNumber = beatNumber;
            beatFlashAlpha = 1.0f;  // Trigger flash
        }

        // Update beat counter display
        int step = ((int)beat % timeSigNumerator) + 1;
        beatCounterDisplay.setText(juce::String(step), juce::dontSendNotification);
    }

    void TransportBar::setBPM(double bpm)
    {
        currentBPM = bpm;
        if (std::abs(tempoSlider.getValue() - bpm) > 0.1)
            tempoSlider.setValue(bpm, juce::dontSendNotification);
    }

    void TransportBar::tempoSliderChanged()
    {
        currentBPM = tempoSlider.getValue();
        if (onTempoChanged)
            onTempoChanged(tempoSlider.getValue());
    }

    void TransportBar::setLoopEnabled(bool enabled)
    {
        loopEnabled = enabled;
        repaint();
    }

    // === ICON DRAWING (Small, clean icons) ===

    void TransportBar::drawPlayIcon(juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        auto center = bounds.getCentre().toFloat();
        float size = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.35f;

        juce::Path triangle;
        triangle.addTriangle(
            center.x - size * 0.35f, center.y - size * 0.45f,
            center.x - size * 0.35f, center.y + size * 0.45f,
            center.x + size * 0.5f, center.y
        );

        // Neon green
        g.setColour(juce::Colour(0xFF00FF66));
        g.fillPath(triangle);
    }

    void TransportBar::drawStopIcon(juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        auto center = bounds.getCentre().toFloat();
        float size = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.3f;

        juce::Rectangle<float> square(center.x - size * 0.45f, center.y - size * 0.45f, size * 0.9f, size * 0.9f);

        // Neon red
        g.setColour(juce::Colour(0xFFFF3366));
        g.fillRect(square);
    }

    void TransportBar::drawPauseIcon(juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        auto center = bounds.getCentre().toFloat();
        float height = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.35f;
        float barWidth = height * 0.25f;
        float gap = barWidth * 0.5f;

        // Neon yellow
        g.setColour(juce::Colour(0xFFFFDD00));
        g.fillRect(center.x - gap - barWidth, center.y - height * 0.45f, barWidth, height * 0.9f);
        g.fillRect(center.x + gap, center.y - height * 0.45f, barWidth, height * 0.9f);
    }
}
