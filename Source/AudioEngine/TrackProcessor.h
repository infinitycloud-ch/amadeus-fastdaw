#pragma once

#include <JuceHeader.h>
#include <atomic>

namespace FastDAW {

// Forward declaration
class ThreadSafeParams;

/**
 * TrackProcessor - Apply volume + pan to track audio (Sprint 18)
 *
 * Responsabilités :
 * - Apply smoothed volume (0.0-1.0) to audio buffer
 * - Apply pan law (-1.0 left, 0.0 center, +1.0 right)
 * - Read from ThreadSafeParams (lock-free)
 * - Process in real-time (audio thread)
 *
 * Pan Law :
 * - Constant power panning (-3 dB center)
 * - Pan -1.0 : L=1.0, R=0.0
 * - Pan  0.0 : L=0.707, R=0.707 (-3 dB)
 * - Pan +1.0 : L=0.0, R=1.0
 *
 * Volume Application :
 * - Linear gain multiplication
 * - Smoothed to avoid clicks (from ThreadSafeParams)
 *
 * Chain Position :
 * - AFTER FX chain
 * - BEFORE MeteringProcessor (VU meters measure post-fader)
 *
 * Thread-safety :
 * - Audio thread only (processBlock)
 * - Reads smoothed params from ThreadSafeParams (atomic)
 */
class TrackProcessor : public juce::AudioProcessor {
public:
    /**
     * Constructor
     * @param params Pointer to ThreadSafeParams (not owned)
     */
    explicit TrackProcessor(ThreadSafeParams* params);
    ~TrackProcessor() override = default;

    //==========================================================================
    // AudioProcessor overrides

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    // SPRINT 44 FIX
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    //==========================================================================
    // Required AudioProcessor info

    const juce::String getName() const override { return "TrackProcessor"; }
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

private:
    ThreadSafeParams* params;  // Not owned (points to TrackEngine::params)

    // Pan law constants
    static constexpr float PAN_CENTER_ATTENUATION = 0.707106781f;  // sqrt(0.5) = -3 dB

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackProcessor)
};

} // namespace FastDAW
