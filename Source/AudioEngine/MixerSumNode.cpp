#include "MixerSumNode.h"

namespace FastDAW {

//==============================================================================
// Constructor / Destructor
//==============================================================================

MixerSumNode::MixerSumNode(int numTracks)
    : AudioProcessor(getDefaultBusesProperties())
    , numInputTracks(numTracks)
{
    // SPRINT 45 FIX: BusesProperties passed to parent constructor
    // This ensures the graph recognizes stereo in/out configuration
}

//==============================================================================
// AudioProcessor Lifecycle
//==============================================================================

void MixerSumNode::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // No internal state to prepare (stateless summing)
    (void)sampleRate;
    (void)samplesPerBlock;
}

void MixerSumNode::releaseResources()
{
    // No resources to release
}

//==============================================================================
// Audio Processing
//==============================================================================

void MixerSumNode::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    (void)midiMessages;  // No MIDI processing
    // Sprint 17: Simplified summing node - passthrough
    // JUCE's AudioProcessorGraph automatically sums multiple connections to the same input.

    // DEBUG: Check if we receive audio
    static int dbgCounter = 0;
    if (++dbgCounter % 500 == 0) {
        float level = buffer.getMagnitude(0, 0, buffer.getNumSamples());
        DBG("MixerSumNode: level=" << level << " ch=" << buffer.getNumChannels() << " samples=" << buffer.getNumSamples());
    }
}

// SPRINT 44 FIX: Enable connections
bool MixerSumNode::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Only support Stereo In -> Stereo Out
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    return true;
}

//==============================================================================
// Configuration
//==============================================================================

void MixerSumNode::setNumTracks(int numTracks)
{
    numInputTracks = numTracks;

    // Note: Changing bus layout at runtime requires graph rebuild
    // The Mixer will handle graph reconstruction when calling this
}

} // namespace FastDAW
