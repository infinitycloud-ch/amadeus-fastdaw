#include "AudioEngine/Exporter.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <iostream>

namespace FastDAW {

Exporter::Exporter() {
}

bool Exporter::exportToWav(AudioEngineCore& engine,
                           const std::string& filename,
                           double durationSeconds,
                           int sampleRate) {

    const int numChannels = 2; // Stéréo
    const int bufferSize = 512;
    const int totalSamples = static_cast<int>(durationSeconds * sampleRate);

    // Prépare le moteur
    engine.prepare(sampleRate, bufferSize);

    // Ouvre le fichier
    FILE* file = fopen(filename.c_str(), "wb");
    if (!file) {
        std::cerr << "Erreur: impossible d'ouvrir " << filename << std::endl;
        return false;
    }

    // Écrit le header WAV
    if (!writeWavHeader(file, numChannels, sampleRate, totalSamples)) {
        fclose(file);
        return false;
    }

    // Buffer audio temporaire
    float* audioBuffer = new float[bufferSize * numChannels];
    short* int16Buffer = new short[bufferSize * numChannels];

    int samplesRemaining = totalSamples;
    int samplesProcessed = 0;

    std::cout << "Export en cours..." << std::endl;

    // Boucle de rendering
    while (samplesRemaining > 0) {
        int samplesToProcess = std::min(bufferSize, samplesRemaining);

        // Reset buffer
        std::memset(audioBuffer, 0, bufferSize * numChannels * sizeof(float));

        // Process audio
        engine.processBlock(audioBuffer, samplesToProcess);

        // Convertit float -> int16
        for (int i = 0; i < samplesToProcess * numChannels; ++i) {
            int16Buffer[i] = floatToInt16(audioBuffer[i]);
        }

        // Écrit dans le fichier
        fwrite(int16Buffer, sizeof(short), samplesToProcess * numChannels, file);

        samplesRemaining -= samplesToProcess;
        samplesProcessed += samplesToProcess;

        // Progress
        if (samplesProcessed % (sampleRate / 2) == 0) {
            float progress = (float)samplesProcessed / totalSamples * 100.0f;
            std::cout << "  " << (int)progress << "%" << std::endl;
        }
    }

    // Cleanup
    delete[] audioBuffer;
    delete[] int16Buffer;
    fclose(file);

    std::cout << "Export termine: " << filename << std::endl;
    std::cout << "  Format: " << sampleRate << " Hz, " << numChannels << " canaux, 16-bit" << std::endl;
    std::cout << "  Duree: " << durationSeconds << " secondes" << std::endl;

    return true;
}

bool Exporter::writeWavHeader(FILE* file, int numChannels, int sampleRate, int numSamples) {
    const int bitsPerSample = 16;
    const int byteRate = sampleRate * numChannels * bitsPerSample / 8;
    const int blockAlign = numChannels * bitsPerSample / 8;
    const int dataSize = numSamples * numChannels * bitsPerSample / 8;
    const int fileSize = 36 + dataSize;

    // RIFF header
    fwrite("RIFF", 1, 4, file);
    fwrite(&fileSize, 4, 1, file);
    fwrite("WAVE", 1, 4, file);

    // fmt chunk
    fwrite("fmt ", 1, 4, file);
    int fmtSize = 16;
    fwrite(&fmtSize, 4, 1, file);
    short audioFormat = 1; // PCM
    fwrite(&audioFormat, 2, 1, file);
    short channels = static_cast<short>(numChannels);
    fwrite(&channels, 2, 1, file);
    fwrite(&sampleRate, 4, 1, file);
    fwrite(&byteRate, 4, 1, file);
    short blockAlignShort = static_cast<short>(blockAlign);
    fwrite(&blockAlignShort, 2, 1, file);
    short bitsPerSampleShort = static_cast<short>(bitsPerSample);
    fwrite(&bitsPerSampleShort, 2, 1, file);

    // data chunk
    fwrite("data", 1, 4, file);
    fwrite(&dataSize, 4, 1, file);

    return true;
}

short Exporter::floatToInt16(float sample) {
    // Clamp [-1.0, 1.0]
    sample = std::max(-1.0f, std::min(1.0f, sample));

    // Convertit vers int16
    return static_cast<short>(sample * 32767.0f);
}

} // namespace FastDAW
