#pragma once

#include <JuceHeader.h>

namespace FastDAW {

/**
 * MixerSumNode - Parallel track summing node (Sprint 17)
 *
 * Responsabilités :
 * - Receives summed audio from all tracks (graph sums automatically)
 * - Simple passthrough node (summing done by AudioProcessorGraph)
 * - Future: Could add master fader or effects here
 *
 * Architecture :
 * - Input : Stereo (2 channels) - pre-summed by AudioProcessorGraph
 * - Output : Stereo (2 channels)
 * - Processing : passthrough (zero latency)
 *
 * How it works :
 * - Multiple tracks connect to MixerSumNode inputs in parallel
 * - JUCE's AudioProcessorGraph automatically sums these connections
 * - MixerSumNode receives the summed buffer in processBlock()
 *
 * Thread-safety :
 * - Audio thread only (called from AudioProcessorGraph)
 */
class MixerSumNode : public juce::AudioProcessor {
public:
    /**
     * Constructor
     * @param numTracks Number of input tracks to sum (default 6)
     */
    explicit MixerSumNode(int numTracks = 6);

private:
    // Helper to create BusesProperties for constructor
    static juce::AudioProcessor::BusesProperties getDefaultBusesProperties()
    {
        return BusesProperties()
            .withInput("Input", juce::AudioChannelSet::stereo(), true)
            .withOutput("Output", juce::AudioChannelSet::stereo(), true);
    }

public:
    ~MixerSumNode() override = default;

    //==========================================================================
    // AudioProcessor overrides

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    // SPRINT 44 FIX: Enable connections
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    //==========================================================================
    // Required AudioProcessor info

    const juce::String getName() const override { return "MixerSumNode"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==========================================================================
    // Editor (not used - internal node)

    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }

    //==========================================================================
    // Program/State (not used)

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int index) override { (void)index; }
    const juce::String getProgramName(int index) override { (void)index; return "Default"; }
    void changeProgramName(int index, const juce::String& newName) override { (void)index; (void)newName; }

    void getStateInformation(juce::MemoryBlock& destData) override { (void)destData; }
    void setStateInformation(const void* data, int sizeInBytes) override { (void)data; (void)sizeInBytes; }

    //==========================================================================
    // Track connection

    /**
     * setNumTracks - Configure number of input tracks
     * @param numTracks Number of tracks (updates bus layout)
     */
    void setNumTracks(int numTracks);

    /**
     * getNumTracks - Get number of configured tracks
     */
    int getNumTracks() const { return numInputTracks; }

private:
    int numInputTracks;  // Number of input tracks (default 6)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerSumNode)
};

} // namespace FastDAW
