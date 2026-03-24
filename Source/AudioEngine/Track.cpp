#include "AudioEngine/Track.h"
#include <cstring>
#include <algorithm>

namespace FastDAW {

Track::Track()
    : m_volume(0.7f)
    , m_mute(false)
    , m_tempBuffer(nullptr)
    , m_tempBufferSize(0)
{
}

void Track::prepare(double sampleRate) {
    m_oscillator.prepare(sampleRate);
    m_oscillator.setFrequency(440.0); // La 440 Hz
}

void Track::processBlock(float* buffer, int numSamples) {
    // Alloue buffer temporaire si nécessaire
    if (m_tempBufferSize < numSamples) {
        delete[] m_tempBuffer;
        m_tempBuffer = new float[numSamples];
        m_tempBufferSize = numSamples;
    }

    // Si mute, remplit de silence
    if (m_mute) {
        std::memset(buffer, 0, numSamples * 2 * sizeof(float));
        return;
    }

    // Génère le signal mono
    m_oscillator.renderNextBlock(m_tempBuffer, numSamples);

    // Applique le volume et copie en stéréo (interleaved L/R)
    for (int i = 0; i < numSamples; ++i) {
        float sample = m_tempBuffer[i] * m_volume;
        buffer[i * 2] = sample;      // Left
        buffer[i * 2 + 1] = sample;  // Right
    }
}

void Track::setVolume(float volume) {
    m_volume = std::max(0.0f, std::min(1.0f, volume));
}

void Track::setMute(bool mute) {
    m_mute = mute;
}

void Track::setMidiInput(int inputIndex) {
    // Sprint 7: Stub for UI callback
    // DUPONT1 TODO: Store inputIndex and route MIDI accordingly
    // 0=None, 1=CASIO USB-MIDI, 2=Built-in Keyboard, 3=Virtual MIDI
    (void)inputIndex;  // Prevent unused parameter warning
}

} // namespace FastDAW
