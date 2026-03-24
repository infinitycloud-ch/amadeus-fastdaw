#include "Track.h"
#include "AudioEngine/SimpleOscillator.h"
#include "AudioEngine/FXChain.h"
#include <cstring>
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace FastDAW {

Track::Track()
    : m_oscillator(nullptr)
    , m_volume(0.7f)
    , m_mute(false)
    , m_solo(false)
    , m_armed(false)
    , m_pan(0.0f)  // Center
    , m_levelRMS(0.0f)
    , m_levelPeak(0.0f)
{
    m_fxChain = std::make_unique<FXChain>();
}

Track::~Track() {
    // Non-owning pointer, pas de delete
}

void Track::prepare(double sampleRate, int maxBufferSize) {
    m_fxChain->prepare(sampleRate, maxBufferSize);
}

void Track::connect(SimpleOscillator* oscillator) {
    m_oscillator = oscillator;
}

void Track::process(juce::AudioBuffer<float>& buffer, int numSamples, const juce::MidiBuffer& midiMessages) {
    // 1. Parse MIDI et notifie UI (Sprint 3)
    if (onMidiEvent) {
        for (const auto metadata : midiMessages) {
            auto message = metadata.getMessage();

            if (message.isNoteOn()) {
                int note = message.getNoteNumber();
                float velocity = message.getFloatVelocity();
                onMidiEvent(note, velocity, true);
            }
            else if (message.isNoteOff()) {
                int note = message.getNoteNumber();
                float velocity = message.getFloatVelocity();
                onMidiEvent(note, velocity, false);
            }
        }
    }

    // 2. Génération audio
    if (!m_oscillator || m_mute) {
        // Silence si mute ou pas d'oscillateur
        buffer.clear();
        m_levelRMS = 0.0f;
        m_levelPeak = 0.0f;
        return;
    }

    // Génère signal mono dans canal 0
    float* monoBuffer = buffer.getWritePointer(0);
    m_oscillator->renderNextBlock(monoBuffer, numSamples);

    // Copie mono → stéréo (avant FX/Pan)
    buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    // 3. FX Chain (Sprint 5)
    m_fxChain->process(buffer, const_cast<juce::MidiBuffer&>(midiMessages));

    // 4. Pan (Sprint 5)
    applyPan(buffer, numSamples);

    // 5. Volume
    buffer.applyGain(m_volume);

    // 6. Metering (Sprint 4)
    updateMetering(buffer, numSamples);
}

void Track::setVolume(float volume) {
    m_volume = std::max(0.0f, std::min(1.0f, volume));
}

void Track::setMute(bool mute) {
    m_mute = mute;
}

void Track::setSolo(bool solo) {
    m_solo = solo;
}

void Track::setArmed(bool armed) {
    m_armed = armed;
}

void Track::setPan(float pan) {
    m_pan = std::max(-1.0f, std::min(1.0f, pan));
}

FXChain& Track::getFXChain() {
    return *m_fxChain;
}

//==============================================================================
// Private helpers

void Track::applyPan(juce::AudioBuffer<float>& buffer, int numSamples) {
    // Constant power pan law
    // Pan range: -1.0 (L) à +1.0 (R)
    // Center (0.0): L=0.707, R=0.707 (-3dB)

    float panRad = m_pan * static_cast<float>(M_PI) / 4.0f;  // -45° à +45°
    float gainL = std::cos(panRad);
    float gainR = std::sin(panRad) + std::cos(panRad);  // Constant power

    // Applique gains
    buffer.applyGain(0, 0, numSamples, gainL);  // Left
    buffer.applyGain(1, 0, numSamples, gainR);  // Right
}

void Track::updateMetering(const juce::AudioBuffer<float>& buffer, int numSamples) {
    // RMS calculation (stéréo)
    float sumSquares = 0.0f;
    for (int ch = 0; ch < 2; ++ch) {
        for (int i = 0; i < numSamples; ++i) {
            float sample = buffer.getSample(ch, i);
            sumSquares += sample * sample;
        }
    }
    float rmsInstant = std::sqrt(sumSquares / (numSamples * 2));

    // RMS smoothing (attack/release)
    const float attack = 0.7f;   // ~30ms rise time
    const float release = 0.95f; // ~100ms fall time

    if (rmsInstant > m_levelRMS) {
        // Attack
        m_levelRMS = attack * m_levelRMS + (1.0f - attack) * rmsInstant;
    } else {
        // Release
        m_levelRMS = release * m_levelRMS + (1.0f - release) * rmsInstant;
    }

    // Peak calculation (stéréo)
    float peakInstant = 0.0f;
    for (int ch = 0; ch < 2; ++ch) {
        for (int i = 0; i < numSamples; ++i) {
            peakInstant = std::max(peakInstant, std::abs(buffer.getSample(ch, i)));
        }
    }

    // Peak decay
    const float peakDecay = 0.93f;
    m_levelPeak = std::max(peakInstant, m_levelPeak * peakDecay);
}

} // namespace FastDAW
