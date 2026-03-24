#include "AudioEngine/AudioEngineCore.h"

namespace FastDAW {

// STUB VERSION - Sprint 10 Backend Compatibility
// AudioEngineCore is deprecated (Sprint 1), replaced by AudioEngine (Sprint 6)
// This stub exists only for Exporter.cpp compatibility

AudioEngineCore::AudioEngineCore()
    : m_sampleRate(48000.0)
    , m_maxBufferSize(512)
{
}

AudioEngineCore::~AudioEngineCore() {
}

void AudioEngineCore::prepare(double newSampleRate, int newMaxBufferSize) {
    m_sampleRate = newSampleRate;
    m_maxBufferSize = newMaxBufferSize;
    m_track.prepare(newSampleRate);
}

void AudioEngineCore::processBlock(float* buffer, int numSamples) {
    // Stub: clear buffer (silence)
    for (int i = 0; i < numSamples * 2; ++i) {
        buffer[i] = 0.0f;
    }
}

} // namespace FastDAW
