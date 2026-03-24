#include "MeteringProcessor.h"

namespace FastDAW {

//==============================================================================
// Constructor
//==============================================================================

MeteringProcessor::MeteringProcessor()
    : juce::AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo())
        .withOutput("Output", juce::AudioChannelSet::stereo()))
    , levelRMS(0.0f)
    , levelPeak(0.0f)
    , externalRMS(nullptr)
    , externalPeak(nullptr)
    , rmsSmoothed(0.0f)
    , peakHold(0.0f)
    , sampleRate(48000.0)
    , clipDetected(false)              // Sprint 18
    , externalClip(nullptr)            // Sprint 18
    , clipResetCounter(0)              // Sprint 18
    , wasAboveResetThreshold(false)    // Sprint 18
{
}

//==============================================================================
// AudioProcessor Lifecycle
//==============================================================================

void MeteringProcessor::prepareToPlay(double newSampleRate, int samplesPerBlock)
{
    sampleRate = newSampleRate;
    (void)samplesPerBlock;

    // Reset metering state
    reset();
}

void MeteringProcessor::releaseResources()
{
    // No resources to release
}

//==============================================================================
// Audio Processing
//==============================================================================

void MeteringProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    (void)midiMessages;  // No MIDI processing

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    if (numChannels == 0 || numSamples == 0) {
        return;
    }

    // Calculate RMS and Peak for this buffer
    float sumSquares = 0.0f;
    float maxPeak = 0.0f;

    // Measure across all channels
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* channelData = buffer.getReadPointer(ch);

        for (int i = 0; i < numSamples; ++i)
        {
            float sample = channelData[i];
            float absSample = std::abs(sample);

            // RMS : accumulate sum of squares
            sumSquares += sample * sample;

            // Peak : track maximum absolute value
            if (absSample > maxPeak) {
                maxPeak = absSample;
            }
        }
    }

    // Calculate RMS : sqrt(mean(sumSquares))
    float rmsInstant = std::sqrt(sumSquares / (numSamples * numChannels));

    // Smooth RMS with decay (ballistics)
    if (rmsInstant > rmsSmoothed) {
        // Fast attack : immediately jump to higher level
        rmsSmoothed = rmsInstant;
    } else {
        // Slow decay : smooth falloff
        rmsSmoothed = rmsSmoothed * RMS_DECAY_COEFF + rmsInstant * (1.0f - RMS_DECAY_COEFF);
    }

    // Smooth Peak with decay (ballistics)
    if (maxPeak > peakHold) {
        // Fast attack : immediately jump to higher peak
        peakHold = maxPeak;
    } else {
        // Slow decay : smooth falloff
        peakHold = peakHold * PEAK_DECAY_COEFF;
    }

    // Clamp to noise floor (avoid denormals)
    if (rmsSmoothed < MIN_LEVEL) {
        rmsSmoothed = 0.0f;
    }
    if (peakHold < MIN_LEVEL) {
        peakHold = 0.0f;
    }

    // Sprint 18: Clip detection logic
    // Trigger: maxPeak > 0.99f
    // Reset: maxPeak < 0.98f for 100ms
    if (maxPeak > CLIP_THRESHOLD) {
        // Clipping detected - set flag
        clipDetected.store(true, std::memory_order_relaxed);
        clipResetCounter = 0;  // Reset counter when clipping occurs
        wasAboveResetThreshold = true;
    } else if (maxPeak < CLIP_RESET_THRESHOLD) {
        // Below reset threshold - increment reset counter
        if (wasAboveResetThreshold) {
            // First time below threshold - start counting
            wasAboveResetThreshold = false;
            clipResetCounter = 0;
        }

        clipResetCounter += numSamples;

        // Calculate 100ms in samples
        int64_t resetSamples = static_cast<int64_t>((sampleRate * CLIP_RESET_MS) / 1000.0);

        // If we've been below threshold for 100ms, clear clip flag
        if (clipResetCounter >= resetSamples) {
            clipDetected.store(false, std::memory_order_relaxed);
            clipResetCounter = 0;
        }
    } else {
        // Between 0.98f and 0.99f - reset counter (hysteresis)
        clipResetCounter = 0;
        wasAboveResetThreshold = true;
    }

    // Update internal atomics (UI thread will read these)
    levelRMS.store(rmsSmoothed, std::memory_order_relaxed);
    levelPeak.store(peakHold, std::memory_order_relaxed);

    // Update external atomics if set (TrackEngine integration)
    if (externalRMS) {
        externalRMS->store(rmsSmoothed, std::memory_order_relaxed);
    }
    if (externalPeak) {
        externalPeak->store(peakHold, std::memory_order_relaxed);
    }
    // Sprint 18: Update external clip target
    if (externalClip) {
        externalClip->store(clipDetected.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }

    // SPRINT 42: Capture buffer for Pitch Detection
    if (captureEnabled) {
        // Efficient copy (resize only if needed)
        lastBuffer.makeCopyOf(buffer, true); 
    }

    // Audio passthrough - no modification to buffer
    // (buffer is already filled with input audio)
}

//==============================================================================
// Metering Access
//==============================================================================

float MeteringProcessor::getLevelRMS() const
{
    return levelRMS.load(std::memory_order_relaxed);
}

float MeteringProcessor::getLevelPeak() const
{
    return levelPeak.load(std::memory_order_relaxed);
}

void MeteringProcessor::reset()
{
    rmsSmoothed = 0.0f;
    peakHold = 0.0f;
    levelRMS.store(0.0f, std::memory_order_relaxed);
    levelPeak.store(0.0f, std::memory_order_relaxed);

    // Sprint 18: Reset clip detection state
    clipDetected.store(false, std::memory_order_relaxed);
    clipResetCounter = 0;
    wasAboveResetThreshold = false;

    // Reset external targets if set
    if (externalRMS) {
        externalRMS->store(0.0f, std::memory_order_relaxed);
    }
    if (externalPeak) {
        externalPeak->store(0.0f, std::memory_order_relaxed);
    }
    // Sprint 18: Reset external clip target
    if (externalClip) {
        externalClip->store(false, std::memory_order_relaxed);
    }
}

void MeteringProcessor::setExternalTargets(std::atomic<float>* rmsTarget, std::atomic<float>* peakTarget)
{
    externalRMS = rmsTarget;
    externalPeak = peakTarget;
}

//==============================================================================
// Clip Detection (Sprint 18)
//==============================================================================

bool MeteringProcessor::getClip() const
{
    return clipDetected.load(std::memory_order_relaxed);
}

void MeteringProcessor::setExternalClipTarget(std::atomic<bool>* clipTarget)
{
    externalClip = clipTarget;
}

} // namespace FastDAW
