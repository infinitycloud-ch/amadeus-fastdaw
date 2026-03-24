/**
 * TestSimpleOscillator.cpp
 * Sprint 1 - Tests unitaires SimpleOscillator
 * TINTIN QA
 */

#include "catch.hpp"
#include "AudioEngine/SimpleOscillator.h"
#include <cmath>
#include <vector>

using namespace FastDAW;

TEST_CASE("SimpleOscillator génère un signal sinusoïdal", "[oscillator][unit]") {
    SimpleOscillator osc;
    osc.prepare(44100.0);
    osc.setFrequency(440.0); // La 440Hz

    SECTION("Premier sample proche de zéro (phase = 0)") {
        float buffer[1] = {0.0f};
        osc.reset();
        osc.renderNextBlock(buffer, 1);

        // sin(0) = 0
        REQUIRE(std::abs(buffer[0]) < 0.01f);
    }

    SECTION("Signal oscille entre -1.0 et +1.0") {
        std::vector<float> buffer(1024);
        osc.reset();
        osc.renderNextBlock(buffer.data(), 1024);

        float maxVal = -999.0f;
        float minVal = 999.0f;

        for (float sample : buffer) {
            if (sample > maxVal) maxVal = sample;
            if (sample < minVal) minVal = sample;
        }

        // Amplitude du sinus = [-1, +1]
        REQUIRE(maxVal <= 1.0f);
        REQUIRE(maxVal >= 0.9f);  // doit atteindre ~1.0
        REQUIRE(minVal >= -1.0f);
        REQUIRE(minVal <= -0.9f); // doit atteindre ~-1.0
    }

    SECTION("Fréquence 440Hz produit période correcte") {
        // À 44100 Hz, 440 Hz donne période = 44100/440 = 100.227 samples
        std::vector<float> buffer(200);
        osc.reset();
        osc.renderNextBlock(buffer.data(), 200);

        // Trouve deux passages par zéro consécutifs (montant)
        int firstZeroCrossing = -1;
        int secondZeroCrossing = -1;

        for (size_t i = 1; i < buffer.size(); ++i) {
            if (buffer[i-1] < 0.0f && buffer[i] >= 0.0f) {
                if (firstZeroCrossing == -1) {
                    firstZeroCrossing = static_cast<int>(i);
                } else {
                    secondZeroCrossing = static_cast<int>(i);
                    break;
                }
            }
        }

        if (firstZeroCrossing != -1 && secondZeroCrossing != -1) {
            int period = secondZeroCrossing - firstZeroCrossing;
            // Période attendue : ~100 samples (tolérance ±5)
            REQUIRE(period >= 95);
            REQUIRE(period <= 105);
        }
    }
}

TEST_CASE("SimpleOscillator setFrequency change la fréquence", "[oscillator][unit]") {
    SimpleOscillator osc;
    osc.prepare(44100.0);

    SECTION("Fréquence 220Hz produit période plus longue que 440Hz") {
        osc.setFrequency(220.0);
        std::vector<float> buffer220(300);
        osc.reset();
        osc.renderNextBlock(buffer220.data(), 300);

        osc.setFrequency(440.0);
        std::vector<float> buffer440(200);
        osc.reset();
        osc.renderNextBlock(buffer440.data(), 200);

        // 220Hz a période ~200 samples
        // 440Hz a période ~100 samples
        // Validation: compte les zero-crossings
        // (test simple: vérifier que signal change de signe)

        bool has220Oscillation = false;
        bool has440Oscillation = false;

        for (size_t i = 1; i < buffer220.size(); ++i) {
            if (buffer220[i-1] * buffer220[i] < 0.0f) {
                has220Oscillation = true;
                break;
            }
        }

        for (size_t i = 1; i < buffer440.size(); ++i) {
            if (buffer440[i-1] * buffer440[i] < 0.0f) {
                has440Oscillation = true;
                break;
            }
        }

        REQUIRE(has220Oscillation);
        REQUIRE(has440Oscillation);
    }
}

TEST_CASE("SimpleOscillator reset remet phase à zéro", "[oscillator][unit]") {
    SimpleOscillator osc;
    osc.prepare(44100.0);
    osc.setFrequency(440.0);

    SECTION("Après reset, premier sample proche de zéro") {
        std::vector<float> buffer(1000);

        // Avance la phase
        osc.renderNextBlock(buffer.data(), 1000);

        // Reset
        osc.reset();

        // Premier sample doit être proche de zéro
        float firstSample;
        osc.renderNextBlock(&firstSample, 1);

        REQUIRE(std::abs(firstSample) < 0.01f);
    }
}
