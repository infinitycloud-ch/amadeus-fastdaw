#pragma once

#include <JuceHeader.h>
#include <string>
#include <cstdint>

namespace FastDAW {

// Forward declaration
class Mixer;

/**
 * Exporter - Export WAV Sprint 2/5
 *
 * Exporte audio vers fichier WAV
 * Sprint 2: Export buffer simple mono
 * Sprint 5: Export Mixer complet stéréo
 */
class Exporter {
public:
    // Settings d'export
    struct ExportSettings {
        double sampleRate = 48000.0;
        int bitDepth = 16;
        int numChannels = 2;  // Stéréo par défaut
        double durationSeconds = 10.0;
        bool exportSeparateTracks = false;  // TODO Sprint futur
    };

    Exporter();
    ~Exporter();

    // === Sprint 2: Export buffer simple (backward compat) ===
    // Exporte un buffer audio vers WAV
    // buffer: buffer audio mono (float -1.0 à 1.0)
    // numSamples: nombre de samples dans le buffer
    // path: chemin du fichier de sortie
    // Returns: true si succès, false sinon
    bool exportWav(const float* buffer, int numSamples, const std::string& path);

    // === Sprint 5: Export Mixer complet ===
    // Exporte le mix complet depuis Mixer
    // mixer: référence au mixer
    // outputPath: chemin fichier WAV de sortie
    // settings: paramètres d'export
    // Returns: true si succès
    bool exportMix(Mixer& mixer, const juce::String& outputPath, const ExportSettings& settings);

    // Constantes audio
    static constexpr int SAMPLE_RATE = 48000;
    static constexpr int BITS_PER_SAMPLE = 16;

private:
    // Écrit le header WAV
    bool writeWavHeader(FILE* file, int numSamples, int numChannels);

    // Convertit float [-1.0, 1.0] vers int16_t
    int16_t floatToInt16(float sample);
};

} // namespace FastDAW
