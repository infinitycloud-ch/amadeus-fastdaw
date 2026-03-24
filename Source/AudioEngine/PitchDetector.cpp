#include "PitchDetector.h"
#include <cmath>
#include <algorithm>

namespace FastDAW
{
    PitchDetector::PitchDetector()
        : lastConfidence(0.0f)
        , minAmplitude(0.01f)  // Ignore signals below 1% amplitude
    {
    }

    int PitchDetector::detectPitch(const float* audioData, int numSamples, double sampleRate)
    {
        if (!audioData || numSamples < 100)
            return -1;

        // 1. Check if audio is loud enough (avoid detecting silence)
        float rms = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            rms += audioData[i] * audioData[i];
        }
        rms = std::sqrt(rms / numSamples);

        if (rms < minAmplitude)
        {
            lastConfidence = 0.0f;
            return -1;  // Too quiet, no pitch
        }

        // 2. Find best lag using autocorrelation
        int bestLag = findBestLag(audioData, numSamples, sampleRate);

        if (bestLag <= 0)
        {
            lastConfidence = 0.0f;
            return -1;  // No clear pitch found
        }

        // 3. Convert lag to frequency
        float frequency = static_cast<float>(sampleRate) / static_cast<float>(bestLag);

        // 4. Sanity check frequency range
        if (frequency < MIN_FREQ || frequency > MAX_FREQ)
        {
            lastConfidence = 0.0f;
            return -1;
        }

        // 5. Convert to MIDI note
        int midiNote = frequencyToMidi(frequency);

        // 6. Update confidence based on autocorrelation peak strength
        float acf = computeAutocorrelation(audioData, numSamples, bestLag);
        lastConfidence = std::clamp(acf, 0.0f, 1.0f);

        return midiNote;
    }

    float PitchDetector::computeAutocorrelation(const float* buffer, int numSamples, int lag)
    {
        if (lag >= numSamples || lag < 0)
            return 0.0f;

        float sum = 0.0f;
        float norm = 0.0f;

        int compareLength = numSamples - lag;

        for (int i = 0; i < compareLength; ++i)
        {
            sum += buffer[i] * buffer[i + lag];
            norm += buffer[i] * buffer[i];
        }

        if (norm < 0.0001f)
            return 0.0f;

        return sum / norm;  // Normalized autocorrelation
    }

    int PitchDetector::findBestLag(const float* buffer, int numSamples, double sampleRate)
    {
        // Lag range corresponds to MIN_FREQ to MAX_FREQ
        int minLag = static_cast<int>(sampleRate / MAX_FREQ);
        int maxLag = static_cast<int>(sampleRate / MIN_FREQ);

        // Clamp to available samples
        minLag = std::max(1, minLag);
        maxLag = std::min(numSamples / 2, maxLag);

        float bestAcf = 0.0f;
        int bestLag = -1;

        // Find lag with highest autocorrelation peak
        for (int lag = minLag; lag <= maxLag; ++lag)
        {
            float acf = computeAutocorrelation(buffer, numSamples, lag);

            if (acf > bestAcf)
            {
                bestAcf = acf;
                bestLag = lag;
            }
        }

        // Require minimum confidence threshold
        if (bestAcf < 0.3f)  // Weak correlation = noisy/ambiguous pitch
            return -1;

        return bestLag;
    }

    int PitchDetector::frequencyToMidi(float frequency)
    {
        // MIDI note = 69 + 12 * log2(f / 440)
        // where 69 = A4 (440 Hz)

        if (frequency <= 0.0f)
            return -1;

        float midiFloat = 69.0f + 12.0f * std::log2(frequency / 440.0f);
        int midiNote = static_cast<int>(std::round(midiFloat));

        // Clamp to valid MIDI range
        return std::clamp(midiNote, 0, 127);
    }
}
