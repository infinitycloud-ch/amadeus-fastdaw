/**
 * TestIntegration.cpp
 * Sprint 2 - Tests d'intégration
 * TINTIN QA
 *
 * Tests de bout-en-bout (AudioEngineCore + Track + Exporter)
 */

#include "catch.hpp"
#include "AudioEngine/AudioEngineCore.h"
#include "AudioEngine/Exporter.h"
#include <fstream>
#include <cstdio>
#include <cmath>
#include <vector>

using namespace FastDAW;

// ========================================
// T07: Export WAV complet et lisible
// ========================================
TEST_CASE("T07 - Export WAV complet et lisible", "[integration][sprint2][T07]") {
    AudioEngineCore engine;
    Exporter exporter;

    const char* outputPath = "/tmp/fastdaw_test_integration.wav";

    SECTION("Export 1 seconde de 440Hz sine réussit") {
        // Configure track
        engine.getTrack().setVolume(0.7f);
        engine.getTrack().setMute(false);

        bool success = exporter.exportToWav(engine, outputPath, 1.0, 48000);
        REQUIRE(success);

        // Vérifier fichier existe
        std::ifstream file(outputPath, std::ios::binary);
        REQUIRE(file.is_open());

        // Vérifier taille > 44 bytes (header minimum)
        file.seekg(0, std::ios::end);
        size_t fileSize = file.tellg();
        REQUIRE(fileSize > 44);

        // Taille attendue: 44 (header) + 1sec * 48000Hz * 2 canaux * 2 bytes
        // = 44 + 192000 = 192044 bytes
        size_t expectedSize = 192044;
        size_t tolerance = 4096; // Tolérance pour arrondi buffer
        REQUIRE(fileSize >= expectedSize - tolerance);
        REQUIRE(fileSize <= expectedSize + tolerance);

        file.close();
        std::remove(outputPath);
    }

    SECTION("Export WAV lisible par outils standards") {
        engine.getTrack().setVolume(0.5f);
        bool success = exporter.exportToWav(engine, outputPath, 0.5, 48000);
        REQUIRE(success);

        // Vérifier que file(1) reconnaît le format
        // (Ne peut pas exécuter file(1) dans tests, mais on vérifie header)
        std::ifstream file(outputPath, std::ios::binary);
        REQUIRE(file.is_open());

        char magic[4];
        file.read(magic, 4);
        REQUIRE(strncmp(magic, "RIFF", 4) == 0);

        file.close();
        std::remove(outputPath);
    }

    SECTION("Export courte durée (0.1 sec) valide") {
        bool success = exporter.exportToWav(engine, outputPath, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(outputPath, std::ios::binary);
        REQUIRE(file.is_open());

        // Taille attendue: 44 + 0.1*48000*2*2 = 44 + 19200 = 19244
        file.seekg(0, std::ios::end);
        size_t fileSize = file.tellg();
        REQUIRE(fileSize > 19000);
        REQUIRE(fileSize < 21000);

        file.close();
        std::remove(outputPath);
    }
}

// ========================================
// T08: Export avec mute = fichier silence
// ========================================
TEST_CASE("T08 - Export avec mute produit fichier silence", "[integration][sprint2][T08]") {
    AudioEngineCore engine;
    Exporter exporter;

    const char* outputPath = "/tmp/fastdaw_test_mute_export.wav";

    SECTION("Piste mutée produit WAV silencieux") {
        engine.getTrack().setMute(true);
        engine.getTrack().setVolume(1.0f); // Volume max mais muté

        bool success = exporter.exportToWav(engine, outputPath, 0.2, 48000);
        REQUIRE(success);

        // Lire data chunk et vérifier silence
        std::ifstream file(outputPath, std::ios::binary);
        REQUIRE(file.is_open());

        // Skip vers data (offset 44)
        file.seekg(44);

        // Lire tous les samples
        std::vector<short> samples(48000 * 2 * 0.2); // 0.2 sec stéréo @ 48kHz
        file.read(reinterpret_cast<char*>(samples.data()), samples.size() * sizeof(short));

        // Vérifier que TOUS les samples sont à zéro
        for (short sample : samples) {
            REQUIRE(sample == 0);
        }

        file.close();
        std::remove(outputPath);
    }

    SECTION("Mute activé en cours d'export") {
        // Note: dans implémentation actuelle, mute est fixé avant export
        // Ce test vérifie juste le comportement cohérent
        engine.getTrack().setMute(true);

        bool success = exporter.exportToWav(engine, outputPath, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(outputPath, std::ios::binary);
        file.seekg(44);

        // Lire premier sample
        short firstSample;
        file.read(reinterpret_cast<char*>(&firstSample), 2);
        REQUIRE(firstSample == 0);

        file.close();
        std::remove(outputPath);
    }
}

// ========================================
// T09: Volume affecte amplitude dans export
// ========================================
TEST_CASE("T09 - Volume affecte amplitude dans export", "[integration][sprint2][T09]") {
    AudioEngineCore engine;
    Exporter exporter;

    const char* outputPath1 = "/tmp/fastdaw_test_volume1.wav";
    const char* outputPath2 = "/tmp/fastdaw_test_volume0_5.wav";

    SECTION("Volume 1.0 produit amplitude maximale") {
        engine.getTrack().setVolume(1.0f);
        engine.getTrack().setMute(false);

        bool success = exporter.exportToWav(engine, outputPath1, 0.1, 48000);
        REQUIRE(success);

        // Lire samples et chercher amplitude maximale
        std::ifstream file(outputPath1, std::ios::binary);
        file.seekg(44);

        std::vector<short> samples(1000);
        file.read(reinterpret_cast<char*>(samples.data()), samples.size() * sizeof(short));

        short maxAmp = 0;
        for (short sample : samples) {
            if (std::abs(sample) > maxAmp) {
                maxAmp = std::abs(sample);
            }
        }

        // À volume 1.0, amplitude doit être proche du max (±32767)
        REQUIRE(maxAmp > 25000); // Au moins ~75% du max

        file.close();
        std::remove(outputPath1);
    }

    SECTION("Volume 0.5 réduit amplitude de moitié") {
        // Export à volume 1.0
        engine.getTrack().setVolume(1.0f);
        exporter.exportToWav(engine, outputPath1, 0.1, 48000);

        // Export à volume 0.5
        engine.getTrack().setVolume(0.5f);
        exporter.exportToWav(engine, outputPath2, 0.1, 48000);

        // Lire amplitudes
        std::ifstream file1(outputPath1, std::ios::binary);
        std::ifstream file2(outputPath2, std::ios::binary);

        file1.seekg(44);
        file2.seekg(44);

        std::vector<short> samples1(1000);
        std::vector<short> samples2(1000);

        file1.read(reinterpret_cast<char*>(samples1.data()), samples1.size() * sizeof(short));
        file2.read(reinterpret_cast<char*>(samples2.data()), samples2.size() * sizeof(short));

        // Trouve amplitude max de chaque export
        short maxAmp1 = 0, maxAmp2 = 0;
        for (size_t i = 0; i < samples1.size(); ++i) {
            if (std::abs(samples1[i]) > maxAmp1) maxAmp1 = std::abs(samples1[i]);
            if (std::abs(samples2[i]) > maxAmp2) maxAmp2 = std::abs(samples2[i]);
        }

        // maxAmp2 devrait être ~50% de maxAmp1
        float ratio = static_cast<float>(maxAmp2) / maxAmp1;
        REQUIRE(ratio > 0.4f);  // Tolérance: 40%-60%
        REQUIRE(ratio < 0.6f);

        file1.close();
        file2.close();
        std::remove(outputPath1);
        std::remove(outputPath2);
    }

    SECTION("Volume 0.0 produit silence") {
        engine.getTrack().setVolume(0.0f);
        engine.getTrack().setMute(false);

        bool success = exporter.exportToWav(engine, outputPath1, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(outputPath1, std::ios::binary);
        file.seekg(44);

        std::vector<short> samples(1000);
        file.read(reinterpret_cast<char*>(samples.data()), samples.size() * sizeof(short));

        // Tous samples devraient être zéro ou quasi-zéro
        for (short sample : samples) {
            REQUIRE(std::abs(sample) < 100); // Tolérance bruit numérique
        }

        file.close();
        std::remove(outputPath1);
    }
}
