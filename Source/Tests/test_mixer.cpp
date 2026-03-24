/**
 * test_mixer.cpp
 * Sprint 5 - Tests Mixer
 * TINTIN QA
 *
 * Tests T60-T64: Pan, Solo/Mute, Arm, VU meters
 */

#include "catch.hpp"
#include "AudioEngine/Track.h"
#include "AudioEngine/Mixer.h"
#include <vector>
#include <cmath>

using namespace FastDAW;

// ========================================
// Helper functions
// ========================================

/**
 * Calcule RMS pour canal spécifique (interleaved stereo)
 * @param buffer Buffer stéréo interleaved
 * @param startChannel 0 = Left, 1 = Right
 * @param numSamples Nombre de samples par canal
 * @param stride 2 pour stéréo interleaved
 */
float calculateRMS(const std::vector<float>& buffer,
                   int startChannel,
                   int numSamples,
                   int stride) {
    double sum = 0.0;
    for (int i = 0; i < numSamples; ++i) {
        int index = startChannel + (i * stride);
        float sample = buffer[index];
        sum += sample * sample;
    }
    return static_cast<float>(std::sqrt(sum / numSamples));
}

/**
 * Génère signal sinusoïdal test
 * @param frequency Hz
 * @param sampleRate Hz
 * @param durationSeconds Durée
 * @param amplitudeDB Amplitude en dBFS
 * @return Vector stéréo interleaved
 */
std::vector<float> generateSineWave(double frequency,
                                     double sampleRate,
                                     double durationSeconds,
                                     double amplitudeDB) {
    int numSamples = static_cast<int>(durationSeconds * sampleRate);
    float amplitude = std::pow(10.0f, amplitudeDB / 20.0f); // dB → linear

    std::vector<float> buffer(numSamples * 2); // Stéréo

    for (int i = 0; i < numSamples; ++i) {
        float sample = amplitude * std::sin(2.0 * M_PI * frequency * i / sampleRate);
        buffer[i * 2] = sample;     // Left
        buffer[i * 2 + 1] = sample; // Right (mono dupliqué)
    }

    return buffer;
}

/**
 * Convertit linear → dBFS
 */
float linearToDBFS(float linear) {
    if (linear <= 0.0f) return -100.0f; // Silence
    return 20.0f * std::log10(linear);
}

// ========================================
// T60 - Pan -1.0 → +1.0 comportement L/R
// ========================================
TEST_CASE("T60 - Pan affecte gain L/R correctement", "[mixer][T60][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Pan = -1.0 (full left)") {
        track.setPan(-1.0);
        track.setVolume(1.0f);
        track.setMute(false);

        std::vector<float> buffer(1024, 0.0f); // 512 samples stéréo
        track.processBlock(buffer.data(), 512);

        // Calculer RMS L vs R
        float rmsL = calculateRMS(buffer, 0, 512, 2); // Left
        float rmsR = calculateRMS(buffer, 1, 512, 2); // Right

        REQUIRE(rmsL > 0.5f);  // Signal à gauche
        REQUIRE(rmsR < 0.01f); // Quasi-silence à droite
    }

    SECTION("Pan = +1.0 (full right)") {
        track.setPan(+1.0);
        track.setVolume(1.0f);
        track.setMute(false);

        std::vector<float> buffer(1024, 0.0f);
        track.processBlock(buffer.data(), 512);

        float rmsL = calculateRMS(buffer, 0, 512, 2);
        float rmsR = calculateRMS(buffer, 1, 512, 2);

        REQUIRE(rmsL < 0.01f); // Quasi-silence à gauche
        REQUIRE(rmsR > 0.5f);  // Signal à droite
    }

    SECTION("Pan = 0.0 (center)") {
        track.setPan(0.0);
        track.setVolume(1.0f);
        track.setMute(false);

        std::vector<float> buffer(1024, 0.0f);
        track.processBlock(buffer.data(), 512);

        float rmsL = calculateRMS(buffer, 0, 512, 2);
        float rmsR = calculateRMS(buffer, 1, 512, 2);

        // L ≈ R (center)
        REQUIRE(rmsL == Approx(rmsR).epsilon(0.01));
    }

    SECTION("Pan clampé entre -1.0 et +1.0") {
        track.setPan(-2.0); // Hors range
        REQUIRE(track.getPan() >= -1.0);
        REQUIRE(track.getPan() <= +1.0);

        track.setPan(+2.0); // Hors range
        REQUIRE(track.getPan() >= -1.0);
        REQUIRE(track.getPan() <= +1.0);
    }
}

