#include "VUMeterComponent.h"
#include "Theme.h"
#include "ThemeManager.h"
#include <cmath>

namespace FastDAW
{
    VUMeterComponent::VUMeterComponent()
        : peakLevelDB(minDB)
        , rmsLevelDB(minDB)
        , peakHoldDB(minDB)
        , peakHoldCounter(0)
        , borderColor(0xFF444444)  // Default grey border (empty track)
    {
        // Start timer for decay (20 Hz - smooth without vibration)
        startTimerHz(20);
    }

    VUMeterComponent::~VUMeterComponent()
    {
        stopTimer();
    }

    void VUMeterComponent::setLevel(float peak, float rms)
    {
        // Convert linear (0-1) to dBFS
        peakLevelDB = linearToDb(peak);
        rmsLevelDB = linearToDb(rms);

        // Update peak hold
        if (peakLevelDB > peakHoldDB)
        {
            peakHoldDB = peakLevelDB;
            peakHoldCounter = peakHoldTime;
        }

        repaint();
    }

    void VUMeterComponent::setLevelDB(float peakDB, float rmsDB)
    {
        peakLevelDB = juce::jlimit(minDB, maxDB, peakDB);
        rmsLevelDB = juce::jlimit(minDB, maxDB, rmsDB);

        // Update peak hold
        if (peakLevelDB > peakHoldDB)
        {
            peakHoldDB = peakLevelDB;
            peakHoldCounter = peakHoldTime;
        }

        repaint();
    }

    void VUMeterComponent::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();

        // Background - Dark panel
        g.setColour(ThemeManager::getColor(ColorToken::PanelBackground));
        g.fillRect(bounds);

        // Border - REMOVED per user request (no border on VU meters)
        // g.setColour(borderColor);
        // g.drawRect(bounds, 1.0f);

        // AUTO-DETECT: Horizontal if width > height, otherwise vertical
        bool isHorizontal = (bounds.getWidth() > bounds.getHeight());

        // CYBERPUNK 2077 STYLE: Single bar with smooth cyan→violet gradient
        // Use peak level (most responsive, ultra-modern)
        if (peakLevelDB > minDB)
        {
            juce::Rectangle<float> barRect;

            if (isHorizontal) {
                // HORIZONTAL MODE
                float peakX = juce::jmap(peakLevelDB, minDB, maxDB,
                                        bounds.getX() + 2.0f, bounds.getRight() - 2.0f);
                float barWidth = peakX - bounds.getX() - 2.0f;

                if (barWidth > 0) {
                    barRect = juce::Rectangle<float>(
                        bounds.getX() + 2.0f,
                        bounds.getY() + 2.0f,
                        barWidth,
                        bounds.getHeight() - 4.0f
                    );
                }
            } else {
                // VERTICAL MODE (original)
                float peakY = dbToY(peakLevelDB);
                float barHeight = bounds.getHeight() - peakY - 2.0f;

                if (barHeight > 0) {
                    barRect = juce::Rectangle<float>(
                        bounds.getX() + 2.0f,
                        peakY + 1.0f,
                        bounds.getWidth() - 4.0f,
                        barHeight
                    );
                }
            }

            if (!barRect.isEmpty()) {
                // CYBERPUNK GRADIENT: Cyan (low) → Magenta (high)
                juce::ColourGradient gradient(
                    juce::Colour(0xff00ffff),  // Cyan at low level (-60 dB)
                    isHorizontal ? barRect.getX() : barRect.getX(),
                    isHorizontal ? barRect.getY() : barRect.getBottom(),
                    juce::Colour(0xffff00ff),  // Magenta/Violet at high level (0 dB)
                    isHorizontal ? barRect.getRight() : barRect.getX(),
                    isHorizontal ? barRect.getY() : barRect.getY(),
                    false  // Not radial
                );

                // Add intermediate color stops for smooth transition
                gradient.addColour(0.5, juce::Colour(0xff00aaff));  // Blue-cyan midpoint

                g.setGradientFill(gradient);
                g.fillRect(barRect);

                // GLOW EFFECT: Outer glow around peak for ultra-modern cyberpunk look
                if (peakLevelDB > -6.0f) {  // Only glow when loud
                    float glowAlpha = juce::jmap(peakLevelDB, -6.0f, 0.0f, 0.2f, 0.5f);
                    g.setColour(juce::Colour(0xffff00ff).withAlpha(glowAlpha));
                    if (isHorizontal) {
                        g.fillRect(barRect.expanded(0.0f, 2.0f));  // Vertical glow for horizontal bar
                    } else {
                        g.fillRect(barRect.expanded(2.0f, 0.0f));  // Horizontal glow for vertical bar
                    }
                }
            }
        }

