#include "GainProcessor.h"

namespace FastDAW {

//==============================================================================
// Constructor
//==============================================================================

GainProcessor::GainProcessor()
    : juce::AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo())
        .withOutput("Output", juce::AudioChannelSet::stereo()))
    , gain(1.0f)  // Unity gain by default
{
}

//==============================================================================
// AudioProcessor Lifecycle
//==============================================================================

void GainProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(sampleRate, samplesPerBlock);
    // No preparation needed for gain
}

void GainProcessor::releaseResources()
{
    // No resources to release
}

//==============================================================================
// Audio Processing
//==============================================================================

void GainProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);  // No MIDI processing

    // Get current gain value (thread-safe)
    float currentGain = gain.load(std::memory_order_relaxed);

    // Apply gain to all channels
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        buffer.applyGain(channel, 0, buffer.getNumSamples(), currentGain);
    }
}

//==============================================================================
// Gain Control
//==============================================================================

void GainProcessor::setGain(float newGain)
{
    // Clamp to reasonable range (0.0 to 2.0 = +6dB max)
    newGain = juce::jlimit(0.0f, 2.0f, newGain);
    gain.store(newGain, std::memory_order_relaxed);
}

float GainProcessor::getGain() const
{
    return gain.load(std::memory_order_relaxed);
}

} // namespace FastDAW
