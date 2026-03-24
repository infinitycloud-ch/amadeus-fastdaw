#pragma once

#include "FXChain.h"
#include "MasterRecorder.h"
#include <JuceHeader.h>
#include <memory>

namespace FastDAW {

/**
 * MasterBus - Bus master avec volume + metering + FX
 *
 * Traitement final avant output
 * Volume 0.0-2.0 (jusqu'à +6dB)
 * Metering RMS + Peak
 * FX chain master optionnel
 */
class MasterBus {
public:
    MasterBus();
    ~MasterBus();

    // === Setup ===
    void prepare(double sampleRate, int maxBufferSize);

    // === Processing (audio thread) ===
    void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    // === Contrôles ===
    void setVolume(float volume);   // 0.0-2.0 (0-200%, max +6dB)
    float getVolume() const;

    // === Metering (lecture depuis UI thread) ===
    float getLevelRMS() const;
    float getLevelPeak() const;

    // === FX Chain ===
    FXChain& getFXChain();

    // === Recording (Sprint C) ===
    void startRecording();
    void stopRecording();
    bool isRecording() const;
    MasterRecorder& getRecorder();

    // Export recorded audio to WAV
    bool exportRecording(const juce::File& outputFile);
    double getRecordedDuration() const;

private:
    float volume;

    // Metering (écrit par audio thread, lu par UI thread)
    // Sprint 15: Thread-safe with atomic
    std::atomic<float> levelRMS;
    std::atomic<float> levelPeak;

    // FX chain master
    std::unique_ptr<FXChain> fxChain;

    // Sprint C: Master Recorder
    std::unique_ptr<MasterRecorder> recorder;

    double sampleRate;
    int maxBufferSize;
};

} // namespace FastDAW