        // PEAK HOLD LINE with fade-out (futuristic indicator)
        if (peakHoldDB > minDB && peakHoldCounter > 0)
        {
            // Fade out alpha based on counter (smooth disappear)
            float fadeAlpha = static_cast<float>(peakHoldCounter) / static_cast<float>(peakHoldTime);
            g.setColour(juce::Colour(0xff00ffff).withAlpha(fadeAlpha * 0.9f));

            if (isHorizontal) {
                // Horizontal mode: vertical line at peak position
                float holdX = juce::jmap(peakHoldDB, minDB, maxDB,
                                        bounds.getX() + 2.0f, bounds.getRight() - 2.0f);
                g.drawLine(holdX, bounds.getY() + 2.0f,
                          holdX, bounds.getBottom() - 2.0f,
                          2.0f);  // Thick line
            } else {
                // Vertical mode: horizontal line at peak position
                float holdY = dbToY(peakHoldDB);
                g.drawLine(bounds.getX() + 2.0f, holdY,
                          bounds.getRight() - 2.0f, holdY,
                          2.0f);  // Thick line
            }
        }

        // dB SCALE MARKERS (minimal, futuristic) - only in VERTICAL mode
        if (!isHorizontal) {
            g.setColour(ThemeManager::getColor(ColorToken::TextSecondary).withAlpha(0.3f));
            g.setFont(juce::FontOptions(10.0f));  // +2pt

            for (float db : { -60.0f, -40.0f, -20.0f, -6.0f, 0.0f })
            {
                float y = dbToY(db);
                g.drawLine(bounds.getX(), y, bounds.getX() + 3.0f, y, 1.0f);

                if (db == -6.0f || db == 0.0f)
                {
                    juce::String label = (db == 0.0f) ? "0" : juce::String(static_cast<int>(db));
                    g.drawText(label,
                              bounds.getX() + 4, static_cast<int>(y) - 4,
                              20, 8,
                              juce::Justification::left);
                }
            }
        }
    }

    void VUMeterComponent::resized()
    {
        // No child components
    }

    void VUMeterComponent::timerCallback()
    {
        bool needsRepaint = false;

        // Decay peak
        if (peakLevelDB > minDB)
        {
            peakLevelDB -= peakDecayRate;
            if (peakLevelDB < minDB)
                peakLevelDB = minDB;
            needsRepaint = true;
        }

        // Decay RMS
        if (rmsLevelDB > minDB)
        {
            rmsLevelDB -= rmsDecayRate;
            if (rmsLevelDB < minDB)
                rmsLevelDB = minDB;
            needsRepaint = true;
        }

        // Decay peak hold
        if (peakHoldCounter > 0)
        {
            peakHoldCounter--;
            needsRepaint = true;

            if (peakHoldCounter == 0)
            {
                peakHoldDB = minDB;
            }
        }

        if (needsRepaint)
            repaint();
    }

    float VUMeterComponent::linearToDb(float linear) const
    {
        if (linear <= 0.0f)
            return minDB;

        float db = 20.0f * std::log10(linear);
        return juce::jlimit(minDB, maxDB, db);
    }

    float VUMeterComponent::dbToY(float db) const
    {
        // Map dBFS to Y coordinate (top = 0 dB, bottom = -60 dB)
        float normalized = (db - minDB) / (maxDB - minDB);  // 0 to 1
        float height = static_cast<float>(getHeight() - 2);  // -2 for margins
        return (1.0f - normalized) * height + 1.0f;  // Inverted (top = high dB)
    }

    juce::Colour VUMeterComponent::getColorForLevel(float db) const
    {
        // UI Theme Support: Use ThemeManager meter colors
        if (db >= Theme::vuYellowThreshold)
            return ThemeManager::getColor(ColorToken::MeterRed);
        else if (db >= Theme::vuGreenThreshold)
            return ThemeManager::getColor(ColorToken::MeterYellow);
        else
            return ThemeManager::getColor(ColorToken::MeterGreen);
    }
}