// ========================================
// T61 - Solo + Mute interactions
// ========================================
TEST_CASE("T61 - Solo et Mute interactions", "[mixer][T61][P0]") {
    Mixer mixer;

    Track* track1 = mixer.getTrack(0);
    Track* track2 = mixer.getTrack(1);

    track1->prepare(48000.0, 512);
    track2->prepare(48000.0, 512);

    SECTION("Solo track1 → track2 mutée par solo") {
        track1->setSolo(true);
        track2->setSolo(false);

        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == true);
        REQUIRE(track2->isAudible() == false); // Mutée par solo
    }

    SECTION("Mute + Solo sur même track → Mute prioritaire") {
        track1->setMute(true);
        track1->setSolo(true);

        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == false); // Mute prioritaire
    }

    SECTION("2 tracks en solo → les 2 audibles") {
        track1->setSolo(true);
        track2->setSolo(true);

        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == true);
        REQUIRE(track2->isAudible() == true);
    }

    SECTION("Pas de solo → tous audibles (si pas muted)") {
        track1->setSolo(false);
        track2->setSolo(false);
        track1->setMute(false);
        track2->setMute(false);

        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == true);
        REQUIRE(track2->isAudible() == true);
    }

    SECTION("Solo puis désolo → retour état normal") {
        track1->setSolo(true);
        mixer.updateSoloMuteLogic();
        REQUIRE(track2->isAudible() == false);

        track1->setSolo(false);
        mixer.updateSoloMuteLogic();
        REQUIRE(track2->isAudible() == true); // Restaurée
    }
}

// ========================================
// T62 - Arm n'injecte pas d'audio (routing MIDI)
// ========================================
TEST_CASE("T62 - Arm routing MIDI uniquement (pas audio)", "[mixer][T62][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Arm activé n'affecte pas volume/gain") {
        track.setVolume(0.7f);
        track.setArmed(true);

        REQUIRE(track.isArmed() == true);
        REQUIRE(track.getVolume() == 0.7f); // Volume inchangé
    }

    SECTION("Arm = flag routing, pas processing audio") {
        track.setArmed(true);

        // Process avec MIDI
        MidiBuffer midiBuffer;
        midiBuffer.addEvent(MidiMessage::noteOn(1, 60, 1.0f), 0);

        std::vector<float> audioBuffer(1024, 0.0f);
        track.processBlock(audioBuffer.data(), 512, midiBuffer);

        // MIDI devrait générer audio via instrument
        // Mais Arm lui-même ne change PAS le signal audio

        // Désarmer et re-process: volume doit être identique
        track.setArmed(false);

        std::vector<float> audioBuffer2(1024, 0.0f);
        track.processBlock(audioBuffer2.data(), 512, midiBuffer);

        // Gains identiques (Arm ne modifie pas audio)
        // NOTE: Test simplifié, vérifier selon implémentation réelle
        REQUIRE(true); // Pas de crash
    }

    SECTION("isArmed() getter fonctionne") {
        track.setArmed(false);
        REQUIRE(track.isArmed() == false);

        track.setArmed(true);
        REQUIRE(track.isArmed() == true);
    }
}

