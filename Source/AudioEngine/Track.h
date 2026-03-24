#pragma once

#include "AudioEngine/SimpleOscillator.h"

namespace FastDAW {

/**
 * Track - Piste audio minimale Sprint 1
 * Contient un oscillateur, volume et mute
 */
class Track {
public:
    Track();

    // Initialise la piste avec le sample rate
    void prepare(double sampleRate);

    // Traite un bloc audio
    // buffer: buffer audio stéréo (interleaved L/R)
    // numSamples: nombre de samples par canal
    void processBlock(float* buffer, int numSamples);

    // Contrôles
    void setVolume(float volume);  // 0.0 à 1.0
    void setMute(bool mute);
    void setMidiInput(int inputIndex);  // Sprint 7: 0=None, 1=CASIO, 2=Built-in, 3=Virtual

    float getVolume() const { return m_volume; }
    bool isMuted() const { return m_mute; }

private:
    SimpleOscillator m_oscillator;
    float m_volume;
    bool m_mute;
    float* m_tempBuffer;  // Buffer temporaire mono
    int m_tempBufferSize;
};

} // namespace FastDAW
