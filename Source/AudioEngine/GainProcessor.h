#pragma once

#include <JuceHeader.h>
#include <atomic>

namespace FastDAW {

/**
 * GainProcessor - Simple gain/volume control node for AudioProcessorGraph
 *
 * Sprint 23: Master volume control in GoldenGraph mode
 *
 * Features:
 * - Thread-safe volume changes via atomic
 * - Linear gain (0.0 = silence, 1.0 = unity)
 * - Stereo in/out passthrough
 * - Zero latency
 */
class GainProcessor : public juce::AudioProcessor {
public:
    GainProcessor();
    ~GainProcessor() override = default;

    //==========================================================================
    // AudioProcessor overrides

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    //==========================================================================
    // Gain control (thread-safe)

    /**
     * setGain - Set linear gain (0.0 = silence, 1.0 = unity, >1.0 = boost)
     * @param newGain Linear gain value
     */
    void setGain(float newGain);

    /**
     * getGain - Get current gain value
     * @return Linear gain (0.0-1.0+)
     */
    float getGain() const;

    //==========================================================================
    // Required AudioProcessor info

    const juce::String getName() const override { return "GainProcessor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override
    {
        // Support stereo in/out only
        if (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() &&
            layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo())
            return true;
        return false;
    }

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

private:
    std::atomic<float> gain;  // Thread-safe gain value

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GainProcessor)
};

} // namespace FastDAW
