#pragma once

#include "AudioEngine/AudioEngineCore.h"
#include <string>

namespace FastDAW {

/**
 * Exporter - Export WAV offline Sprint 1
 * Génère un fichier WAV à partir du moteur audio
 */
class Exporter {
public:
    Exporter();

    // Exporte vers un fichier WAV
    // engine: moteur audio à utiliser
    // filename: nom du fichier de sortie
    // durationSeconds: durée de l'export en secondes
    // sampleRate: fréquence d'échantillonnage (44100 ou 48000)
    // Returns: true si succès, false sinon
    bool exportToWav(AudioEngineCore& engine,
                     const std::string& filename,
                     double durationSeconds,
                     int sampleRate = 44100);

private:
    // Écrit le header WAV
    bool writeWavHeader(FILE* file, int numChannels, int sampleRate, int numSamples);

    // Convertit float [-1.0, 1.0] vers int16
    short floatToInt16(float sample);
};

} // namespace FastDAW
