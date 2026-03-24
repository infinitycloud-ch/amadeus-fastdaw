#pragma once

#include <JuceHeader.h>

namespace FastDAW
{
    /**
     * VUMeterComponent - Vertical VU meter display
     *
     * Sprint 4:
     * - Displays Peak and RMS levels
     * - Gradient coloring: green → yellow → red
     * - Automatic decay for smooth visualization
     * - Thread-safe level updates (called from UI thread only via polling)
     */
    class VUMeterComponent : public juce::Component
                           , private juce::Timer
    {
    public:
        VUMeterComponent();
        ~VUMeterComponent() override;

        // Set current levels (called from UI thread, e.g., TrackComponent timer)
        // Values in linear 0.0-1.0, will be converted to dBFS internally
        void setLevel(float peak, float rms = 0.0f);

        // Set levels directly in dBFS (-60.0 to 0.0)
        void setLevelDB(float peakDB, float rmsDB = -60.0f);

        // Set border color (yellow for equipped tracks, grey for empty)
        void setBorderColor(juce::Colour color) { borderColor = color; }

        // Component overrides
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        // Timer for smooth decay
        void timerCallback() override;

        // Helper: convert linear (0-1) to dBFS
        float linearToDb(float linear) const;

        // Helper: convert dBFS to Y position
        float dbToY(float db) const;

        // Helper: get color for given dB level
        juce::Colour getColorForLevel(float db) const;

        // Current levels in dBFS
        float peakLevelDB;
        float rmsLevelDB;

        // Peak hold for display
        float peakHoldDB;
        int peakHoldCounter;

        // Border color (yellow for equipped, grey for empty)
        juce::Colour borderColor;

        // Decay rates
        static constexpr float peakDecayRate = 0.5f;   // dB per timer tick
        static constexpr float rmsDecayRate = 0.3f;
        static constexpr int peakHoldTime = 30;        // Timer ticks (~1 second at 30Hz)

        // dBFS range
        static constexpr float minDB = -60.0f;
        static constexpr float maxDB = 0.0f;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VUMeterComponent)
    };
}
