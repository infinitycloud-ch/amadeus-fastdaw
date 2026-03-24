#include "AudioEngine/AudioEngineCore.h"
#include "AudioEngine/Exporter.h"
#include <iostream>

int main(int argc, char* argv[]) {
    std::cout << "=== FastDAW Sprint 1 - Backend Test ===" << std::endl;
    std::cout << std::endl;

    // Crée le moteur audio
    FastDAW::AudioEngineCore engine;

    // Configure la piste
    FastDAW::Track& track = engine.getTrack();
    track.setVolume(0.7f);  // Volume à 70%
    track.setMute(false);   // Non muté

    std::cout << "Configuration:" << std::endl;
    std::cout << "  Piste 1: Oscillateur sinus 440 Hz" << std::endl;
    std::cout << "  Volume: " << (track.getVolume() * 100) << "%" << std::endl;
    std::cout << "  Mute: " << (track.isMuted() ? "OUI" : "NON") << std::endl;
    std::cout << std::endl;

    // Export WAV
    FastDAW::Exporter exporter;
    const std::string filename = "output.wav";
    const double duration = 3.0; // 3 secondes
    const int sampleRate = 44100;

    std::cout << "Lancement de l'export WAV..." << std::endl;
    bool success = exporter.exportToWav(engine, filename, duration, sampleRate);

    if (success) {
        std::cout << std::endl;
        std::cout << "SUCCESS: Fichier genere -> " << filename << std::endl;
        std::cout << std::endl;
        std::cout << "Pour ecouter:" << std::endl;
        std::cout << "  afplay " << filename << "   (macOS)" << std::endl;
        return 0;
    } else {
        std::cerr << std::endl;
        std::cerr << "ERREUR: Echec de l'export" << std::endl;
        return 1;
    }
}