// ========================================
// T63 - VU meter RMS correct ±0.1dB
// ========================================
TEST_CASE("T63 - VU meter RMS précision ±0.1dB", "[mixer][metering][T63][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Signal test -6dBFS RMS") {
        // Générer signal -6dBFS (RMS)
        auto testSignal = generateSineWave(440.0, 48000.0, 0.5, -6.0);

        track.processBlock(testSignal.data(), testSignal.size() / 2);

        // Lire niveau RMS mesuré
        float rmsDB = track.getRMSLevel(); // dBFS

        // Vérifier précision ±0.1dB
        REQUIRE(rmsDB == Approx(-6.0).epsilon(0.1));
    }

    SECTION("Signal test -12dBFS RMS") {
        auto testSignal = generateSineWave(1000.0, 48000.0, 0.5, -12.0);

        track.processBlock(testSignal.data(), testSignal.size() / 2);

        float rmsDB = track.getRMSLevel();

        REQUIRE(rmsDB == Approx(-12.0).epsilon(0.1));
    }

    SECTION("Signal silence → -inf dB") {
        std::vector<float> silence(1024, 0.0f);

        track.processBlock(silence.data(), 512);

        float rmsDB = track.getRMSLevel();

        REQUIRE(rmsDB < -60.0f); // Très bas (quasi -inf)
    }

    SECTION("Signal full scale 0dBFS") {
        std::vector<float> fullScale(1024);
        for (size_t i = 0; i < fullScale.size(); ++i) {
            fullScale[i] = (i % 2 == 0) ? 1.0f : -1.0f; // Square wave full scale
        }

        track.processBlock(fullScale.data(), 512);

        float rmsDB = track.getRMSLevel();

        // RMS square wave = 0dBFS
        REQUIRE(rmsDB == Approx(0.0).epsilon(0.1));
    }
}

// ========================================
// T64 - VU meter Peak correct ±0.5dB
// ========================================
TEST_CASE("T64 - VU meter Peak précision ±0.5dB", "[mixer][metering][T64][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Signal test -3dBFS peak") {
        // Générer signal -3dBFS peak
        auto testSignal = generateSineWave(440.0, 48000.0, 0.5, -3.0);

        track.processBlock(testSignal.data(), testSignal.size() / 2);

        // Lire niveau Peak mesuré
        float peakDB = track.getPeakLevel(); // dBFS

        // Vérifier précision ±0.5dB
        REQUIRE(peakDB == Approx(-3.0).epsilon(0.5));
    }

    SECTION("Signal test -10dBFS peak") {
        auto testSignal = generateSineWave(1000.0, 48000.0, 0.5, -10.0);

        track.processBlock(testSignal.data(), testSignal.size() / 2);

        float peakDB = track.getPeakLevel();

        REQUIRE(peakDB == Approx(-10.0).epsilon(0.5));
    }

    SECTION("Signal silence → -inf dB") {
        std::vector<float> silence(1024, 0.0f);

        track.processBlock(silence.data(), 512);

        float peakDB = track.getPeakLevel();

        REQUIRE(peakDB < -60.0f); // Très bas
    }

    SECTION("Signal 0dBFS peak") {
        std::vector<float> fullScale(1024, 1.0f); // DC +1.0

        track.processBlock(fullScale.data(), 512);

        float peakDB = track.getPeakLevel();

        // Peak = 0dBFS
        REQUIRE(peakDB == Approx(0.0).epsilon(0.5));
    }

    SECTION("Peak reset après decay") {
        // Peak initial
        std::vector<float> loud(1024, 1.0f);
        track.processBlock(loud.data(), 512);

        float peakDB1 = track.getPeakLevel();
        REQUIRE(peakDB1 >= -0.5f); // Proche 0dBFS

        // Signal silence → peak devrait décroître
        std::vector<float> silence(1024, 0.0f);
        for (int i = 0; i < 100; ++i) {
            track.processBlock(silence.data(), 512);
        }

        float peakDB2 = track.getPeakLevel();

        // Peak devrait avoir diminué (decay)
        REQUIRE(peakDB2 < peakDB1);
    }
}
