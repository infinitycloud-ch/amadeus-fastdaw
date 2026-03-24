/**
 * TestExporter.cpp
 * Sprint 2 - Tests unitaires Exporter
 * TINTIN QA
 */

#include "catch.hpp"
#include "AudioEngine/Exporter.h"
#include "AudioEngine/AudioEngineCore.h"
#include <fstream>
#include <cstring>
#include <cstdio>

using namespace FastDAW;

// ========================================
// T04: Exporter génère header WAV valide
// ========================================
TEST_CASE("T04 - Exporter génère header WAV valide", "[exporter][unit][sprint2][T04]") {
    Exporter exporter;
    AudioEngineCore engine;

    const char* testFile = "/tmp/fastdaw_test_header.wav";

    SECTION("Header RIFF présent") {
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        // Lire les 4 premiers bytes
        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        char riff[4];
        file.read(riff, 4);
        REQUIRE(strncmp(riff, "RIFF", 4) == 0);

        file.close();
        std::remove(testFile);
    }

    SECTION("Header WAVE présent à offset 8") {
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // Skip RIFF (4 bytes) + file size (4 bytes)
        file.seekg(8);

        char wave[4];
        file.read(wave, 4);
        REQUIRE(strncmp(wave, "WAVE", 4) == 0);

        file.close();
        std::remove(testFile);
    }

    SECTION("Chunk fmt présent avec format PCM") {
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // Cherche "fmt " chunk à offset 12
        file.seekg(12);
        char fmt[4];
        file.read(fmt, 4);
        REQUIRE(strncmp(fmt, "fmt ", 4) == 0);

        // Lit taille fmt chunk (devrait être 16)
        int fmtSize;
        file.read(reinterpret_cast<char*>(&fmtSize), 4);
        REQUIRE(fmtSize == 16);

        // Lit audio format (devrait être 1 = PCM)
        short audioFormat;
        file.read(reinterpret_cast<char*>(&audioFormat), 2);
        REQUIRE(audioFormat == 1);

        file.close();
        std::remove(testFile);
    }

    SECTION("Chunk data présent") {
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // Cherche "data" chunk à offset 36
        file.seekg(36);
        char data[4];
        file.read(data, 4);
        REQUIRE(strncmp(data, "data", 4) == 0);

        file.close();
        std::remove(testFile);
    }
}

// ========================================
// T05: Exporter respecte sample rate 48 kHz
// ========================================
TEST_CASE("T05 - Exporter respecte sample rate 48 kHz", "[exporter][unit][sprint2][T05]") {
    Exporter exporter;
    AudioEngineCore engine;

    const char* testFile = "/tmp/fastdaw_test_samplerate.wav";

    SECTION("Header contient 48000 Hz") {
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // fmt chunk: skip "fmt " (4) + size (4) + audioFormat (2) + numChannels (2)
        // sampleRate à offset 24
        file.seekg(24);

        int sampleRate;
        file.read(reinterpret_cast<char*>(&sampleRate), 4);
        REQUIRE(sampleRate == 48000);

        file.close();
        std::remove(testFile);
    }

    SECTION("ByteRate calculé correctement pour 48 kHz stéréo 16-bit") {
        // ByteRate = sampleRate * numChannels * bytesPerSample
        // 48000 * 2 * 2 = 192000
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // ByteRate à offset 28
        file.seekg(28);

        int byteRate;
        file.read(reinterpret_cast<char*>(&byteRate), 4);
        REQUIRE(byteRate == 192000);

        file.close();
        std::remove(testFile);
    }
}

// ========================================
// T06: Exporter produit fichier stéréo 16-bit PCM
// ========================================
TEST_CASE("T06 - Exporter produit fichier stéréo 16-bit PCM", "[exporter][unit][sprint2][T06]") {
    Exporter exporter;
    AudioEngineCore engine;

    const char* testFile = "/tmp/fastdaw_test_stereo.wav";

    SECTION("Header indique 2 canaux") {
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // numChannels à offset 22
        file.seekg(22);

        short numChannels;
        file.read(reinterpret_cast<char*>(&numChannels), 2);
        REQUIRE(numChannels == 2);

        file.close();
        std::remove(testFile);
    }

    SECTION("Header indique 16 bits par sample") {
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // bitsPerSample à offset 34
        file.seekg(34);

        short bitsPerSample;
        file.read(reinterpret_cast<char*>(&bitsPerSample), 2);
        REQUIRE(bitsPerSample == 16);

        file.close();
        std::remove(testFile);
    }

    SECTION("BlockAlign correct pour stéréo 16-bit") {
        // BlockAlign = numChannels * bytesPerSample = 2 * 2 = 4
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // blockAlign à offset 32
        file.seekg(32);

        short blockAlign;
        file.read(reinterpret_cast<char*>(&blockAlign), 2);
        REQUIRE(blockAlign == 4);

        file.close();
        std::remove(testFile);
    }

    SECTION("Taille data chunk cohérente avec durée") {
        // 0.1 sec à 48000 Hz = 4800 samples
        // Stéréo 16-bit: 4800 * 2 * 2 = 19200 bytes
        bool success = exporter.exportToWav(engine, testFile, 0.1, 48000);
        REQUIRE(success);

        std::ifstream file(testFile, std::ios::binary);
        REQUIRE(file.is_open());

        // dataSize à offset 40
        file.seekg(40);

        int dataSize;
        file.read(reinterpret_cast<char*>(&dataSize), 4);

        // Tolérance: ±bufferSize (512 samples * 2 canaux * 2 bytes)
        int expectedSize = 19200;
        int tolerance = 2048;
        REQUIRE(dataSize >= expectedSize - tolerance);
        REQUIRE(dataSize <= expectedSize + tolerance);

        file.close();
        std::remove(testFile);
    }
}
