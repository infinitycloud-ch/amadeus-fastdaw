#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <cmath>

namespace FastDAW {

/**
 * MeteringProcessor - Real-time audio level metering (Sprint 17)
 *
 * Responsabilités :
 * - Mesure RMS (Root Mean Square) level
 * - Mesure Peak level
 * - Ballistics : smooth decay pour UI stable
 * - Thread-safe atomic updates pour UI read
 *
 * Architecture :
 * - Input → Measure → Output (passthrough, zero latency)
 * - Updates std::atomic<float> for RMS/Peak
 * - UI thread reads atomics (lock-free)
 *
 * Metering standards :
 * - RMS : energy-based measurement (perceived loudness)
 * - Peak : absolute max sample value (clipping detection)
 * - Decay : smooth falloff for visual stability
 *
 * Thread-safety :
 * - Audio thread : writes to atomics (processBlock)
 * - UI thread : reads from atomics (getLevelRMS/Peak)
 */
class MeteringProcessor : public juce::AudioProcessor {
public:
    MeteringProcessor();
    ~MeteringProcessor() override = default;

    //==========================================================================
    // AudioProcessor overrides

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    //==========================================================================
    // Metering access (UI thread safe)

    /**
     * getLevelRMS - Get current RMS level
     * @return RMS level 0.0-1.0 (linear, not dB)
     */
    float getLevelRMS() const;

    /**
     * getLevelPeak - Get current Peak level
     * @return Peak level 0.0-1.0 (linear, not dB)
     */
    float getLevelPeak() const;

    /**
     * reset - Reset metering state (called when transport stops)
     */
    void reset() override;

    /**
     * setExternalTargets - Set external atomic targets for metering values
     * @param rmsTarget Pointer to external RMS atomic (optional)
     * @param peakTarget Pointer to external Peak atomic (optional)
     *
     * If set, MeteringProcessor will update these external atomics in addition
     * to its internal values. This allows TrackEngine to own the metering state
     * while MeteringProcessor measures it.
     */
    void setExternalTargets(std::atomic<float>* rmsTarget, std::atomic<float>* peakTarget);

    /**
     * getClip - Get current clip detection state (Sprint 18)
     * @return true if clipping detected (peak > 0.99f), false after reset
     */
    bool getClip() const;

    /**
     * setExternalClipTarget - Set external atomic target for clip detection (Sprint 18)
     * @param clipTarget Pointer to external clip atomic (optional)
     *
     * If set, MeteringProcessor will update this external atomic with clip state.
     */
    void setExternalClipTarget(std::atomic<bool>* clipTarget);

    // SPRINT 42: Capture buffer for Pitch Detection
    void setCaptureEnabled(bool enabled) { captureEnabled = enabled; }
    const juce::AudioBuffer<float>& getLastBuffer() const { return lastBuffer; }

    //==========================================================================
    // Required AudioProcessor info

    const juce::String getName() const override { return "MeteringProcessor"; }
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
    // Metering state (atomic for thread-safe UI read)
    std::atomic<float> levelRMS;
    std::atomic<float> levelPeak;

    // External targets (optional - for TrackEngine integration)
    std::atomic<float>* externalRMS;
    std::atomic<float>* externalPeak;

    // Smoothing/ballistics
    float rmsSmoothed;      // Smoothed RMS value
    float peakHold;         // Peak hold value (decays slowly)

    // Sample rate (for decay calculations)
    double sampleRate;

    // Decay constants (faster decay for responsive VU meter)
    static constexpr float RMS_DECAY_COEFF = 0.97f;   // Fast decay for RMS (~300ms falloff)
    static constexpr float PEAK_DECAY_COEFF = 0.95f;  // Faster decay for peak (~200ms falloff)
    static constexpr float MIN_LEVEL = 0.0001f;       // Noise floor (avoid denormals)

    // Clip detection (Sprint 18)
    std::atomic<bool> clipDetected;         // Clip flag (> 0.99f)
    std::atomic<bool>* externalClip;        // External clip target (optional)
    int64_t clipResetCounter;               // Samples below 0.98f (for 100ms reset)
    bool wasAboveResetThreshold;            // Tracks if peak was >= 0.98f last buffer

    // Clip detection constants (Sprint 18)
    static constexpr float CLIP_THRESHOLD = 0.99f;      // Trigger clipping at > 0.99f
    static constexpr float CLIP_RESET_THRESHOLD = 0.98f; // Reset after < 0.98f for 100ms
    static constexpr int CLIP_RESET_MS = 100;           // 100ms hold time

    // SPRINT 42: Audio capture for Pitch Detection
    bool captureEnabled = false;
    juce::AudioBuffer<float> lastBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MeteringProcessor)
};

} // namespace FastDAW
