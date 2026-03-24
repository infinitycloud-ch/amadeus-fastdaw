#include "TempoCircle.h"
#include "../AudioEngine/AudioEngine.h"

namespace FastDAW
{
    TempoCircle::TempoCircle(AudioEngine* engine)
        : audioEngine(engine)
    {
        // Start animation timer at 120 FPS for hyper smooth rotation
        startTimerHz(120);
    }

    void TempoCircle::timerCallback()
    {
        // Ball angle is now driven ONLY by setBeatPosition() from AudioEngine
        // This timer just handles the flash decay and repaint

        // Decay the beat flash
        if (beatFlashAlpha > 0.0f)
        {
            beatFlashAlpha -= 0.04f;  // Slower decay for visibility
            if (beatFlashAlpha < 0.0f) beatFlashAlpha = 0.0f;
        }

        repaint();
    }

    void TempoCircle::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();

        // === DARK BACKGROUND (no flash on background) ===
        juce::Colour bgColor = juce::Colour(0xFF0A0A0A);  // Very dark, always
        g.setColour(bgColor);
        g.fillRect(bounds);

        // === OUTER BORDER WITH BEAT FLASH ===
        // Flash effect on beat - only on the outer border (cyan/yellow)
        float borderAlpha = 0.3f + beatFlashAlpha * 0.7f;
        float borderThickness = 2.0f + beatFlashAlpha * 2.0f;

        juce::Colour borderColor;
        if (beatFlashAlpha > 0.3f)
        {
            // Yellow flash on beat
            borderColor = juce::Colour(0xFFFFD800).withAlpha(borderAlpha);
        }
        else
        {
            // Cyan glow normally
            borderColor = juce::Colour(0xFF00E7FF).withAlpha(borderAlpha);
        }

        g.setColour(borderColor);
        g.drawRect(bounds, borderThickness);

        // Draw the main tempo circle
        float padding = 10.0f;
        float circleSize = juce::jmin(bounds.getWidth(), bounds.getHeight()) - padding * 2;
        juce::Rectangle<float> circleBounds(
            (bounds.getWidth() - circleSize) / 2.0f,
            (bounds.getHeight() - circleSize) / 2.0f,
            circleSize,
            circleSize
        );

