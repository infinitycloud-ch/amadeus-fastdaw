#include "AudioEngine/SimpleOscillator.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace FastDAW {

SimpleOscillator::SimpleOscillator()
    : m_sampleRate(44100.0)
    , m_frequency(440.0)
    , m_phase(0.0)
    , m_phaseIncrement(0.0)
{
    updatePhaseIncrement();
}

void SimpleOscillator::prepare(double sampleRate) {
    m_sampleRate = sampleRate;
    updatePhaseIncrement();
}

void SimpleOscillator::setFrequency(double frequency) {
    m_frequency = frequency;
    updatePhaseIncrement();
}

void SimpleOscillator::renderNextBlock(float* buffer, int numSamples) {
    for (int i = 0; i < numSamples; ++i) {
        // Génération sinus
        buffer[i] = static_cast<float>(std::sin(m_phase * 2.0 * M_PI));

        // Avance la phase
        m_phase += m_phaseIncrement;

        // Wrap phase entre 0.0 et 1.0
        if (m_phase >= 1.0) {
            m_phase -= 1.0;
        }
    }
}

void SimpleOscillator::reset() {
    m_phase = 0.0;
}

void SimpleOscillator::updatePhaseIncrement() {
    m_phaseIncrement = m_frequency / m_sampleRate;
}

} // namespace FastDAW
