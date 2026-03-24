#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <vector>

namespace FastDAW {

/**
 * MasterRecorder - Capture audio temps réel du Master Bus (Sprint C)
 *
 * Responsabilités :
 * - Capture audio 48kHz / 32-bit float
 * - Buffer circulaire pour recording temps réel
 * - Export WAV haute résolution
 *
 * Thread-safety :
 * - process() appelé depuis audio thread
 * - start/stop/export depuis UI thread
 * - Atomic state pour synchronisation
 */
class MasterRecorder {
public:
    MasterRecorder();
    ~MasterRecorder();

    // === Configuration ===
    void prepare(double sampleRate, int maxBufferSize);

    // === Recording Control (UI Thread) ===
    void startRecording();
    void stopRecording();
    bool isRecording() const { return recording.load(std::memory_order_relaxed); }

    // === Audio Processing (Audio Thread) ===
    void process(const juce::AudioBuffer<float>& buffer);

    // === Export ===
    // Export recorded audio to WAV file
    // Returns true on success, false on failure
    bool exportToWav(const juce::File& outputFile);

    // Get recorded duration in seconds
    double getRecordedDuration() const;

    // Get recorded sample count
    int64_t getRecordedSampleCount() const;

    // Clear recorded data
    void clearRecording();

private:
    // Recording state
    std::atomic<bool> recording{false};

    // Audio parameters
    double sampleRate{48000.0};
    int maxBufferSize{512};

    // Recorded data (stereo interleaved)
    std::vector<float> recordedData;
    std::atomic<int64_t> recordedSamples{0};

    // Thread safety
    juce::CriticalSection recordLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterRecorder)
};

} // namespace FastDAW
