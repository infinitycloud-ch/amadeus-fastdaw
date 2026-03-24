#pragma once

#include <cmath>

namespace FastDAW {

/**
 * SimpleOscillator - Générateur de signal sinusoïdal basique
 * Utilisé pour les tests audio Sprint 1
 */
class SimpleOscillator {
public:
    SimpleOscillator();

    // Initialise l'oscillateur avec le sample rate
    void prepare(double sampleRate);

    // Définit la fréquence de l'oscillateur (Hz)
    void setFrequency(double frequency);

    // Génère les samples audio dans le buffer
    // buffer: tableau de sortie
    // numSamples: nombre de samples à générer
    void renderNextBlock(float* buffer, int numSamples);

    // Reset la phase à zéro
    void reset();

private:
    double m_sampleRate;
    double m_frequency;
    double m_phase;
    double m_phaseIncrement;

    void updatePhaseIncrement();
};

} // namespace FastDAW
