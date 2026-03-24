#pragma once

#include <JuceHeader.h>
#include <vector>

namespace FastDAW
{
    /**
     * PitchDetector - Simple pitch detection for melody line visualization
     *
     * Uses autocorrelation to find the dominant frequency in audio
     * Converts to MIDI note number for Piano Roll overlay display
     *
     * NOT sample-accurate - designed for visual feedback (60 FPS updates)
     * CPU-light: analyzes only once per buffer (~100ms intervals)
     */
    class PitchDetector
    {
    public:
        PitchDetector();
        ~PitchDetector() = default;

        // Process audio buffer and detect dominant pitch
        // Returns MIDI note number (0-127) or -1 if no clear pitch detected
        int detectPitch(const float* audioData, int numSamples, double sampleRate);

        // Get confidence level of last detection (0.0 = no confidence, 1.0 = perfect)
        float getConfidence() const { return lastConfidence; }

        // Minimum amplitude threshold (ignore silence)
        void setMinAmplitude(float threshold) { minAmplitude = threshold; }

    private:
        // Autocorrelation method
        float computeAutocorrelation(const float* buffer, int numSamples, int lag);

        // Find peak in autocorrelation (= period of fundamental frequency)
        int findBestLag(const float* buffer, int numSamples, double sampleRate);

        // Convert frequency to MIDI note number
        int frequencyToMidi(float frequency);

        // State
        float lastConfidence;
        float minAmplitude;

        // Frequency range limits (human hearing + instruments)
        static constexpr float MIN_FREQ = 65.0f;   // C2 (MIDI 36)
        static constexpr float MAX_FREQ = 2000.0f; // B6 (MIDI 95) - upper limit for melody
    };
}
