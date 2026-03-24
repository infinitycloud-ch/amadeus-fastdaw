#include "Exporter.h"
#include "AudioEngine/Mixer.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <iostream>

namespace FastDAW {

Exporter::Exporter() {
}

Exporter::~Exporter() {
}

bool Exporter::exportWav(const float* buffer, int numSamples, const std::string& path) {
    if (!buffer || numSamples <= 0) {
        std::cerr << "Exporter: buffer invalide ou numSamples <= 0" << std::endl;
        return false;
    }

    // Ouvre le fichier
    FILE* file = fopen(path.c_str(), "wb");
    if (!file) {
        std::cerr << "Exporter: impossible d'ouvrir " << path << std::endl;
        return false;
    }

    // Écrit le header WAV (mono)
    if (!writeWavHeader(file, numSamples, 1)) {
        fclose(file);
        return false;
    }

    // Convertit et écrit les samples
    for (int i = 0; i < numSamples; ++i) {
        int16_t sample = floatToInt16(buffer[i]);
        fwrite(&sample, sizeof(int16_t), 1, file);
    }

    fclose(file);

    std::cout << "Exporter: fichier cree -> " << path << std::endl;
    std::cout << "  Format: " << SAMPLE_RATE << " Hz, 1 canal, "
              << BITS_PER_SAMPLE << "-bit PCM" << std::endl;
    std::cout << "  Samples: " << numSamples
              << " (" << (float)numSamples / SAMPLE_RATE << " sec)" << std::endl;

    return true;
}

bool Exporter::exportMix(Mixer& mixer, const juce::String& outputPath, const ExportSettings& settings) {
    const int sampleRate = static_cast<int>(settings.sampleRate);
    const int totalSamples = static_cast<int>(settings.durationSeconds * sampleRate);
    const int bufferSize = 512;  // Process par blocs de 512

    // Prépare le mixer
    mixer.prepare(sampleRate, bufferSize);

    // Ouvre fichier
    FILE* file = fopen(outputPath.toRawUTF8(), "wb");
    if (!file) {
        std::cerr << "Exporter: impossible d'ouvrir " << outputPath << std::endl;
        return false;
    }

    // Écrit header WAV
    if (!writeWavHeader(file, totalSamples, settings.numChannels)) {
        fclose(file);
        return false;
    }

    // Buffers de rendu
    juce::AudioBuffer<float> renderBuffer(settings.numChannels, bufferSize);
    juce::MidiBuffer midiBuffer;  // Vide pour export

    int samplesRemaining = totalSamples;
    int samplesProcessed = 0;

    std::cout << "Export en cours..." << std::endl;

    // Boucle de rendering
    while (samplesRemaining > 0) {
        int samplesToProcess = std::min(bufferSize, samplesRemaining);

        // Clear buffer
        renderBuffer.clear();

        // Process mixer
        mixer.process(renderBuffer, midiBuffer);

        // Convertit et écrit (interleaved stéréo)
        for (int i = 0; i < samplesToProcess; ++i) {
            for (int ch = 0; ch < settings.numChannels; ++ch) {
                float sample = renderBuffer.getSample(ch, i);
                int16_t sampleInt = floatToInt16(sample);
                fwrite(&sampleInt, sizeof(int16_t), 1, file);
            }
        }

        samplesRemaining -= samplesToProcess;
        samplesProcessed += samplesToProcess;

        // Progress
        if (samplesProcessed % (sampleRate / 2) == 0) {
            float progress = (float)samplesProcessed / totalSamples * 100.0f;
            std::cout << "  " << (int)progress << "%" << std::endl;
        }
    }

    fclose(file);

    std::cout << "Export termine: " << outputPath << std::endl;
    std::cout << "  Format: " << sampleRate << " Hz, "
              << settings.numChannels << " canaux, "
              << settings.bitDepth << "-bit PCM" << std::endl;
    std::cout << "  Duree: " << settings.durationSeconds << " secondes" << std::endl;

    return true;
}

bool Exporter::writeWavHeader(FILE* file, int numSamples, int numChannels) {
    const int byteRate = SAMPLE_RATE * numChannels * BITS_PER_SAMPLE / 8;
    const int blockAlign = numChannels * BITS_PER_SAMPLE / 8;
    const int dataSize = numSamples * numChannels * BITS_PER_SAMPLE / 8;
    const int fileSize = 36 + dataSize;

    // RIFF header
    fwrite("RIFF", 1, 4, file);
    fwrite(&fileSize, 4, 1, file);
    fwrite("WAVE", 1, 4, file);

    // fmt chunk
    fwrite("fmt ", 1, 4, file);
    int fmtSize = 16;
    fwrite(&fmtSize, 4, 1, file);
    int16_t audioFormat = 1;  // PCM
    fwrite(&audioFormat, 2, 1, file);
    int16_t channels = static_cast<int16_t>(numChannels);
    fwrite(&channels, 2, 1, file);
    int sampleRate = SAMPLE_RATE;
    fwrite(&sampleRate, 4, 1, file);
    fwrite(&byteRate, 4, 1, file);
    int16_t blockAlignShort = static_cast<int16_t>(blockAlign);
    fwrite(&blockAlignShort, 2, 1, file);
    int16_t bitsPerSampleShort = static_cast<int16_t>(BITS_PER_SAMPLE);
    fwrite(&bitsPerSampleShort, 2, 1, file);

    // data chunk
    fwrite("data", 1, 4, file);
    fwrite(&dataSize, 4, 1, file);

    return true;
}

int16_t Exporter::floatToInt16(float sample) {
    // Clamp [-1.0, 1.0]
    sample = std::max(-1.0f, std::min(1.0f, sample));

    // Convertit vers int16_t
    // Évite overflow à +1.0 en utilisant 32767.0f (pas 32768.0f)
    return static_cast<int16_t>(sample * 32767.0f);
}

} // namespace FastDAW
