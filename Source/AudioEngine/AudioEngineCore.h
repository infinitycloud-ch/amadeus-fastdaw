#pragma once

#include "AudioEngine/Track.h"

//==============================================================================
// ⚠️ DEPRECATED - Sprint 1 Legacy Code
//==============================================================================
// AudioEngineCore a été remplacé par AudioEngine (Sprint 6+)
// Ce fichier est conservé pour compatibilité tests legacy uniquement.
//
// **NE PAS UTILISER dans nouveau code.**
// **Utilisez AudioEngine à la place.**
//
// Sera supprimé dans Sprint 17 après migration complète tests.
//==============================================================================

#warning "AudioEngineCore is deprecated - Use AudioEngine (Sprint 6+) instead"

namespace FastDAW {

/**
 * @deprecated Use AudioEngine instead (Sprint 6+)
 *
 * AudioEngineCore - Moteur audio principal Sprint 1 (LEGACY)
 * Gère une piste unique et le rendering
 *
 * Remplacé par: AudioEngine (multi-piste, AudioProcessorGraph, JUCE)
 */
class [[deprecated("Use AudioEngine instead")]] AudioEngineCore {
public:
    AudioEngineCore();
    ~AudioEngineCore();

    // Initialise le moteur
    void prepare(double sampleRate, int maxBufferSize);

    // Traite un bloc audio
    // buffer: buffer stéréo interleaved (L/R/L/R...)
    // numSamples: nombre de samples par canal
    void processBlock(float* buffer, int numSamples);

    // Accès à la piste
    Track& getTrack() { return m_track; }

    double getSampleRate() const { return m_sampleRate; }

private:
    Track m_track;
    double m_sampleRate;
    int m_maxBufferSize;
};

} // namespace FastDAW
