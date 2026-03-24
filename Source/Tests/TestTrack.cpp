/**
 * TestTrack.cpp
 * Sprint 2 - Tests unitaires Track
 * TINTIN QA
 */

#include "catch.hpp"
#include "AudioEngine/Track.h"
#include <vector>
#include <cmath>

using namespace FastDAW;

// ========================================
// T01: Track volume clamp [0.0, 1.0]
// ========================================
TEST_CASE("T01 - Track volume clamp entre 0.0 et 1.0", "[track][unit][sprint2][T01]") {
    Track track;
    track.prepare(44100.0);

    SECTION("Volume = 0.5 reste 0.5") {
        track.setVolume(0.5f);
        REQUIRE(track.getVolume() == 0.5f);
    }

    SECTION("Volume < 0.0 clampé à 0.0") {
        track.setVolume(-0.5f);
        REQUIRE(track.getVolume() == 0.0f);
    }

    SECTION("Volume > 1.0 clampé à 1.0") {
        track.setVolume(1.5f);
        REQUIRE(track.getVolume() == 1.0f);
    }

    SECTION("Volume = 0.0 valide") {
        track.setVolume(0.0f);
        REQUIRE(track.getVolume() == 0.0f);
    }

    SECTION("Volume = 1.0 valide") {
        track.setVolume(1.0f);
        REQUIRE(track.getVolume() == 1.0f);
    }
}

// ========================================
// T02: Track mute produit silence complet
// ========================================
TEST_CASE("T02 - Track mute produit silence complet", "[track][unit][sprint2][T02]") {
    Track track;
    track.prepare(44100.0);

    SECTION("Mute activé produit silence") {
        track.setMute(true);
        REQUIRE(track.isMuted() == true);

        // Buffer stéréo interleaved (512 samples/canal = 1024 floats)
        std::vector<float> buffer(1024, 999.0f); // Pré-rempli avec valeur non-nulle
        track.processBlock(buffer.data(), 512);

        // Vérifier que TOUS les samples sont à zéro
        for (size_t i = 0; i < buffer.size(); ++i) {
            REQUIRE(buffer[i] == 0.0f);
        }
    }

    SECTION("Mute désactivé produit signal") {
        track.setMute(false);
        track.setVolume(0.7f);
        REQUIRE(track.isMuted() == false);

        std::vector<float> buffer(1024, 0.0f);
        track.processBlock(buffer.data(), 512);

        // Au moins un sample doit être non-nul (oscillateur génère signal)
        bool hasSignal = false;
        for (size_t i = 0; i < buffer.size(); ++i) {
            if (std::abs(buffer[i]) > 0.01f) {
                hasSignal = true;
                break;
            }
        }
        REQUIRE(hasSignal);
    }
}

// ========================================
// T03: Track processBlock génère stéréo interleaved
// ========================================
TEST_CASE("T03 - Track processBlock génère stéréo interleaved", "[track][unit][sprint2][T03]") {
    Track track;
    track.prepare(44100.0);
    track.setMute(false);
    track.setVolume(1.0f);

    SECTION("Stéréo interleaved: L/R identiques (oscillateur mono)") {
        std::vector<float> buffer(1024, 0.0f); // 512 samples/canal
        track.processBlock(buffer.data(), 512);

        // L'oscillateur génère mono → copié en stéréo
        // buffer[0] = L, buffer[1] = R, buffer[2] = L, buffer[3] = R...
        for (int i = 0; i < 512; ++i) {
            float left = buffer[i * 2];
            float right = buffer[i * 2 + 1];

            // L et R doivent être identiques (mono dupliqué)
            REQUIRE(left == right);
        }
    }

    SECTION("Buffer taille variable: 64 samples") {
        std::vector<float> buffer(128, 0.0f); // 64 * 2
        track.processBlock(buffer.data(), 64);

        // Pas de crash + signal présent
        bool hasSignal = false;
        for (float sample : buffer) {
            if (std::abs(sample) > 0.01f) {
                hasSignal = true;
                break;
            }
        }
        REQUIRE(hasSignal);
    }

    SECTION("Buffer taille variable: 1024 samples") {
        std::vector<float> buffer(2048, 0.0f); // 1024 * 2
        track.processBlock(buffer.data(), 1024);

        // Pas de crash
        bool hasSignal = false;
        for (float sample : buffer) {
            if (std::abs(sample) > 0.01f) {
                hasSignal = true;
                break;
            }
        }
        REQUIRE(hasSignal);
    }
}
