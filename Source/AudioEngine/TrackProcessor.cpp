#include "TrackProcessor.h"
#include "../Core/ThreadSafeParams.h"
#include <cmath>

namespace FastDAW {

//==============================================================================
// Constructor
//==============================================================================

TrackProcessor::TrackProcessor(ThreadSafeParams* paramsPtr)
    : params(paramsPtr)
{
    jassert(params != nullptr);  // Must provide valid ThreadSafeParams

    // SPRINT 45 FIX: Explicitly configure Stereo In / Stereo Out
    // Without this, the graph cannot connect audio channels to this processor.
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add(juce::AudioChannelSet::stereo());
    layout.outputBuses.add(juce::AudioChannelSet::stereo());
    setBusesLayout(layout);
}

//==============================================================================
// AudioProcessor Lifecycle
//==============================================================================

void TrackProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // No internal state to prepare (stateless processing)
    (void)sampleRate;
    (void)samplesPerBlock;
}

void TrackProcessor::releaseResources()
{
    // No resources to release
}

//==============================================================================
// Audio Processing
//==============================================================================

void TrackProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    (void)midiMessages;  // No MIDI processing


    if (!params) {
        buffer.clear();  // Safety: if no params, output silence
        return;
    }

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    // Read smoothed params from ThreadSafeParams (thread-safe atomic loads)
    float volume = params->getSmoothedVolume(numSamples);  // 0.0-1.0
    float pan = params->getSmoothedPan(numSamples);        // -1.0 to +1.0

    // Handle mute
    if (params->isMuted()) {
        buffer.clear();
        return;
    }

    // Apply volume + pan to stereo buffer
    if (numChannels >= 2) {
        // Stereo processing
        float* channelL = buffer.getWritePointer(0);
        float* channelR = buffer.getWritePointer(1);

        // Calculate pan gains (constant power law)
        // Pan -1.0 → gainL=1.0, gainR=0.0 (full left)
        // Pan  0.0 → gainL=0.707, gainR=0.707 (center, -3dB)
        // Pan +1.0 → gainL=0.0, gainR=1.0 (full right)

        float panNormalized = (pan + 1.0f) * 0.5f;  // Convert -1..+1 to 0..1
        float panRadians = panNormalized * (3.14159265f * 0.5f);  // 0..π/2

        float gainL = std::cos(panRadians) * volume;
        float gainR = std::sin(panRadians) * volume;

        // Apply gains
        for (int i = 0; i < numSamples; ++i) {
            channelL[i] *= gainL;
            channelR[i] *= gainR;
        }

    } else if (numChannels == 1) {
        // Mono processing (ignore pan)
        float* channel = buffer.getWritePointer(0);
        for (int i = 0; i < numSamples; ++i) {
            channel[i] *= volume;
        }
    }

    // Clear extra channels if any
    for (int ch = 2; ch < numChannels; ++ch) {
        buffer.clear(ch, 0, numSamples);
    }
}

// SPRINT 44 FIX
bool TrackProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Support Mono/Stereo, Input must match Output
    if (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()) {
        return layouts.getMainInputChannelSet() == juce::AudioChannelSet::mono();
    }
    if (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()) {
        return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
    }
    return false;
}

} // namespace FastDAW