        drawTempoCircle(g, circleBounds);
    }

    void TempoCircle::drawTempoCircle(juce::Graphics& g, juce::Rectangle<float> bounds)
    {
        auto center = bounds.getCentre();
        float radius = bounds.getWidth() / 2.0f - 4.0f;

        // === OUTER RING (white/cyan, no flash here) ===
        float ringAlpha = 0.5f;
        float ringThickness = 2.5f;

        // Gradient ring - cyberpunk cyan/white
        g.setColour(juce::Colour(0xFF00FFFF).withAlpha(ringAlpha * 0.7f));
        g.drawEllipse(center.x - radius, center.y - radius, radius * 2, radius * 2, ringThickness);

        // Inner white ring
        g.setColour(juce::Colours::white.withAlpha(ringAlpha * 0.3f));
        g.drawEllipse(center.x - radius + 4, center.y - radius + 4, (radius - 4) * 2, (radius - 4) * 2, 1.0f);

        // === INNER GLOW (cyberpunk cyan) ===
        juce::ColourGradient innerGlow(
            juce::Colour(0xFF00FFFF).withAlpha(0.05f), center.x, center.y,
            juce::Colours::transparentBlack, center.x, center.y + radius * 0.8f,
            true
        );
        g.setGradientFill(innerGlow);
        g.fillEllipse(center.x - radius + 8, center.y - radius + 8, (radius - 8) * 2, (radius - 8) * 2);

        // === BEAT COUNT (1, 2, 3, 4) - NO BPM TEXT ===
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(radius * 0.7f, juce::Font::bold));
        juce::String beatText = juce::String(currentBeatInBar);
        g.drawText(beatText, bounds, juce::Justification::centred);

        // === ROTATING ORANGE BALL (bright orange, small, precise) ===
        float ballRadius = radius * 0.08f;  // Smaller ball for precision
        float orbitRadius = radius - ballRadius - 4.0f;

        // Calculate ball position (starts at top, rotates clockwise)
        float ballX = center.x + std::sin(ballAngle) * orbitRadius;
        float ballY = center.y - std::cos(ballAngle) * orbitRadius;

        // Ball glow trail (BRIGHT ORANGE)
        juce::Colour orangeVif = juce::Colour(0xFFFF6600);  // ORANGE VIF
        juce::ColourGradient ballGlow(
            orangeVif.withAlpha(0.7f), ballX, ballY,
            orangeVif.withAlpha(0.0f), ballX, ballY + ballRadius * 4,
            true
        );
        g.setGradientFill(ballGlow);
        g.fillEllipse(ballX - ballRadius * 2.0f, ballY - ballRadius * 2.0f, ballRadius * 4, ballRadius * 4);

        // Main ball (BRIGHT ORANGE)
        g.setColour(orangeVif);
        g.fillEllipse(ballX - ballRadius, ballY - ballRadius, ballRadius * 2, ballRadius * 2);

        // Ball highlight (white center for sparkle)
        g.setColour(juce::Colours::white.withAlpha(0.9f));
        g.fillEllipse(ballX - ballRadius * 0.3f, ballY - ballRadius * 0.3f, ballRadius * 0.5f, ballRadius * 0.5f);

        // === BEAT MARKERS (4 small dots at 12, 3, 6, 9 o'clock) ===
        g.setColour(juce::Colours::white.withAlpha(0.4f));
        float markerRadius = 2.5f;
        float markerOrbit = radius - 2.0f;

        for (int i = 0; i < 4; ++i)
        {
            float angle = i * juce::MathConstants<float>::halfPi;
            float mx = center.x + std::sin(angle) * markerOrbit;
            float my = center.y - std::cos(angle) * markerOrbit;
            g.fillEllipse(mx - markerRadius, my - markerRadius, markerRadius * 2, markerRadius * 2);
        }
    }

    void TempoCircle::resized()
    {
        // Nothing special needed
    }

    void TempoCircle::mouseDown(const juce::MouseEvent& e)
    {
        dragStartY = (float)e.y;
        dragStartBPM = currentBPM;
    }

    void TempoCircle::mouseDrag(const juce::MouseEvent& e)
    {
        // Drag up = increase BPM, drag down = decrease
        float deltaY = dragStartY - (float)e.y;
        double newBPM = dragStartBPM + deltaY * 0.5;  // 0.5 BPM per pixel

        // Clamp to reasonable range
        newBPM = juce::jlimit(40.0, 240.0, newBPM);

        if (std::abs(newBPM - currentBPM) > 0.1)
        {
            currentBPM = newBPM;

            // Update AudioEngine
            if (audioEngine)
                audioEngine->setTempo(currentBPM);

            // Callback
            if (onTempoChanged)
                onTempoChanged(currentBPM);
        }
    }

    void TempoCircle::setTempo(double bpm)
    {
        currentBPM = bpm;
    }

    void TempoCircle::setBeatPosition(double beat)
    {
        currentBeat = beat;

        // Calculate current beat in bar (1-based: 1, 2, 3, 4)
        int beatNumber = (int)beat;
        currentBeatInBar = (beatNumber % timeSigNumerator) + 1;

        // Update ball angle continuously from beat position
        // Each beat = one full rotation (0 to 2π)
        float fractionalBeat = (float)(beat - beatNumber);
        ballAngle = fractionalBeat * juce::MathConstants<float>::twoPi;

        // Detect beat change for flash effect
        if (beatNumber != lastBeatNumber)
        {
            lastBeatNumber = beatNumber;
            beatFlashAlpha = 1.0f;  // Trigger flash on outer border
        }
    }
}
