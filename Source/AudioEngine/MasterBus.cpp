#include "MasterBus.h"
#include <cmath>
#include <algorithm>

namespace FastDAW {

MasterBus::MasterBus()
    : volume(0.14f) // Default -17 dB
    , levelRMS(0.0f)
    , levelPeak(0.0f)
{
    fxChain = std::make_unique<FXChain>();
    recorder = std::make_unique<MasterRecorder>();
}

MasterBus::~MasterBus() {
}

void MasterBus::prepare(double newSampleRate, int newMaxBufferSize) {
    sampleRate = newSampleRate;
    maxBufferSize = newMaxBufferSize;

    fxChain->prepare(sampleRate, maxBufferSize);
    recorder->prepare(sampleRate, maxBufferSize);
}

void MasterBus::process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    const int numSamples = buffer.getNumSamples();

    // DEBUG: Check input level
    static int dbgCounter = 0;
    if (++dbgCounter % 500 == 0) {
        float maxIn = buffer.getMagnitude(0, 0, numSamples);
        DBG("MasterBus IN: level=" << maxIn << " volume=" << volume);
    }

    // 1. FX Chain master
    fxChain->process(buffer, midi);

    // 2. Volume
    buffer.applyGain(volume);

    // 3. Recording (capture post-volume audio)
    recorder->process(buffer);

    // 4. Metering

    // RMS calculation (stéréo)
    float sumSquares = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        for (int i = 0; i < numSamples; ++i) {
            float sample = buffer.getSample(ch, i);
            sumSquares += sample * sample;
        }
    }
    float rmsInstant = std::sqrt(sumSquares / (numSamples * buffer.getNumChannels()));

    // RMS smoothing (thread-safe atomic operations)
    const float attack = 0.7f;
    const float release = 0.95f;

    float currentRMS = levelRMS.load(std::memory_order_relaxed);
    float newRMS;
    if (rmsInstant > currentRMS) {
        newRMS = attack * currentRMS + (1.0f - attack) * rmsInstant;
    } else {
        newRMS = release * currentRMS + (1.0f - release) * rmsInstant;
    }
    levelRMS.store(newRMS, std::memory_order_relaxed);

    // Peak calculation (stéréo)
    float peakInstant = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        for (int i = 0; i < numSamples; ++i) {
            peakInstant = std::max(peakInstant, std::abs(buffer.getSample(ch, i)));
        }
    }

    // Peak decay (thread-safe atomic operations)
    const float peakDecay = 0.93f;
    float currentPeak = levelPeak.load(std::memory_order_relaxed);
    float newPeak = std::max(peakInstant, currentPeak * peakDecay);
    levelPeak.store(newPeak, std::memory_order_relaxed);

    // DEBUG METERING: Show computed values (unconditional)
    if (dbgCounter % 500 == 0) {
        float afterGain = buffer.getMagnitude(0, 0, numSamples);
        DBG("MasterBus METERING: ch=" << buffer.getNumChannels() << " samples=" << numSamples << " afterGain=" << afterGain << " peakInstant=" << peakInstant << " newPeak=" << newPeak);
    }
}

void MasterBus::setVolume(float newVolume) {
    // Clamp 0.0-2.0 (0% - 200%, max +6dB)
    volume = std::max(0.0f, std::min(2.0f, newVolume));
}

float MasterBus::getVolume() const {
    return volume;
}

float MasterBus::getLevelRMS() const {
    return levelRMS;
}

float MasterBus::getLevelPeak() const {
    return levelPeak;
}

FXChain& MasterBus::getFXChain() {
    return *fxChain;
}

// === Recording (Sprint C) ===

void MasterBus::startRecording() {
    recorder->startRecording();
}

void MasterBus::stopRecording() {
    recorder->stopRecording();
}

bool MasterBus::isRecording() const {
    return recorder->isRecording();
}

MasterRecorder& MasterBus::getRecorder() {
    return *recorder;
}

bool MasterBus::exportRecording(const juce::File& outputFile) {
    return recorder->exportToWav(outputFile);
}

double MasterBus::getRecordedDuration() const {
    return recorder->getRecordedDuration();
}

} // namespace FastDAW
